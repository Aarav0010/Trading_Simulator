#include "orderbook/order_book.h"
#include <algorithm>
#include <iostream>

namespace trading {

OrderBook::OrderBook(const Symbol& symbol) 
    : symbol_(symbol), best_bid_(0), best_ask_(INVALID_PRICE), cache_valid_(false) {
}

bool OrderBook::add_order(std::shared_ptr<Order> order) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    if (!order || order->symbol() != symbol_) {
        return false;
    }
    
    // Add to order lookup
    order_lookup_[order->id()] = {order->price(), order->is_buy()};
    
    // Add to appropriate side
    add_order_to_side(order, order->is_buy());
    
    cache_valid_ = false;
    return true;
}

bool OrderBook::cancel_order(OrderId order_id) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    auto it = order_lookup_.find(order_id);
    if (it == order_lookup_.end()) {
        return false;
    }
    
    bool is_bid = it->second.second;
    bool removed = remove_order_from_side(order_id, is_bid);
    
    if (removed) {
        order_lookup_.erase(it);
        cache_valid_ = false;
    }
    
    return removed;
}

bool OrderBook::modify_order(OrderId order_id, Quantity new_quantity, Price new_price) {
    std::unique_lock<std::shared_mutex> lock(mutex_);
    
    auto it = order_lookup_.find(order_id);
    if (it == order_lookup_.end()) {
        return false;
    }
    
    // Remove old order
    bool is_bid = it->second.second;
    bool removed = remove_order_from_side(order_id, is_bid);
    
    if (removed) {
        // Create new order with modified parameters
        auto old_order = std::make_shared<Order>(*order_lookup_.find(order_id)->first);
        auto new_order = std::make_shared<Order>(
            order_id, old_order->symbol(), old_order->side(), old_order->type(),
            new_quantity, new_price, std::chrono::high_resolution_clock::now()
        );
        
        // Add new order
        order_lookup_[order_id] = {new_price, is_bid};
        add_order_to_side(new_order, is_bid);
        cache_valid_ = false;
    }
    
    return removed;
}

Price OrderBook::get_best_bid() const {
    if (!cache_valid_.load()) {
        update_cache();
    }
    return best_bid_.load();
}

Price OrderBook::get_best_ask() const {
    if (!cache_valid_.load()) {
        update_cache();
    }
    return best_ask_.load();
}

Price OrderBook::get_spread() const {
    Price bid = get_best_bid();
    Price ask = get_best_ask();
    return (ask != INVALID_PRICE && bid > 0) ? ask - bid : 0;
}

Quantity OrderBook::get_bid_quantity() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    if (bids_.empty()) return 0;
    
    Quantity total = 0;
    for (const auto& entry : bids_.begin()->second) {
        total += entry.order->remaining_quantity();
    }
    return total;
}

Quantity OrderBook::get_ask_quantity() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    if (asks_.empty()) return 0;
    
    Quantity total = 0;
    for (const auto& entry : asks_.begin()->second) {
        total += entry.order->remaining_quantity();
    }
    return total;
}

OrderBookSnapshot OrderBook::get_snapshot() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    
    OrderBookSnapshot snapshot(symbol_, std::chrono::high_resolution_clock::now());
    snapshot.bids = get_levels_from_side(true, 10);
    snapshot.asks = get_levels_from_side(false, 10);
    
    return snapshot;
}

std::vector<PriceLevel> OrderBook::get_bid_levels(size_t max_levels) const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return get_levels_from_side(true, max_levels);
}

std::vector<PriceLevel> OrderBook::get_ask_levels(size_t max_levels) const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return get_levels_from_side(false, max_levels);
}

size_t OrderBook::get_bid_count() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return bids_.size();
}

size_t OrderBook::get_ask_count() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return asks_.size();
}

size_t OrderBook::get_total_orders() const {
    std::shared_lock<std::shared_mutex> lock(mutex_);
    return order_lookup_.size();
}

void OrderBook::update_cache() const {
    if (bids_.empty()) {
        best_bid_.store(0);
    } else {
        best_bid_.store(bids_.begin()->first);
    }
    
    if (asks_.empty()) {
        best_ask_.store(INVALID_PRICE);
    } else {
        best_ask_.store(asks_.begin()->first);
    }
    
    cache_valid_.store(true);
}

bool OrderBook::remove_order_from_side(OrderId order_id, bool is_bid) {
    auto& side = is_bid ? bids_ : asks_;
    
    for (auto price_it = side.begin(); price_it != side.end(); ++price_it) {
        auto& orders = price_it->second;
        auto order_it = std::find_if(orders.begin(), orders.end(),
            [order_id](const OrderBookEntry& entry) {
                return entry.order->id() == order_id;
            });
        
        if (order_it != orders.end()) {
            orders.erase(order_it);
            
            // Remove empty price levels
            if (orders.empty()) {
                side.erase(price_it);
            }
            return true;
        }
    }
    return false;
}

void OrderBook::add_order_to_side(std::shared_ptr<Order> order, bool is_bid) {
    auto& side = is_bid ? bids_ : asks_;
    Price price = order->price();
    Timestamp timestamp = std::chrono::high_resolution_clock::now();
    
    side[price].emplace_back(order, timestamp);
}

std::vector<PriceLevel> OrderBook::get_levels_from_side(bool is_bid, size_t max_levels) const {
    const auto& side = is_bid ? bids_ : asks_;
    std::vector<PriceLevel> levels;
    levels.reserve(std::min(max_levels, side.size()));
    
    size_t count = 0;
    for (const auto& [price, orders] : side) {
        if (count >= max_levels) break;
        
        Quantity total_quantity = 0;
        for (const auto& entry : orders) {
            total_quantity += entry.order->remaining_quantity();
        }
        
        levels.emplace_back(price, total_quantity, orders.size());
        ++count;
    }
    
    return levels;
}

} // namespace trading


