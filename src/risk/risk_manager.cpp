#include "risk/risk_manager.h"
#include <algorithm>
#include <chrono>
#include <cmath>

namespace trading {

RiskManager::RiskManager(const RiskLimits& limits) 
    : limits_(limits), daily_volume_(0), daily_orders_(0), daily_pnl_(0), 
      peak_pnl_(0), orders_this_second_(0), 
      last_second_reset_(std::chrono::steady_clock::now()) {
}

RiskCheckResult RiskManager::check_order_risk(const Order& order) {
    // Check position limit
    if (!check_position_limit(order.symbol(), order.quantity())) {
        return RiskCheckResult::FAIL_POSITION_LIMIT;
    }
    
    // Check order value limit
    if (!check_order_value_limit(order)) {
        return RiskCheckResult::FAIL_ORDER_VALUE_LIMIT;
    }
    
    // Check daily volume limit
    if (!check_daily_volume_limit(order.quantity())) {
        return RiskCheckResult::FAIL_DAILY_VOLUME_LIMIT;
    }
    
    // Check drawdown limit
    if (!check_drawdown_limit()) {
        return RiskCheckResult::FAIL_DRAWDOWN_LIMIT;
    }
    
    // Check order rate limit
    if (!check_order_rate_limit()) {
        return RiskCheckResult::FAIL_ORDER_RATE_LIMIT;
    }
    
    return RiskCheckResult::PASS;
}

RiskCheckResult RiskManager::check_trade_risk(const Trade& trade) {
    // Check position limit for the trade
    if (!check_position_limit(trade.symbol, trade.quantity)) {
        return RiskCheckResult::FAIL_POSITION_LIMIT;
    }
    
    // Check daily volume limit
    if (!check_daily_volume_limit(trade.quantity)) {
        return RiskCheckResult::FAIL_DAILY_VOLUME_LIMIT;
    }
    
    return RiskCheckResult::PASS;
}

void RiskManager::update_position(const Trade& trade) {
    std::lock_guard<std::mutex> lock(positions_mutex_);
    
    auto& position = positions_[trade.symbol];
    if (position.symbol.empty()) {
        position = Position(trade.symbol);
    }
    
    // Determine if this is a buy or sell based on trade context
    // For simplicity, we'll assume alternating buy/sell
    static bool is_buy = true;
    Quantity signed_quantity = is_buy ? trade.quantity : -trade.quantity;
    is_buy = !is_buy; // Toggle for next trade
    
    position.add_trade(signed_quantity, trade.price);
    
    // Update daily metrics
    daily_volume_.fetch_add(trade.quantity);
    daily_pnl_.fetch_add(position.realized_pnl);
    
    // Update peak PnL
    Price current_pnl = daily_pnl_.load();
    Price current_peak = peak_pnl_.load();
    while (current_pnl > current_peak && 
           !peak_pnl_.compare_exchange_weak(current_peak, current_pnl)) {
        // Retry if another thread updated peak_pnl_
    }
}

Position RiskManager::get_position(const Symbol& symbol) const {
    std::lock_guard<std::mutex> lock(positions_mutex_);
    auto it = positions_.find(symbol);
    if (it != positions_.end()) {
        return it->second;
    }
    return Position(symbol);
}

std::unordered_map<Symbol, Position> RiskManager::get_all_positions() const {
    std::lock_guard<std::mutex> lock(positions_mutex_);
    return positions_;
}

void RiskManager::set_risk_limits(const RiskLimits& limits) {
    std::lock_guard<std::mutex> lock(limits_mutex_);
    limits_ = limits;
}

RiskLimits RiskManager::get_risk_limits() const {
    std::lock_guard<std::mutex> lock(limits_mutex_);
    return limits_;
}

Quantity RiskManager::get_total_exposure() const {
    std::lock_guard<std::mutex> lock(positions_mutex_);
    Quantity total = 0;
    for (const auto& [symbol, position] : positions_) {
        total += std::abs(position.quantity);
    }
    return total;
}

Price RiskManager::get_total_pnl() const {
    return daily_pnl_.load();
}

double RiskManager::get_drawdown_percent() const {
    Price current_pnl = daily_pnl_.load();
    Price peak = peak_pnl_.load();
    
    if (peak <= 0) return 0.0;
    
    double drawdown = static_cast<double>(peak - current_pnl) / peak * 100.0;
    return std::max(0.0, drawdown);
}

uint32_t RiskManager::get_orders_per_second() const {
    std::lock_guard<std::mutex> lock(rate_limit_mutex_);
    reset_order_rate_counter_if_needed();
    return orders_this_second_.load();
}

void RiskManager::reset_positions() {
    std::lock_guard<std::mutex> lock(positions_mutex_);
    positions_.clear();
}

void RiskManager::reset_daily_metrics() {
    daily_volume_.store(0);
    daily_orders_.store(0);
    daily_pnl_.store(0);
    peak_pnl_.store(0);
}

void RiskManager::reset_all() {
    reset_positions();
    reset_daily_metrics();
    orders_this_second_.store(0);
    last_second_reset_ = std::chrono::steady_clock::now();
}

bool RiskManager::check_position_limit(const Symbol& symbol, Quantity additional_quantity) const {
    std::lock_guard<std::mutex> lock(positions_mutex_);
    
    auto it = positions_.find(symbol);
    Quantity current_position = (it != positions_.end()) ? it->second.quantity : 0;
    Quantity new_position = current_position + additional_quantity;
    
    return std::abs(new_position) <= limits_.max_position_size;
}

bool RiskManager::check_order_value_limit(const Order& order) const {
    if (order.is_market()) {
        // Market orders don't have a specific price, so we can't check value
        return true;
    }
    
    Price order_value = order.price() * order.quantity();
    return order_value <= limits_.max_order_value;
}

bool RiskManager::check_daily_volume_limit(Quantity additional_volume) const {
    Quantity current_volume = daily_volume_.load();
    return (current_volume + additional_volume) <= limits_.max_daily_volume;
}

bool RiskManager::check_drawdown_limit() const {
    double current_drawdown = get_drawdown_percent();
    return current_drawdown <= limits_.max_drawdown_percent;
}

bool RiskManager::check_order_rate_limit() const {
    std::lock_guard<std::mutex> lock(rate_limit_mutex_);
    reset_order_rate_counter_if_needed();
    
    uint32_t current_rate = orders_this_second_.load();
    if (current_rate >= limits_.max_orders_per_second) {
        return false;
    }
    
    update_order_rate_counter();
    return true;
}

void RiskManager::update_order_rate_counter() {
    orders_this_second_.fetch_add(1);
    daily_orders_.fetch_add(1);
}

void RiskManager::reset_order_rate_counter_if_needed() {
    auto now = std::chrono::steady_clock::now();
    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - last_second_reset_);
    
    if (elapsed.count() >= 1) {
        orders_this_second_.store(0);
        last_second_reset_ = now;
    }
}

} // namespace trading


