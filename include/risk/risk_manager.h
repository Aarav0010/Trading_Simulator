#pragma once

#include "../core/types.h"
#include "../core/order.h"
#include "../core/trade.h"
#include <unordered_map>
#include <atomic>
#include <mutex>
#include <memory>

namespace trading {

// Risk limits and constraints
struct RiskLimits {
    Quantity max_position_size = 1000000;
    Price max_order_value = 10000000;
    Quantity max_daily_volume = 10000000;
    double max_drawdown_percent = 10.0;
    uint32_t max_orders_per_second = 1000;
    
    RiskLimits() = default;
    RiskLimits(Quantity pos, Price order_val, Quantity daily_vol, 
               double drawdown, uint32_t orders_per_sec)
        : max_position_size(pos), max_order_value(order_val), 
          max_daily_volume(daily_vol), max_drawdown_percent(drawdown),
          max_orders_per_second(orders_per_sec) {}
};

// Position tracking
struct Position {
    Symbol symbol;
    Quantity quantity = 0;
    Price average_price = 0;
    Price unrealized_pnl = 0;
    Price realized_pnl = 0;
    Quantity total_volume = 0;
    
    Position(const Symbol& sym) : symbol(sym) {}
    
    void add_trade(Quantity trade_quantity, Price trade_price) {
        if (quantity == 0) {
            // First trade
            quantity = trade_quantity;
            average_price = trade_price;
        } else {
            // Update average price
            Price total_value = (quantity * average_price) + (trade_quantity * trade_price);
            quantity += trade_quantity;
            average_price = (quantity > 0) ? total_value / quantity : 0;
        }
        total_volume += std::abs(trade_quantity);
    }
    
    void close_position(Quantity close_quantity, Price close_price) {
        if (close_quantity >= quantity) {
            // Full close
            realized_pnl += (close_price - average_price) * quantity;
            quantity = 0;
            average_price = 0;
        } else {
            // Partial close
            realized_pnl += (close_price - average_price) * close_quantity;
            quantity -= close_quantity;
        }
    }
};

// Risk check result
enum class RiskCheckResult : uint8_t {
    PASS = 0,
    FAIL_POSITION_LIMIT = 1,
    FAIL_ORDER_VALUE_LIMIT = 2,
    FAIL_DAILY_VOLUME_LIMIT = 3,
    FAIL_DRAWDOWN_LIMIT = 4,
    FAIL_ORDER_RATE_LIMIT = 5,
    FAIL_INSUFFICIENT_MARGIN = 6
};

// Risk management system
class RiskManager {
public:
    explicit RiskManager(const RiskLimits& limits = RiskLimits{});
    ~RiskManager() = default;

    // Risk checking
    RiskCheckResult check_order_risk(const Order& order);
    RiskCheckResult check_trade_risk(const Trade& trade);
    
    // Position management
    void update_position(const Trade& trade);
    Position get_position(const Symbol& symbol) const;
    std::unordered_map<Symbol, Position> get_all_positions() const;
    
    // Risk limits management
    void set_risk_limits(const RiskLimits& limits);
    RiskLimits get_risk_limits() const;
    
    // Statistics and monitoring
    Quantity get_total_exposure() const;
    Price get_total_pnl() const;
    double get_drawdown_percent() const;
    uint32_t get_orders_per_second() const;
    
    // Reset and cleanup
    void reset_positions();
    void reset_daily_metrics();
    void reset_all();

private:
    RiskLimits limits_;
    mutable std::mutex limits_mutex_;
    
    // Position tracking
    std::unordered_map<Symbol, Position> positions_;
    mutable std::mutex positions_mutex_;
    
    // Daily metrics
    std::atomic<Quantity> daily_volume_;
    std::atomic<uint32_t> daily_orders_;
    std::atomic<Price> daily_pnl_;
    std::atomic<Price> peak_pnl_;
    
    // Order rate limiting
    std::atomic<uint32_t> orders_this_second_;
    std::chrono::steady_clock::time_point last_second_reset_;
    mutable std::mutex rate_limit_mutex_;
    
    // Helper methods
    bool check_position_limit(const Symbol& symbol, Quantity additional_quantity) const;
    bool check_order_value_limit(const Order& order) const;
    bool check_daily_volume_limit(Quantity additional_volume) const;
    bool check_drawdown_limit() const;
    bool check_order_rate_limit() const;
    void update_order_rate_counter();
    void reset_order_rate_counter_if_needed();
};

} // namespace trading


