#pragma once

#include "../core/market_data.h"
#include "../core/types.h"
#include <thread>
#include <atomic>
#include <random>
#include <unordered_set>
#include <queue>
#include <mutex>
#include <condition_variable>

namespace trading {

// Market data generator for simulation
class SimulatedMarketDataFeed : public MarketDataFeed {
public:
    SimulatedMarketDataFeed();
    ~SimulatedMarketDataFeed();

    // MarketDataFeed interface
    void start() override;
    void stop() override;
    bool is_running() const override;
    void subscribe(const Symbol& symbol) override;
    void unsubscribe(const Symbol& symbol) override;
    
    // Configuration
    void set_tick_interval_ms(uint32_t interval_ms);
    void set_volatility(double volatility);
    void set_initial_price(const Symbol& symbol, Price price);
    
    // Market data callback
    using MarketDataCallback = std::function<void(const MarketDataMessage&)>;
    void set_market_data_callback(MarketDataCallback callback);

private:
    // Market data generation
    void generate_market_data();
    void generate_order_book_update(const Symbol& symbol);
    void generate_trade(const Symbol& symbol);
    
    // Price simulation
    Price generate_next_price(const Symbol& symbol);
    PriceLevel generate_price_level(Price base_price, bool is_bid);
    
    // Threading
    std::thread worker_thread_;
    std::atomic<bool> running_;
    std::atomic<bool> should_stop_;
    
    // Configuration
    std::atomic<uint32_t> tick_interval_ms_;
    std::atomic<double> volatility_;
    
    // Symbol management
    std::unordered_set<Symbol> subscribed_symbols_;
    std::unordered_map<Symbol, Price> current_prices_;
    std::mutex symbols_mutex_;
    
    // Market data callback
    MarketDataCallback market_data_callback_;
    
    // Random number generation
    std::random_device rd_;
    std::mt19937 gen_;
    std::normal_distribution<double> price_distribution_;
    std::uniform_int_distribution<Quantity> quantity_distribution_;
    std::uniform_int_distribution<uint32_t> level_count_distribution_;
};

} // namespace trading


