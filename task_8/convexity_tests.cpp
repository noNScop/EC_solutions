#include "convexity_tests.hpp"

#include <cmath>
#include <limits>

EncodedSolution encode(const Solution& tour, int n) {
    EncodedSolution e;
    e.nodes.assign(tour.begin(), tour.end());
    e.next.assign(n, -1);
    for (size_t i = 0; i < e.nodes.size(); ++i)
        e.next[e.nodes[i]] = e.nodes[(i + 1) % e.nodes.size()];
    return e;
}

int common_edges(const EncodedSolution& a, const EncodedSolution& b) {
    int common = 0;
    for (const int u : a.nodes) {
        const int v = a.next[u];
        // The direction of traversal does not matter.
        if (b.next[u] == v || b.next[v] == u) ++common;
    }
    return common;
}

int common_nodes(const EncodedSolution& a, const EncodedSolution& b) {
    int common = 0;
    for (const int u : a.nodes)
        if (b.next[u] >= 0) ++common;
    return common;
}

int similarity(const EncodedSolution& a, const EncodedSolution& b, Measure measure) {
    return measure == Measure::CommonEdges ? common_edges(a, b) : common_nodes(a, b);
}

std::vector<double> average_similarity(const std::vector<EncodedSolution>& solutions,
                                       Measure measure) {
    const size_t count = solutions.size();
    std::vector<double> sums(count, 0.0);
    // Similarity is symmetric, so each pair is computed once.
    for (size_t i = 0; i < count; ++i) {
        for (size_t j = i + 1; j < count; ++j) {
            const int s = similarity(solutions[i], solutions[j], measure);
            sums[i] += s;
            sums[j] += s;
        }
    }
    if (count > 1)
        for (double& s : sums) s /= static_cast<double>(count - 1);
    return sums;
}

std::vector<double> similarity_to_reference(const std::vector<EncodedSolution>& solutions,
                                            const EncodedSolution& reference, Measure measure) {
    std::vector<double> result;
    result.reserve(solutions.size());
    for (const auto& s : solutions) result.push_back(similarity(s, reference, measure));
    return result;
}

double pearson(const std::vector<double>& x, const std::vector<double>& y) {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    if (x.size() != y.size() || x.size() < 2) return nan;

    double mean_x = 0, mean_y = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        mean_x += x[i];
        mean_y += y[i];
    }
    mean_x /= x.size();
    mean_y /= y.size();

    double cov = 0, var_x = 0, var_y = 0;
    for (size_t i = 0; i < x.size(); ++i) {
        const double dx = x[i] - mean_x, dy = y[i] - mean_y;
        cov += dx * dy;
        var_x += dx * dx;
        var_y += dy * dy;
    }
    if (var_x == 0 || var_y == 0) return nan;
    return cov / std::sqrt(var_x * var_y);
}
