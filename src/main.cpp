#include "marketreplay/order_event_csv.hpp"
#include "marketreplay/version.hpp"
#include "parse_positive_integer.hpp"

#include <cstddef>
#include <fstream>
#include <iostream>
#include <optional>
#include <string_view>
#include <variant>
#include <vector>

namespace {
    void print_levels(std::string_view label, const std::vector<marketreplay::PriceLevel>& levels)
    {
        std::cout << label << " (price, quantity, orders):\n";
        if (levels.empty()) {
            std::cout << "  N/A\n";
        }

        for (const auto& level : levels) {
            std::cout << "  " << level.price << ", " << level.total_quantity
                      << ", " << level.order_count << '\n';
        }
    }
}

int main(int argc, char* argv[])
{
    using namespace marketreplay;

    if (argc == 1) {
        std::cout << "MarketReplay " << version() << " ready\n";
        return 0;
    }

    if ((argc != 3 && argc != 5) || std::string_view{argv[1]} != "replay"
        || (argc == 5 && std::string_view{argv[3]} != "--depth")) {
        std::cerr << "Usage: marketreplay replay <csv-path> [--depth <levels>]\n";
        return 1;
    }

    std::size_t depth_levels = 0;
    if (argc == 5 && !detail::parse_positive_integer(argv[4], depth_levels)) {
        std::cerr << "Invalid depth: expected a positive integer\n";
        return 1;
    }

    std::ifstream input(argv[2]);

    if (!input.is_open()) {
        std::cerr << "Failed to open CSV file: " << argv[2] << '\n';
        return 1;
    }

    const auto parsed = parse_order_events_csv(input);

    if (const auto* error = std::get_if<CsvParseError>(&parsed)) {
        std::cerr << "CSV error at line " << error->line
                  << ": " << error->reason << '\n';
        return 1;
    }

    const auto& events = std::get<std::vector<OrderEvent>>(parsed);

    OrderBook book;
    const auto results = replay_events(book, events);

    std::size_t accepted = 0;

    for (const auto& result : results) {
        const bool success =
            result == EventResult{AddResult::Added}
            || result == EventResult{ReduceResult::Reduced}
            || result == EventResult{ReduceResult::Removed}
            || result == EventResult{RemoveResult::Removed};

        if (success) {
            ++accepted;
        }
    }

    std::cout << "Events: " << events.size() << '\n'
              << "Accepted: " << accepted << '\n'
              << "Rejected: " << results.size() - accepted << '\n'
              << "Remaining orders: " << book.size() << '\n'
              << "Prices: internal scaled integer units (scale "
              << price_scale << ")\n";

    const auto print_price = [](
        const char* label,
        const std::optional<Price>& price
    ) {
        std::cout << label;

        if (price.has_value()) {
            std::cout << *price;
        } else {
            std::cout << "N/A";
        }

        std::cout << '\n';
    };

    if (depth_levels == 0) {
        print_price("Best bid: ", book.best_bid());
        print_price("Best ask: ", book.best_ask());
        return 0;
    }

    const auto depth = book.depth(depth_levels);
    const auto best_price = [](const std::vector<PriceLevel>& levels) -> std::optional<Price> {
        return levels.empty() ? std::nullopt : std::optional{levels.front().price};
    };
    print_price("Best bid: ", best_price(depth.bids));
    print_price("Best ask: ", best_price(depth.asks));
    print_levels("Bids", depth.bids);
    print_levels("Asks", depth.asks);

    return 0;
}
