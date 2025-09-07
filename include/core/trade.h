#pragma once

#include "types.h"
#include <chrono>

namespace trading {

struct Trade {
    OrderId buy_order_id;
    OrderId sell_order_id;
    Symbol symbol;
    Price price;
    Quantity quantity;
    Timestamp timestamp;
    
    Trade(OrderId buy_id, OrderId sell_id, Symbol symbol, 
          Price price, Quantity quantity, Timestamp timestamp)
        : buy_order_id(buy_id), sell_order_id(sell_id), 
          symbol(std::move(symbol)), price(price), quantity(quantity), 
          timestamp(timestamp) {}
};

// Trade execution result
struct TradeResult {
    bool executed;
    Trade trade;
    std::string error_message;
    
    TradeResult(bool exec, Trade t, std::string error = "")
        : executed(exec), trade(std::move(t)), error_message(std::move(error)) {}
    
    static TradeResult success(Trade trade) {
        return TradeResult(true, std::move(trade));
    }
    
    static TradeResult failure(std::string error) {
        return TradeResult(false, Trade(0, 0, "", 0, 0, Timestamp(0)), std::move(error));
    }
};

} // namespace trading


