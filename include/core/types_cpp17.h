#pragma once

#include <cstdint>
#include <string>
#include <chrono>
#include <limits>

namespace trading {

// Basic types for high-performance trading
using OrderId = uint64_t;
using Symbol = std::string;
using Price = int64_t;  // Price in ticks (avoid floating point)
using Quantity = uint64_t;
using Timestamp = std::chrono::nanoseconds;

// Order types
enum class OrderType : uint8_t {
    MARKET = 0,
    LIMIT = 1,
    STOP = 2,
    STOP_LIMIT = 3
};

// Order sides
enum class Side : uint8_t {
    BUY = 0,
    SELL = 1
};

// Order status
enum class OrderStatus : uint8_t {
    NEW = 0,
    PARTIALLY_FILLED = 1,
    FILLED = 2,
    CANCELLED = 3,
    REJECTED = 4
};

// Constants
constexpr Price INVALID_PRICE = std::numeric_limits<Price>::max();
constexpr Quantity INVALID_QUANTITY = std::numeric_limits<Quantity>::max();
constexpr OrderId INVALID_ORDER_ID = std::numeric_limits<OrderId>::max();

// Price level for order book
struct PriceLevel {
    Price price;
    Quantity total_quantity;
    uint32_t order_count;
    
    PriceLevel() : price(0), total_quantity(0), order_count(0) {}
    PriceLevel(Price p, Quantity q, uint32_t count = 1) 
        : price(p), total_quantity(q), order_count(count) {}
};

} // namespace trading


