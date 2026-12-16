#pragma once

#include <charconv>
#include <string_view>
#include <system_error>

namespace marketreplay::detail
{
    template <typename T>
    bool parse_positive_integer(std::string_view text, T& value)
    {
        if (text.empty())
        {
            return false;
        }

        T parsed{};
        const auto* end = text.data() + text.size();
        const auto [ptr, ec] = std::from_chars(text.data(), end, parsed);
        if (ec != std::errc{} || ptr != end || parsed <= 0)
        {
            return false;
        }

        value = parsed;
        return true;
    }
}
