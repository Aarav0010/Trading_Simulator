cmake_minimum_required(VERSION 3.20)

# Find Google Test
find_package(GTest REQUIRED)

# Test executable
add_executable(trading_tests
    test_order.cpp
    test_order_book.cpp
    test_matching_engine.cpp
    test_risk_manager.cpp
    test_performance.cpp
)

# Include directories
target_include_directories(trading_tests PRIVATE ../include)

# Link libraries
target_link_libraries(trading_tests
    GTest::GTest
    GTest::Main
    ${Boost_LIBRARIES}
    Threads::Threads
)

# Add tests
include(GoogleTest)
gtest_discover_tests(trading_tests)


