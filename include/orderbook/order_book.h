#pragma once

#include "../core/types.h"
#include "../core/order.h"
#include "../core/trade.h"
#include <map>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include <atomic>

namespace trading {

// Forward declaration
class MatchingEngine;

// Order book entry for maintaining price-time priority
struct OrderBookEntry {
    std::shared_ptr<Order> order;
    Timestamp timestamp;
    
    OrderBookEntry(std::shared_ptr<Order> o, Timestamp ts) 
        : order(std::move(o)), timestamp(ts) {}
    
    // For price-time priority comparison
    bool operator<(const OrderBookEntry& other) const {
        if (order->price() != other.order->price()) {
            return order->price() < other.order->price();
        }
        return timestamp > other.timestamp; // Earlier timestamp = higher priority
    }
};

// High-performance order book implementation
class OrderBook {
public:
    explicit OrderBook(const Symbol& symbol);
    ~OrderBook() = default;

    // Order management
    bool add_order(std::shared_ptr<Order> order);
    bool cancel_order(OrderId order_id);
    bool modify_order(OrderId order_id, Quantity new_quantity, Price new_price);
    
    // Order book queries
    Price get_best_bid() const;
    Price get_best_ask() const;
    Price get_spread() const;
    Quantity get_bid_quantity() const;
    Quantity get_ask_quantity() const;
    
    // Market data
    OrderBookSnapshot get_snapshot() const;
    std::vector<PriceLevel> get_bid_levels(size_t max_levels = 10) const;
    std::vector<PriceLevel> get_ask_levels(size_t max_levels = 10) const;
    
    // Statistics
    size_t get_bid_count() const;
    size_t get_ask_count() const;
    size_t get_total_orders() const;
    
    // Thread safety
    void lock() const { mutex_.lock(); }
    void unlock() const { mutex_.unlock(); }
    bool try_lock() const { return mutex_.try_lock(); }

private:
    const Symbol symbol_;
    mutable std::shared_mutex mutex_;
    
    // Order storage - using maps for O(log n) operations
    std::map<Price, std::vector<OrderBookEntry>, std::greater<Price>> bids_;
    std::map<Price, std::vector<OrderBookEntry>> asks_;
    
    // Fast order lookup by ID
    std::unordered_map<OrderId, std::pair<Price, bool>> order_lookup_; // price, is_bid
    
    // Cached best prices for performance
    mutable std::atomic<Price> best_bid_;
    mutable std::atomic<Price> best_ask_;
    mutable std::atomic<bool> cache_valid_;
    
    // Helper methods
    void update_cache() const;
    bool remove_order_from_side(OrderId order_id, bool is_bid);
    void add_order_to_side(std::shared_ptr<Order> order, bool is_bid);
    std::vector<PriceLevel> get_levels_from_side(bool is_bid, size_t max_levels) const;
};

} // namespace trading


