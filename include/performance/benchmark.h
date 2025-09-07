#pragma once

#include "../core/types.h"
#include <chrono>
#include <vector>
#include <string>
#include <atomic>
#include <mutex>

namespace trading {

// Performance metrics
struct PerformanceMetrics {
    std::atomic<uint64_t> total_orders_processed{0};
    std::atomic<uint64_t> total_trades_executed{0};
    std::atomic<uint64_t> total_latency_ns{0};
    std::atomic<uint64_t> peak_latency_ns{0};
    std::atomic<uint64_t> min_latency_ns{UINT64_MAX};
    
    std::chrono::steady_clock::time_point start_time;
    std::chrono::steady_clock::time_point end_time;
    
    void reset() {
        total_orders_processed.store(0);
        total_trades_executed.store(0);
        total_latency_ns.store(0);
        peak_latency_ns.store(0);
        min_latency_ns.store(UINT64_MAX);
        start_time = std::chrono::steady_clock::now();
    }
    
    double get_orders_per_second() const {
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(
            end_time - start_time).count();
        return duration > 0 ? static_cast<double>(total_orders_processed.load()) / duration : 0.0;
    }
    
    double get_trades_per_second() const {
        auto duration = std::chrono::duration_cast<std::chrono::seconds>(
            end_time - start_time).count();
        return duration > 0 ? static_cast<double>(total_trades_executed.load()) / duration : 0.0;
    }
    
    double get_average_latency_ns() const {
        uint64_t orders = total_orders_processed.load();
        return orders > 0 ? static_cast<double>(total_latency_ns.load()) / orders : 0.0;
    }
    
    double get_average_latency_us() const {
        return get_average_latency_ns() / 1000.0;
    }
    
    double get_average_latency_ms() const {
        return get_average_latency_ns() / 1000000.0;
    }
};

// Performance benchmarker
class PerformanceBenchmark {
public:
    PerformanceBenchmark();
    ~PerformanceBenchmark() = default;

    // Benchmarking
    void start_benchmark();
    void end_benchmark();
    void record_order_processed(uint64_t latency_ns);
    void record_trade_executed();
    
    // Metrics access
    const PerformanceMetrics& get_metrics() const { return metrics_; }
    void print_metrics() const;
    void reset_metrics();
    
    // Stress testing
    void run_stress_test(size_t num_orders, size_t num_symbols);
    void run_latency_test(size_t num_orders);

private:
    PerformanceMetrics metrics_;
    mutable std::mutex metrics_mutex_;
    
    // Helper methods
    void update_latency_metrics(uint64_t latency_ns);
};

} // namespace trading


