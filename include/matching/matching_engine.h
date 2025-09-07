#pragma once

#include "../core/types.h"
#include "../core/order.h"
#include "../core/trade.h"
#include "../orderbook/order_book.h"
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include <functional>
#include <atomic>

namespace trading {

// Trade callback function type
using TradeCallback = std::function<void(const Trade&)>;

// Order callback function type  
using OrderCallback = std::function<void(const Order&)>;

// High-performance matching engine
class MatchingEngine {
public:
    MatchingEngine();
    ~MatchingEngine() = default;

    // Order management
    bool submit_order(std::shared_ptr<Order> order);
    bool cancel_order(OrderId order_id);
    bool modify_order(OrderId order_id, Quantity new_quantity, Price new_price);
    
    // Order book management
    bool add_symbol(const Symbol& symbol);
    bool remove_symbol(const Symbol& symbol);
    OrderBook* get_order_book(const Symbol& symbol);
    
    // Market data
    std::vector<OrderBookSnapshot> get_all_snapshots() const;
    OrderBookSnapshot get_snapshot(const Symbol& symbol) const;
    
    // Callbacks
    void set_trade_callback(TradeCallback callback);
    void set_order_callback(OrderCallback callback);
    
    // Statistics
    size_t get_total_orders() const;
    size_t get_total_trades() const;
    size_t get_symbol_count() const;
    
    // Performance metrics
    double get_average_latency_ns() const;
    void reset_metrics();

private:
    // Order books by symbol
    std::unordered_map<Symbol, std::unique_ptr<OrderBook>> order_books_;
    mutable std::shared_mutex order_books_mutex_;
    
    // Order tracking
    std::unordered_map<OrderId, Symbol> order_symbol_map_;
    mutable std::mutex order_map_mutex_;
    
    // Callbacks
    TradeCallback trade_callback_;
    OrderCallback order_callback_;
    
    // Statistics
    std::atomic<size_t> total_orders_;
    std::atomic<size_t> total_trades_;
    std::atomic<uint64_t> total_latency_ns_;
    
    // Order ID generator
    std::atomic<OrderId> next_order_id_;
    
    // Helper methods
    TradeResult match_order(std::shared_ptr<Order> order, OrderBook* order_book);
    TradeResult match_market_order(std::shared_ptr<Order> order, OrderBook* order_book);
    TradeResult match_limit_order(std::shared_ptr<Order> order, OrderBook* order_book);
    void execute_trade(const Trade& trade);
    void notify_trade(const Trade& trade);
    void notify_order(const Order& order);
    Timestamp get_current_timestamp() const;
};

} // namespace trading


