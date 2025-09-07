#include "matching/matching_engine.h"
#include <algorithm>
#include <chrono>
#include <iostream>

namespace trading {

MatchingEngine::MatchingEngine() 
    : total_orders_(0), total_trades_(0), total_latency_ns_(0), next_order_id_(1) {
}

bool MatchingEngine::submit_order(std::shared_ptr<Order> order) {
    if (!order) return false;
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    // Get or create order book for symbol
    OrderBook* order_book = nullptr;
    {
        std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
        auto it = order_books_.find(order->symbol());
        if (it != order_books_.end()) {
            order_book = it->second.get();
        }
    }
    
    if (!order_book) {
        std::unique_lock<std::shared_mutex> lock(order_books_mutex_);
        auto [it, inserted] = order_books_.emplace(
            order->symbol(), 
            std::make_unique<OrderBook>(order->symbol())
        );
        order_book = it->second.get();
    }
    
    // Add order to symbol mapping
    {
        std::lock_guard<std::mutex> lock(order_map_mutex_);
        order_symbol_map_[order->id()] = order->symbol();
    }
    
    // Add order to order book
    if (!order_book->add_order(order)) {
        return false;
    }
    
    // Attempt to match the order
    TradeResult result = match_order(order, order_book);
    
    // Calculate latency
    auto end_time = std::chrono::high_resolution_clock::now();
    auto latency_ns = std::chrono::duration_cast<std::chrono::nanoseconds>(
        end_time - start_time).count();
    total_latency_ns_.fetch_add(latency_ns);
    
    // Update statistics
    total_orders_.fetch_add(1);
    
    // Notify callbacks
    notify_order(*order);
    
    if (result.executed) {
        execute_trade(result.trade);
        total_trades_.fetch_add(1);
    }
    
    return true;
}

bool MatchingEngine::cancel_order(OrderId order_id) {
    std::string symbol;
    {
        std::lock_guard<std::mutex> lock(order_map_mutex_);
        auto it = order_symbol_map_.find(order_id);
        if (it == order_symbol_map_.end()) {
            return false;
        }
        symbol = it->second;
    }
    
    std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
    auto it = order_books_.find(symbol);
    if (it == order_books_.end()) {
        return false;
    }
    
    bool cancelled = it->second->cancel_order(order_id);
    if (cancelled) {
        std::lock_guard<std::mutex> map_lock(order_map_mutex_);
        order_symbol_map_.erase(order_id);
    }
    
    return cancelled;
}

bool MatchingEngine::modify_order(OrderId order_id, Quantity new_quantity, Price new_price) {
    std::string symbol;
    {
        std::lock_guard<std::mutex> lock(order_map_mutex_);
        auto it = order_symbol_map_.find(order_id);
        if (it == order_symbol_map_.end()) {
            return false;
        }
        symbol = it->second;
    }
    
    std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
    auto it = order_books_.find(symbol);
    if (it == order_books_.end()) {
        return false;
    }
    
    return it->second->modify_order(order_id, new_quantity, new_price);
}

bool MatchingEngine::add_symbol(const Symbol& symbol) {
    std::unique_lock<std::shared_mutex> lock(order_books_mutex_);
    auto [it, inserted] = order_books_.emplace(
        symbol, 
        std::make_unique<OrderBook>(symbol)
    );
    return inserted;
}

bool MatchingEngine::remove_symbol(const Symbol& symbol) {
    std::unique_lock<std::shared_mutex> lock(order_books_mutex_);
    return order_books_.erase(symbol) > 0;
}

OrderBook* MatchingEngine::get_order_book(const Symbol& symbol) {
    std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
    auto it = order_books_.find(symbol);
    return (it != order_books_.end()) ? it->second.get() : nullptr;
}

std::vector<OrderBookSnapshot> MatchingEngine::get_all_snapshots() const {
    std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
    std::vector<OrderBookSnapshot> snapshots;
    snapshots.reserve(order_books_.size());
    
    for (const auto& [symbol, order_book] : order_books_) {
        snapshots.push_back(order_book->get_snapshot());
    }
    
    return snapshots;
}

OrderBookSnapshot MatchingEngine::get_snapshot(const Symbol& symbol) const {
    std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
    auto it = order_books_.find(symbol);
    if (it != order_books_.end()) {
        return it->second->get_snapshot();
    }
    return OrderBookSnapshot(symbol, get_current_timestamp());
}

void MatchingEngine::set_trade_callback(TradeCallback callback) {
    trade_callback_ = std::move(callback);
}

void MatchingEngine::set_order_callback(OrderCallback callback) {
    order_callback_ = std::move(callback);
}

size_t MatchingEngine::get_total_orders() const {
    return total_orders_.load();
}

size_t MatchingEngine::get_total_trades() const {
    return total_trades_.load();
}

size_t MatchingEngine::get_symbol_count() const {
    std::shared_lock<std::shared_mutex> lock(order_books_mutex_);
    return order_books_.size();
}

double MatchingEngine::get_average_latency_ns() const {
    size_t orders = total_orders_.load();
    if (orders == 0) return 0.0;
    
    return static_cast<double>(total_latency_ns_.load()) / orders;
}

void MatchingEngine::reset_metrics() {
    total_orders_.store(0);
    total_trades_.store(0);
    total_latency_ns_.store(0);
}

TradeResult MatchingEngine::match_order(std::shared_ptr<Order> order, OrderBook* order_book) {
    if (order->is_market()) {
        return match_market_order(order, order_book);
    } else if (order->is_limit()) {
        return match_limit_order(order, order_book);
    }
    
    return TradeResult::failure("Unsupported order type");
}

TradeResult MatchingEngine::match_market_order(std::shared_ptr<Order> order, OrderBook* order_book) {
    // Market orders match immediately at best available price
    Price best_price = order->is_buy() ? order_book->get_best_ask() : order_book->get_best_bid();
    
    if (best_price == INVALID_PRICE || best_price == 0) {
        return TradeResult::failure("No matching orders available");
    }
    
    // Create trade
    Trade trade(0, 0, order->symbol(), best_price, order->quantity(), get_current_timestamp());
    
    // Update order
    order->add_fill(order->quantity());
    
    return TradeResult::success(trade);
}

TradeResult MatchingEngine::match_limit_order(std::shared_ptr<Order> order, OrderBook* order_book) {
    // For limit orders, we need to check if they can match
    Price best_opposite = order->is_buy() ? order_book->get_best_ask() : order_book->get_best_bid();
    
    if (best_opposite == INVALID_PRICE || best_opposite == 0) {
        return TradeResult::failure("No matching orders available");
    }
    
    // Check if limit order can match
    bool can_match = order->is_buy() ? 
        (order->price() >= best_opposite) : 
        (order->price() <= best_opposite);
    
    if (!can_match) {
        return TradeResult::failure("Limit order cannot match at current market");
    }
    
    // Create trade at the better of limit price or market price
    Price trade_price = order->is_buy() ? 
        std::min(order->price(), best_opposite) : 
        std::max(order->price(), best_opposite);
    
    Trade trade(0, 0, order->symbol(), trade_price, order->quantity(), get_current_timestamp());
    
    // Update order
    order->add_fill(order->quantity());
    
    return TradeResult::success(trade);
}

void MatchingEngine::execute_trade(const Trade& trade) {
    // In a real system, this would update positions, P&L, etc.
    notify_trade(trade);
}

void MatchingEngine::notify_trade(const Trade& trade) {
    if (trade_callback_) {
        trade_callback_(trade);
    }
}

void MatchingEngine::notify_order(const Order& order) {
    if (order_callback_) {
        order_callback_(order);
    }
}

Timestamp MatchingEngine::get_current_timestamp() const {
    return std::chrono::duration_cast<Timestamp>(
        std::chrono::high_resolution_clock::now().time_since_epoch()
    );
}

} // namespace trading


