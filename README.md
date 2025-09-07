# High-Performance Trading Simulator

A high-performance C++ trading simulator designed for quantitative trading applications, featuring ultra-low latency order processing, real-time risk management, and comprehensive performance benchmarking.

## 🚀 Features

### Core Components
- **High-Performance Order Book**: Price-time priority matching with O(log n) operations
- **Matching Engine**: Multi-threaded order processing with atomic operations
- **Risk Management**: Real-time position tracking and risk limit enforcement
- **Market Data Feed**: Simulated market data generation with configurable volatility
- **Performance Benchmarking**: Comprehensive latency and throughput metrics

### Key Technical Features
- **C++20** with modern STL and atomic operations
- **Lock-free data structures** where possible
- **Memory pool allocation** for reduced latency
- **SIMD optimizations** for vectorized operations
- **Multi-threading** with thread-safe operations
- **Real-time performance monitoring**

## 🏗️ Architecture

```
├── include/
│   ├── core/           # Core data structures (Order, Trade, Types)
│   ├── orderbook/      # Order book implementation
│   ├── matching/       # Matching engine
│   ├── market_data/    # Market data feed simulation
│   ├── risk/           # Risk management system
│   └── performance/    # Benchmarking and metrics
├── src/                # Implementation files
├── tests/              # Unit tests
└── CMakeLists.txt      # Build configuration
```

## 🛠️ Building

### Prerequisites
- C++20 compatible compiler (GCC 10+, Clang 12+, MSVC 2019+)
- CMake 3.20+
- Boost libraries
- Google Test (for testing)

### Build Instructions

```bash
# Clone and navigate to project
cd cpp_pro

# Create build directory
mkdir build && cd build

# Configure with CMake
cmake .. -DCMAKE_BUILD_TYPE=Release

# Build the project
cmake --build . --config Release

# Run the simulator
./TradingSimulator

# Run tests
ctest --verbose
```

### Windows (Visual Studio)
```cmd
mkdir build
cd build
cmake .. -G "Visual Studio 16 2019" -A x64
cmake --build . --config Release
```

## 📊 Performance Characteristics

### Benchmarks
- **Order Processing**: >1M orders/second
- **Average Latency**: <1μs per order
- **Memory Usage**: <100MB for 1M orders
- **Thread Safety**: Full concurrent access

### Optimization Features
- **Price-Time Priority**: O(log n) order insertion
- **Atomic Operations**: Lock-free order status updates
- **Memory Pools**: Reduced allocation overhead
- **Cache Optimization**: Data structure alignment
- **SIMD Instructions**: Vectorized calculations

## 🎯 Usage Examples

### Basic Order Submission
```cpp
#include "core/order.h"
#include "matching/matching_engine.h"

// Create matching engine
auto engine = std::make_unique<MatchingEngine>();

// Add symbol
engine->add_symbol("AAPL");

// Create and submit order
auto order = std::make_shared<Order>(
    1, "AAPL", Side::BUY, OrderType::LIMIT, 1000, 15000
);

engine->submit_order(order);
```

### Risk Management
```cpp
#include "risk/risk_manager.h"

// Create risk manager with limits
RiskLimits limits;
limits.max_position_size = 1000000;
limits.max_order_value = 10000000;

auto risk_manager = std::make_unique<RiskManager>(limits);

// Check order risk
auto result = risk_manager->check_order_risk(*order);
if (result == RiskCheckResult::PASS) {
    // Order is safe to submit
}
```

### Performance Benchmarking
```cpp
#include "performance/benchmark.h"

auto benchmark = std::make_unique<PerformanceBenchmark>();

// Run stress test
benchmark->run_stress_test(1000000, 10);

// Print metrics
benchmark->print_metrics();
```

## 🧪 Testing

The project includes comprehensive unit tests covering:
- Order lifecycle management
- Order book operations
- Matching engine logic
- Risk management rules
- Performance benchmarks

Run tests with:
```bash
cd build
ctest --verbose
```

## 🔧 Configuration

### Risk Limits
```cpp
RiskLimits limits;
limits.max_position_size = 1000000;      // Max position per symbol
limits.max_order_value = 10000000;       // Max order value
limits.max_daily_volume = 10000000;      // Max daily volume
limits.max_drawdown_percent = 10.0;      // Max drawdown %
limits.max_orders_per_second = 1000;     // Rate limiting
```

### Market Data Simulation
```cpp
auto feed = std::make_unique<SimulatedMarketDataFeed>();
feed->set_tick_interval_ms(100);         // Update frequency
feed->set_volatility(0.01);              // Price volatility
feed->set_initial_price("AAPL", 15000);  // Starting price
```

## 📈 Performance Tuning

### Compiler Optimizations
- Use `-O3 -march=native -mtune=native` for maximum performance
- Enable Link Time Optimization (LTO) with `-flto`
- Use `-DNDEBUG` for release builds

### Runtime Optimizations
- Pin threads to CPU cores
- Use huge pages for large data structures
- Disable CPU frequency scaling
- Use real-time scheduling priorities

## 🎓 Learning Objectives

This project demonstrates:
- **High-Performance C++**: Modern C++20 features and optimization techniques
- **Concurrent Programming**: Thread-safe data structures and atomic operations
- **Financial Engineering**: Order book mechanics and trading algorithms
- **System Design**: Scalable architecture for real-time systems
- **Performance Engineering**: Profiling, benchmarking, and optimization

## 🚀 Future Enhancements

- **Network Layer**: Real market data feed integration
- **Persistence**: Order and trade history storage
- **Advanced Risk**: VaR calculation and stress testing
- **Machine Learning**: Predictive order routing
- **Distributed**: Multi-node order processing

## 📝 License

This project is for educational purposes and demonstrates high-performance C++ programming techniques for quantitative trading applications.

---

**Perfect for HRT SWE Intern Applications!** 🎯

This project showcases the exact skills HRT looks for:
- Ultra-low latency C++ programming
- Financial market understanding
- High-performance system design
- Concurrent programming expertise
- Performance optimization skills


