#include "market_data/simulated_feed.h"
#include <chrono>
#include <iostream>
#include <sstream>

namespace trading {

SimulatedMarketDataFeed::SimulatedMarketDataFeed()
    : running_(false), should_stop_(false), tick_interval_ms_(100), volatility_(0.01),
      gen_(rd_()), price_distribution_(0.0, 1.0), 
      quantity_distribution_(100, 10000), level_count_distribution_(1, 5) {
}

SimulatedMarketDataFeed::~SimulatedMarketDataFeed() {
    stop();
}

void SimulatedMarketDataFeed::start() {
    if (running_.load()) return;
    
    should_stop_.store(false);
    running_.store(true);
    worker_thread_ = std::thread(&SimulatedMarketDataFeed::generate_market_data, this);
}

void SimulatedMarketDataFeed::stop() {
    if (!running_.load()) return;
    
    should_stop_.store(true);
    if (worker_thread_.joinable()) {
        worker_thread_.join();
    }
    running_.store(false);
}

bool SimulatedMarketDataFeed::is_running() const {
    return running_.load();
}

void SimulatedMarketDataFeed::subscribe(const Symbol& symbol) {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    subscribed_symbols_.insert(symbol);
    
    // Initialize price if not set
    if (current_prices_.find(symbol) == current_prices_.end()) {
        current_prices_[symbol] = 10000; // Default price
    }
}

void SimulatedMarketDataFeed::unsubscribe(const Symbol& symbol) {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    subscribed_symbols_.erase(symbol);
}

void SimulatedMarketDataFeed::set_tick_interval_ms(uint32_t interval_ms) {
    tick_interval_ms_.store(interval_ms);
}

void SimulatedMarketDataFeed::set_volatility(double volatility) {
    volatility_.store(volatility);
}

void SimulatedMarketDataFeed::set_initial_price(const Symbol& symbol, Price price) {
    std::lock_guard<std::mutex> lock(symbols_mutex_);
    current_prices_[symbol] = price;
}

void SimulatedMarketDataFeed::set_market_data_callback(MarketDataCallback callback) {
    market_data_callback_ = std::move(callback);
}

void SimulatedMarketDataFeed::generate_market_data() {
    while (!should_stop_.load()) {
        std::vector<Symbol> symbols_to_update;
        
        // Get current subscribed symbols
        {
            std::lock_guard<std::mutex> lock(symbols_mutex_);
            symbols_to_update.assign(subscribed_symbols_.begin(), subscribed_symbols_.end());
        }
        
        // Generate market data for each symbol
        for (const auto& symbol : symbols_to_update) {
            generate_order_book_update(symbol);
            
            // Occasionally generate trades
            if (std::uniform_real_distribution<double>(0.0, 1.0)(gen_) < 0.3) {
                generate_trade(symbol);
            }
        }
        
        // Sleep for tick interval
        std::this_thread::sleep_for(std::chrono::milliseconds(tick_interval_ms_.load()));
    }
}

void SimulatedMarketDataFeed::generate_order_book_update(const Symbol& symbol) {
    Price current_price = 0;
    {
        std::lock_guard<std::mutex> lock(symbols_mutex_);
        auto it = current_prices_.find(symbol);
        if (it == current_prices_.end()) return;
        current_price = it->second;
    }
    
    // Generate new price
    Price new_price = generate_next_price(symbol);
    {
        std::lock_guard<std::mutex> lock(symbols_mutex_);
        current_prices_[symbol] = new_price;
    }
    
    // Generate order book levels
    std::vector<PriceLevel> bids, asks;
    
    // Generate bid levels (below current price)
    int bid_levels = level_count_distribution_(gen_);
    for (int i = 0; i < bid_levels; ++i) {
        Price level_price = new_price - (i + 1) * 100; // 100 tick increments
        if (level_price > 0) {
            bids.push_back(generate_price_level(level_price, true));
        }
    }
    
    // Generate ask levels (above current price)
    int ask_levels = level_count_distribution_(gen_);
    for (int i = 0; i < ask_levels; ++i) {
        Price level_price = new_price + (i + 1) * 100; // 100 tick increments
        asks.push_back(generate_price_level(level_price, false));
    }
    
    // Create order book snapshot
    OrderBookSnapshot snapshot(symbol, std::chrono::high_resolution_clock::now());
    snapshot.bids = std::move(bids);
    snapshot.asks = std::move(asks);
    
    // Serialize snapshot (simplified)
    std::ostringstream oss;
    oss << "ORDER_BOOK_UPDATE|" << symbol << "|" << new_price;
    for (const auto& bid : snapshot.bids) {
        oss << "|BID:" << bid.price << ":" << bid.total_quantity;
    }
    for (const auto& ask : snapshot.asks) {
        oss << "|ASK:" << ask.price << ":" << ask.total_quantity;
    }
    
    // Send market data message
    if (market_data_callback_) {
        MarketDataMessage message(
            MarketDataType::ORDER_BOOK_UPDATE,
            symbol,
            std::chrono::high_resolution_clock::now(),
            oss.str()
        );
        market_data_callback_(message);
    }
}

void SimulatedMarketDataFeed::generate_trade(const Symbol& symbol) {
    Price current_price = 0;
    {
        std::lock_guard<std::mutex> lock(symbols_mutex_);
        auto it = current_prices_.find(symbol);
        if (it == current_prices_.end()) return;
        current_price = it->second;
    }
    
    // Generate trade price (slight variation from current price)
    double price_variation = price_distribution_(gen_) * volatility_.load() * current_price;
    Price trade_price = static_cast<Price>(current_price + price_variation);
    
    // Generate trade quantity
    Quantity trade_quantity = quantity_distribution_(gen_);
    
    // Serialize trade
    std::ostringstream oss;
    oss << "TRADE|" << symbol << "|" << trade_price << "|" << trade_quantity;
    
    // Send market data message
    if (market_data_callback_) {
        MarketDataMessage message(
            MarketDataType::TRADE,
            symbol,
            std::chrono::high_resolution_clock::now(),
            oss.str()
        );
        market_data_callback_(message);
    }
}

Price SimulatedMarketDataFeed::generate_next_price(const Symbol& symbol) {
    Price current_price = 0;
    {
        std::lock_guard<std::mutex> lock(symbols_mutex_);
        auto it = current_prices_.find(symbol);
        if (it == current_prices_.end()) return 10000;
        current_price = it->second;
    }
    
    // Generate price change using normal distribution
    double change_percent = price_distribution_(gen_) * volatility_.load();
    Price new_price = static_cast<Price>(current_price * (1.0 + change_percent));
    
    // Ensure price is positive and reasonable
    return std::max(new_price, static_cast<Price>(1));
}

PriceLevel SimulatedMarketDataFeed::generate_price_level(Price base_price, bool is_bid) {
    Quantity quantity = quantity_distribution_(gen_);
    uint32_t order_count = level_count_distribution_(gen_);
    
    return PriceLevel(base_price, quantity, order_count);
}

} // namespace trading


