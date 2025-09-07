#include "performance/benchmark.h"
#include <iostream>
#include <iomanip>
#include <algorithm>

namespace trading {

PerformanceBenchmark::PerformanceBenchmark() {
    metrics_.reset();
}

void PerformanceBenchmark::start_benchmark() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metrics_.reset();
    metrics_.start_time = std::chrono::steady_clock::now();
}

void PerformanceBenchmark::end_benchmark() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metrics_.end_time = std::chrono::steady_clock::now();
}

void PerformanceBenchmark::record_order_processed(uint64_t latency_ns) {
    metrics_.total_orders_processed.fetch_add(1);
    update_latency_metrics(latency_ns);
}

void PerformanceBenchmark::record_trade_executed() {
    metrics_.total_trades_executed.fetch_add(1);
}

void PerformanceBenchmark::print_metrics() const {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    
    std::cout << "\n=== PERFORMANCE METRICS ===" << std::endl;
    std::cout << "Orders Processed: " << metrics_.total_orders_processed.load() << std::endl;
    std::cout << "Trades Executed: " << metrics_.total_trades_executed.load() << std::endl;
    std::cout << "Orders/Second: " << std::fixed << std::setprecision(2) 
              << metrics_.get_orders_per_second() << std::endl;
    std::cout << "Trades/Second: " << std::fixed << std::setprecision(2) 
              << metrics_.get_trades_per_second() << std::endl;
    std::cout << "Average Latency: " << std::fixed << std::setprecision(3) 
              << metrics_.get_average_latency_us() << " μs" << std::endl;
    std::cout << "Peak Latency: " << metrics_.peak_latency_ns.load() / 1000.0 << " μs" << std::endl;
    std::cout << "Min Latency: " << metrics_.min_latency_ns.load() / 1000.0 << " μs" << std::endl;
    std::cout << "========================\n" << std::endl;
}

void PerformanceBenchmark::reset_metrics() {
    std::lock_guard<std::mutex> lock(metrics_mutex_);
    metrics_.reset();
}

void PerformanceBenchmark::run_stress_test(size_t num_orders, size_t num_symbols) {
    std::cout << "Running stress test with " << num_orders 
              << " orders across " << num_symbols << " symbols..." << std::endl;
    
    start_benchmark();
    
    // This would be implemented with actual order generation
    // For now, we'll simulate the test
    for (size_t i = 0; i < num_orders; ++i) {
        // Simulate order processing latency
        auto start = std::chrono::high_resolution_clock::now();
        
        // Simulate some work
        volatile int dummy = 0;
        for (int j = 0; j < 1000; ++j) {
            dummy += j;
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        
        record_order_processed(latency);
        
        if (i % 10000 == 0) {
            record_trade_executed();
        }
    }
    
    end_benchmark();
    print_metrics();
}

void PerformanceBenchmark::run_latency_test(size_t num_orders) {
    std::cout << "Running latency test with " << num_orders << " orders..." << std::endl;
    
    start_benchmark();
    
    std::vector<uint64_t> latencies;
    latencies.reserve(num_orders);
    
    for (size_t i = 0; i < num_orders; ++i) {
        auto start = std::chrono::high_resolution_clock::now();
        
        // Simulate order processing
        volatile int dummy = 0;
        for (int j = 0; j < 100; ++j) {
            dummy += j;
        }
        
        auto end = std::chrono::high_resolution_clock::now();
        auto latency = std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count();
        
        latencies.push_back(latency);
        record_order_processed(latency);
    }
    
    end_benchmark();
    
    // Calculate percentiles
    std::sort(latencies.begin(), latencies.end());
    
    std::cout << "\n=== LATENCY PERCENTILES ===" << std::endl;
    std::cout << "P50: " << latencies[num_orders * 0.5] / 1000.0 << " μs" << std::endl;
    std::cout << "P90: " << latencies[num_orders * 0.9] / 1000.0 << " μs" << std::endl;
    std::cout << "P95: " << latencies[num_orders * 0.95] / 1000.0 << " μs" << std::endl;
    std::cout << "P99: " << latencies[num_orders * 0.99] / 1000.0 << " μs" << std::endl;
    std::cout << "P99.9: " << latencies[static_cast<size_t>(num_orders * 0.999)] / 1000.0 << " μs" << std::endl;
    std::cout << "========================\n" << std::endl;
    
    print_metrics();
}

void PerformanceBenchmark::update_latency_metrics(uint64_t latency_ns) {
    metrics_.total_latency_ns.fetch_add(latency_ns);
    
    // Update peak latency
    uint64_t current_peak = metrics_.peak_latency_ns.load();
    while (latency_ns > current_peak && 
           !metrics_.peak_latency_ns.compare_exchange_weak(current_peak, latency_ns)) {
        // Retry if another thread updated peak_latency_ns
    }
    
    // Update min latency
    uint64_t current_min = metrics_.min_latency_ns.load();
    while (latency_ns < current_min && 
           !metrics_.min_latency_ns.compare_exchange_weak(current_min, latency_ns)) {
        // Retry if another thread updated min_latency_ns
    }
}

} // namespace trading


