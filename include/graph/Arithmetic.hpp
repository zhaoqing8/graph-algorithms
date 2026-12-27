#pragma once
#include <limits>
#include <stdexcept>

namespace graph_detail {
inline constexpr long long INF = std::numeric_limits<long long>::max();

inline long long add(long long a, long long b) {
    if ((b > 0 && a > INF - b) ||
        (b < 0 && a < std::numeric_limits<long long>::min() - b)) {
        throw std::overflow_error("integer addition overflow");
    }
    return a + b;
}

inline long long sub(long long a, long long b) {
    if ((b > 0 && a < std::numeric_limits<long long>::min() + b) ||
        (b < 0 && a > INF + b)) {
        throw std::overflow_error("integer subtraction overflow");
    }
    return a - b;
}

inline long long distanceAdd(long long a, long long b) {
    long long c = add(a, b);
    if (c == INF) {
        throw std::overflow_error("distance equals reserved INF sentinel");
    }
    return c;
}
}
