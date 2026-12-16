#pragma once

#include "marketreplay/order.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

namespace marketreplay
{
    enum class RemoveResult
    {
        Removed,
        NotFound
    };

    enum class ReduceResult
    {
        Reduced,
        Removed,
        NotFound,
        InvalidQuantity
    };

    enum class AddResult
    {
        Added,
        InvalidOrder,
        DuplicateId
    };

    struct PriceLevel
    {
        Price price{};
        std::uint64_t total_quantity{};
        std::size_t order_count{};

        bool operator==(const PriceLevel&) const = default;
    };

    struct BookDepth
    {
        std::vector<PriceLevel> bids;
        std::vector<PriceLevel> asks;
    };

    class OrderBook
    {
    public:
        [[nodiscard]] AddResult add(const Order& order);

        [[nodiscard]] std::optional<Order> find(OrderId id) const;

        [[nodiscard]] std::size_t size() const noexcept;

        [[nodiscard]] bool empty() const noexcept;

        [[nodiscard]] RemoveResult remove(OrderId id);

        [[nodiscard]] ReduceResult reduce(OrderId id, Quantity quantity);

        [[nodiscard]] std::optional<Price> best_bid() const;

        [[nodiscard]] std::optional<Price> best_ask() const;

        // Up to max_levels distinct prices per side, best price first.
        [[nodiscard]] BookDepth depth(std::size_t max_levels) const;

    private:
        std::unordered_map<OrderId, Order> orders_;
    };
}
