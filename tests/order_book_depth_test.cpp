#include "marketreplay/order_book.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <vector>

namespace marketreplay
{
    TEST(OrderBookDepthTest, EmptyBookAndZeroLimitHaveNoLevels)
    {
        OrderBook book;
        const auto empty = book.depth(3);
        EXPECT_TRUE(empty.bids.empty());
        EXPECT_TRUE(empty.asks.empty());

        ASSERT_EQ(book.add({1, Side::Buy, 101, 10}), AddResult::Added);
        ASSERT_EQ(book.add({2, Side::Sell, 102, 20}), AddResult::Added);
        const auto zero = book.depth(0);
        EXPECT_TRUE(zero.bids.empty());
        EXPECT_TRUE(zero.asks.empty());
        EXPECT_EQ(book.size(), 2U);
    }

    TEST(OrderBookDepthTest, LimitsDistinctPricesPerSideAndAggregatesAtTheCutoff)
    {
        std::vector<Order> orders{
            {1, Side::Buy, 100, 10}, {2, Side::Sell, 105, 20},
            {3, Side::Buy, 102, 30}, {4, Side::Sell, 103, 40},
            {5, Side::Buy, 101, 50}, {6, Side::Sell, 104, 60},
            {7, Side::Buy, 101, 15}, {8, Side::Sell, 104, 25}
        };
        const std::vector<PriceLevel> bids{{102, 30, 1}, {101, 65, 2}};
        const std::vector<PriceLevel> asks{{103, 40, 1}, {104, 85, 2}};

        for (int pass = 0; pass < 2; ++pass)
        {
            OrderBook book;
            for (const auto& order : orders)
            {
                ASSERT_EQ(book.add(order), AddResult::Added);
            }

            const auto depth = book.depth(2);
            EXPECT_EQ(depth.bids, bids);
            EXPECT_EQ(depth.asks, asks);
            EXPECT_EQ(book.size(), orders.size());
            std::reverse(orders.begin(), orders.end());
        }
    }

    TEST(OrderBookDepthTest, KeepsSidesSeparateAtEqualAndCrossedPrices)
    {
        OrderBook book;
        ASSERT_EQ(book.add({1, Side::Buy, 100, 2}), AddResult::Added);
        ASSERT_EQ(book.add({2, Side::Sell, 100, 5}), AddResult::Added);
        ASSERT_EQ(book.add({3, Side::Sell, 99, 7}), AddResult::Added);

        const auto depth = book.depth(5);
        EXPECT_EQ(depth.bids, (std::vector<PriceLevel>{{100, 2, 1}}));
        EXPECT_EQ(depth.asks, (std::vector<PriceLevel>{{99, 7, 1}, {100, 5, 1}}));
    }

    TEST(OrderBookDepthTest, SumsBeyondSingleOrderRangeWithoutReservingTheLimit)
    {
        OrderBook book;
        constexpr auto max_quantity = std::numeric_limits<Quantity>::max();
        ASSERT_EQ(book.add({1, Side::Sell, 100, max_quantity}), AddResult::Added);
        ASSERT_EQ(book.add({2, Side::Sell, 100, 1}), AddResult::Added);

        const auto depth = book.depth(std::numeric_limits<std::size_t>::max());
        EXPECT_TRUE(depth.bids.empty());
        EXPECT_EQ(depth.asks, (std::vector<PriceLevel>{{100, 4'294'967'296ULL, 2}}));
    }

    TEST(OrderBookDepthTest, SnapshotsReflectOnlySuccessfulChanges)
    {
        OrderBook book;
        ASSERT_EQ(book.add({1, Side::Buy, 101, 10}), AddResult::Added);
        ASSERT_EQ(book.add({2, Side::Buy, 101, 20}), AddResult::Added);
        ASSERT_EQ(book.add({3, Side::Buy, 100, 30}), AddResult::Added);
        const auto before = book.depth(1);

        ASSERT_EQ(book.reduce(1, 4), ReduceResult::Reduced);
        ASSERT_EQ(book.reduce(2, 21), ReduceResult::InvalidQuantity);
        ASSERT_EQ(book.add({3, Side::Buy, 102, 40}), AddResult::DuplicateId);
        EXPECT_EQ(book.depth(1).bids, (std::vector<PriceLevel>{{101, 26, 2}}));

        ASSERT_EQ(book.reduce(1, 6), ReduceResult::Removed);
        EXPECT_EQ(book.depth(1).bids, (std::vector<PriceLevel>{{101, 20, 1}}));
        ASSERT_EQ(book.remove(2), RemoveResult::Removed);
        EXPECT_EQ(book.depth(1).bids, (std::vector<PriceLevel>{{100, 30, 1}}));
        EXPECT_EQ(before.bids, (std::vector<PriceLevel>{{101, 30, 2}}));
        EXPECT_TRUE(before.asks.empty());
    }
}
