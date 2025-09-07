#include <gtest/gtest.h>
#include "core/order.h"
#include "core/types.h"

using namespace trading;

class OrderTest : public ::testing::Test {
protected:
    void SetUp() override {
        symbol = "AAPL";
        order_id = 12345;
        quantity = 1000;
        price = 15000;
    }
    
    std::string symbol;
    OrderId order_id;
    Quantity quantity;
    Price price;
};

TEST_F(OrderTest, CreateOrder) {
    auto order = std::make_shared<Order>(order_id, symbol, Side::BUY, OrderType::LIMIT, quantity, price);
    
    EXPECT_EQ(order->id(), order_id);
    EXPECT_EQ(order->symbol(), symbol);
    EXPECT_EQ(order->side(), Side::BUY);
    EXPECT_EQ(order->type(), OrderType::LIMIT);
    EXPECT_EQ(order->quantity(), quantity);
    EXPECT_EQ(order->price(), price);
    EXPECT_EQ(order->status(), OrderStatus::NEW);
    EXPECT_EQ(order->filled_quantity(), 0);
    EXPECT_TRUE(order->is_buy());
    EXPECT_FALSE(order->is_sell());
    EXPECT_TRUE(order->is_limit());
    EXPECT_FALSE(order->is_market());
    EXPECT_TRUE(order->is_active());
}

TEST_F(OrderTest, OrderFills) {
    auto order = std::make_shared<Order>(order_id, symbol, Side::BUY, OrderType::LIMIT, quantity, price);
    
    // Partial fill
    order->add_fill(300);
    EXPECT_EQ(order->filled_quantity(), 300);
    EXPECT_EQ(order->remaining_quantity(), 700);
    EXPECT_EQ(order->status(), OrderStatus::PARTIALLY_FILLED);
    EXPECT_TRUE(order->is_active());
    
    // Complete fill
    order->add_fill(700);
    EXPECT_EQ(order->filled_quantity(), 1000);
    EXPECT_EQ(order->remaining_quantity(), 0);
    EXPECT_EQ(order->status(), OrderStatus::FILLED);
    EXPECT_FALSE(order->is_active());
}

TEST_F(OrderTest, MarketOrder) {
    auto order = std::make_shared<Order>(order_id, symbol, Side::SELL, OrderType::MARKET, quantity);
    
    EXPECT_EQ(order->price(), INVALID_PRICE);
    EXPECT_TRUE(order->is_market());
    EXPECT_FALSE(order->is_limit());
    EXPECT_TRUE(order->is_sell());
}

TEST_F(OrderTest, OrderStatusTransitions) {
    auto order = std::make_shared<Order>(order_id, symbol, Side::BUY, OrderType::LIMIT, quantity, price);
    
    EXPECT_EQ(order->status(), OrderStatus::NEW);
    
    order->set_status(OrderStatus::CANCELLED);
    EXPECT_EQ(order->status(), OrderStatus::CANCELLED);
    EXPECT_FALSE(order->is_active());
    
    order->set_status(OrderStatus::REJECTED);
    EXPECT_EQ(order->status(), OrderStatus::REJECTED);
    EXPECT_FALSE(order->is_active());
}


