#include "core/types.h"
#include "core/order.h"
#include "matching/matching_engine.h"
#include "market_data/simulated_feed.h"
#include "risk/risk_manager.h"
#include "performance/benchmark.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <random>
#include <vector>
#include <memory>

using namespace trading;

class TradingSimulator {
public:
    TradingSimulator() 
        : matching_engine_(std::make_unique<MatchingEngine>())
        , market_data_feed_(std::make_unique<SimulatedMarketDataFeed>())
        , risk_manager_(std::make_unique<RiskManager>())
        , benchmark_(std::make_unique<PerformanceBenchmark>()) {
        
        setup_callbacks();
    }

    void run_demo() {
        std::cout << "🚀 Starting High-Performance Trading Simulator Demo" << std::endl;
        std::cout << "=================================================" << std::endl;

        // Add symbols
        matching_engine_->add_symbol("AAPL");
        matching_engine_->add_symbol("GOOGL");
        matching_engine_->add_symbol("MSFT");

        // Start market data feed
        market_data_feed_->subscribe("AAPL");
        market_data_feed_->subscribe("GOOGL");
        market_data_feed_->subscribe("MSFT");
        market_data_feed_->start();

        // Run performance tests
        run_performance_tests();

        // Run trading simulation
        run_trading_simulation();

        // Stop market data feed
        market_data_feed_->stop();

        std::cout << "✅ Demo completed successfully!" << std::endl;
    }

private:
    std::unique_ptr<MatchingEngine> matching_engine_;
    std::unique_ptr<SimulatedMarketDataFeed> market_data_feed_;
    std::unique_ptr<RiskManager> risk_manager_;
    std::unique_ptr<PerformanceBenchmark> benchmark_;

    void setup_callbacks() {
        // Set up trade callback
        matching_engine_->set_trade_callback([this](const Trade& trade) {
            std::cout << "💰 Trade Executed: " << trade.symbol 
                      << " @ $" << trade.price 
                      << " x " << trade.quantity << std::endl;
            
            // Update risk manager
            risk_manager_->update_position(trade);
            benchmark_->record_trade_executed();
        });

        // Set up order callback
        matching_engine_->set_order_callback([this](const Order& order) {
            std::cout << "📋 Order " << order.id() << ": " 
                      << (order.is_buy() ? "BUY" : "SELL") << " " 
                      << order.quantity() << " " << order.symbol();
            
            if (order.is_limit()) {
                std::cout << " @ $" << order.price();
            }
            std::cout << " [" << static_cast<int>(order.status()) << "]" << std::endl;
        });

        // Set up market data callback
        market_data_feed_->set_market_data_callback([this](const MarketDataMessage& message) {
            // In a real system, this would update order books
            // For demo purposes, we'll just log occasionally
            static int message_count = 0;
            if (++message_count % 100 == 0) {
                std::cout << "📊 Market Data: " << message.symbol 
                          << " [" << static_cast<int>(message.type) << "]" << std::endl;
            }
        });
    }

    void run_performance_tests() {
        std::cout << "\n🔬 Running Performance Tests..." << std::endl;
        
        // Stress test
        benchmark_->run_stress_test(100000, 3);
        
        // Latency test
        benchmark_->run_latency_test(50000);
    }

    void run_trading_simulation() {
        std::cout << "\n📈 Running Trading Simulation..." << std::endl;
        
        std::vector<std::string> symbols = {"AAPL", "GOOGL", "MSFT"};
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> symbol_dist(0, symbols.size() - 1);
        std::uniform_int_distribution<> side_dist(0, 1);
        std::uniform_int_distribution<> quantity_dist(100, 1000);
        std::uniform_int_distribution<> price_dist(5000, 15000);

        // Generate and submit orders
        for (int i = 0; i < 1000; ++i) {
            auto start_time = std::chrono::high_resolution_clock::now();
            
            std::string symbol = symbols[symbol_dist(gen)];
            Side side = static_cast<Side>(side_dist(gen));
            Quantity quantity = quantity_dist(gen);
            Price price = price_dist(gen);
            
            auto order = std::make_shared<Order>(
                i + 1, symbol, side, OrderType::LIMIT, quantity, price
            );

            // Check risk before submitting
            auto risk_result = risk_manager_->check_order_risk(*order);
            if (risk_result != RiskCheckResult::PASS) {
                std::cout << "⚠️  Order rejected due to risk: " 
                          << static_cast<int>(risk_result) << std::endl;
                continue;
            }

            // Submit order
            bool success = matching_engine_->submit_order(order);
            
            auto end_time = std::chrono::high_resolution_clock::now();
            auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(
                end_time - start_time).count();
            
            benchmark_->record_order_processed(latency);

            if (i % 100 == 0) {
                // Print order book snapshot
                auto snapshot = matching_engine_->get_snapshot(symbol);
                std::cout << "\n📊 Order Book for " << symbol << ":" << std::endl;
                std::cout << "Bids: ";
                for (const auto& bid : snapshot.bids) {
                    std::cout << "$" << bid.price << "x" << bid.total_quantity << " ";
                }
                std::cout << "\nAsks: ";
                for (const auto& ask : snapshot.asks) {
                    std::cout << "$" << ask.price << "x" << ask.total_quantity << " ";
                }
                std::cout << std::endl;
            }

            // Small delay to simulate real trading
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }

        // Print final statistics
        print_final_statistics();
    }

    void print_final_statistics() {
        std::cout << "\n📊 Final Statistics:" << std::endl;
        std::cout << "===================" << std::endl;
        std::cout << "Total Orders: " << matching_engine_->get_total_orders() << std::endl;
        std::cout << "Total Trades: " << matching_engine_->get_total_trades() << std::endl;
        std::cout << "Symbols: " << matching_engine_->get_symbol_count() << std::endl;
        std::cout << "Average Latency: " << matching_engine_->get_average_latency_ns() / 1000.0 << " μs" << std::endl;
        
        // Risk statistics
        std::cout << "\n🛡️  Risk Statistics:" << std::endl;
        std::cout << "Total Exposure: " << risk_manager_->get_total_exposure() << std::endl;
        std::cout << "Total P&L: $" << risk_manager_->get_total_pnl() << std::endl;
        std::cout << "Drawdown: " << risk_manager_->get_drawdown_percent() << "%" << std::endl;
        std::cout << "Orders/Second: " << risk_manager_->get_orders_per_second() << std::endl;
    }
};

int main() {
    try {
        TradingSimulator simulator;
        simulator.run_demo();
    } catch (const std::exception& e) {
        std::cerr << "❌ Error: " << e.what() << std::endl;
        return 1;
    }
    
    return 0;
}


