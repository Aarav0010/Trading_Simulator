#pragma once

#include "types.h"
#include <vector>
#include <string>

namespace trading {

// Market data message types
enum class MarketDataType : uint8_t {
    ORDER_BOOK_UPDATE = 0,
    TRADE = 1,
    TICK = 2,
    HEARTBEAT = 3
};

// Market data message
struct MarketDataMessage {
    MarketDataType type;
    Symbol symbol;
    Timestamp timestamp;
    std::string data;  // Serialized data
    
    MarketDataMessage(MarketDataType t, Symbol symbol, Timestamp ts, std::string d)
        : type(t), symbol(std::move(symbol)), timestamp(ts), data(std::move(d)) {}
};

// Order book snapshot
struct OrderBookSnapshot {
    Symbol symbol;
    Timestamp timestamp;
    std::vector<PriceLevel> bids;   // Sorted by price (highest first)
    std::vector<PriceLevel> asks;   // Sorted by price (lowest first)
    
    OrderBookSnapshot(Symbol symbol, Timestamp ts) 
        : symbol(std::move(symbol)), timestamp(ts) {}
};

// Market data feed interface
class MarketDataFeed {
public:
    virtual ~MarketDataFeed() = default;
    virtual void start() = 0;
    virtual void stop() = 0;
    virtual bool is_running() const = 0;
    virtual void subscribe(const Symbol& symbol) = 0;
    virtual void unsubscribe(const Symbol& symbol) = 0;
};

} // namespace trading


