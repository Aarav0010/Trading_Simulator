#pragma once

#include "types.h"
#include <chrono>
#include <atomic>

namespace trading {

class Order {
public:
    Order(OrderId id, Symbol symbol, Side side, OrderType type, 
          Quantity quantity, Price price = INVALID_PRICE, 
          Timestamp timestamp = std::chrono::duration_cast<Timestamp>(
              std::chrono::high_resolution_clock::now().time_since_epoch()))
        : id_(id), symbol_(std::move(symbol)), side_(side), type_(type),
          quantity_(quantity), price_(price), timestamp_(timestamp),
          status_(OrderStatus::NEW), filled_quantity_(0) {}

    // Getters
    OrderId id() const { return id_; }
    const Symbol& symbol() const { return symbol_; }
    Side side() const { return side_; }
    OrderType type() const { return type_; }
    Quantity quantity() const { return quantity_; }
    Price price() const { return price_; }
    Timestamp timestamp() const { return timestamp_; }
    OrderStatus status() const { return status_.load(); }
    Quantity filled_quantity() const { return filled_quantity_.load(); }
    Quantity remaining_quantity() const { 
        return quantity_ - filled_quantity_.load(); 
    }

    // Setters
    void set_status(OrderStatus status) { status_.store(status); }
    void add_fill(Quantity fill_quantity) {
        filled_quantity_.fetch_add(fill_quantity);
        if (filled_quantity_.load() >= quantity_) {
            status_.store(OrderStatus::FILLED);
        } else if (filled_quantity_.load() > 0) {
            status_.store(OrderStatus::PARTIALLY_FILLED);
        }
    }

    // Utility methods
    bool is_buy() const { return side_ == Side::BUY; }
    bool is_sell() const { return side_ == Side::SELL; }
    bool is_limit() const { return type_ == OrderType::LIMIT; }
    bool is_market() const { return type_ == OrderType::MARKET; }
    bool is_active() const { 
        auto status = status_.load();
        return status == OrderStatus::NEW || status == OrderStatus::PARTIALLY_FILLED;
    }

private:
    const OrderId id_;
    const Symbol symbol_;
    const Side side_;
    const OrderType type_;
    const Quantity quantity_;
    const Price price_;
    const Timestamp timestamp_;
    
    std::atomic<OrderStatus> status_;
    std::atomic<Quantity> filled_quantity_;
};

} // namespace trading

