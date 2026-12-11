#include "lns.hpp"

#include <algorithm>
#include <chrono>
#include <climits>
#include <cmath>
#include <numeric>
#include <vector>

std::string destroy_name(DestroyType type) {
    switch (type) {
        case DestroyType::RandomNodes: return "random_nodes";
        case DestroyType::SingleSubpath: return "single_subpath";
        case DestroyType::MultipleSubpaths: return "multi_subpaths";
    }
    return "?";
}

namespace {

// Splits `total` into `parts` random positive integers (a random composition):
// choose parts-1 distinct cut points from 1..total-1 and take the differences.
std::vector<int> random_composition(int total, int parts, std::mt19937& rng) {
    std::vector<int> points(total - 1);
    std::iota(points.begin(), points.end(), 1);
    std::shuffle(points.begin(), points.end(), rng);
    points.resize(parts - 1);
    std::sort(points.begin(), points.end());

    std::vector<int> lengths;
    int prev = 0;
    for (int p : points) {
        lengths.push_back(p - prev);
        prev = p;
    }
    lengths.push_back(total - prev);
    return lengths;
}

}  // namespace

Solution destroy(const Instance& inst, const Solution& tour, DestroyType type, double fraction,
                 std::mt19937& rng) {
    (void)inst;
    const int k = static_cast<int>(tour.size());
    const int to_remove = static_cast<int>(std::lround(fraction * k));
    std::vector<char> removed(k, 0);  // indexed by position in `tour`

    switch (type) {
        case DestroyType::RandomNodes: {
            std::vector<int> positions(k);
            std::iota(positions.begin(), positions.end(), 0);
            std::shuffle(positions.begin(), positions.end(), rng);
            for (int i = 0; i < to_remove; ++i) removed[positions[i]] = 1;
            break;
        }
        case DestroyType::SingleSubpath: {
            const int start = std::uniform_int_distribution<int>(0, k - 1)(rng);
            for (int i = 0; i < to_remove; ++i) removed[(start + i) % k] = 1;
            break;
        }
        case DestroyType::MultipleSubpaths: {
            // m removed subpaths with random lengths (>= 1, summing to to_remove), separated
            // by m kept gaps with random lengths (>= 1, summing to k - to_remove), so the
            // subpaths never overlap or touch. The layout starts at a random position.
            const int m = std::uniform_int_distribution<int>(3, 5)(rng);
            const std::vector<int> removed_len = random_composition(to_remove, m, rng);
            const std::vector<int> kept_len = random_composition(k - to_remove, m, rng);
            int pos = std::uniform_int_distribution<int>(0, k - 1)(rng);
            for (int s = 0; s < m; ++s) {
                for (int i = 0; i < removed_len[s]; ++i) removed[(pos + i) % k] = 1;
                pos += removed_len[s] + kept_len[s];
            }
            break;
        }
    }

    Solution partial;
    partial.reserve(k - to_remove);
    for (int i = 0; i < k; ++i) {
        if (!removed[i]) partial.push_back(tour[i]);
    }
    return partial;
}

Result repair(const Instance& inst, const Solution& partial, float regret_weight) {
    const auto& d = inst.dist;
    const auto& c = inst.cost;
    const int k = inst.k();

    Result r;
    r.objective = evaluate(inst, partial);

    // The cycle is kept as a successor array: edge "a" means a -> succ[a].
    std::vector<int> succ(inst.n, -1);
    const int m0 = static_cast<int>(partial.size());
    for (int i = 0; i < m0; ++i) succ[partial[i]] = partial[(i + 1) % m0];
    int size = m0;

    // For every unselected node j: the best and the second best insertion cost
    // (delta1 <= delta2) and the edges where they are achieved (edge1, edge2).
    struct Insertion {
        long long delta1, delta2;
        int edge1, edge2;
    };
    std::vector<Insertion> ins(inst.n);
    std::vector<int> free_nodes;
    for (int j = 0; j < inst.n; ++j) {
        if (succ[j] == -1) free_nodes.push_back(j);
    }

    auto insertion_delta = [&](int j, int a) {
        const int b = succ[a];
        return static_cast<long long>(d[a][j]) + d[j][b] - d[a][b] + c[j];
    };
    auto offer = [](Insertion& x, long long delta, int edge) {
        if (delta < x.delta1) {
            x.delta2 = x.delta1;
            x.edge2 = x.edge1;
            x.delta1 = delta;
            x.edge1 = edge;
        } else if (delta < x.delta2) {
            x.delta2 = delta;
            x.edge2 = edge;
        }
    };
    auto recompute = [&](int j) {
        Insertion& x = ins[j];
        x = {LLONG_MAX, LLONG_MAX, -1, -1};
        const int first = partial[0];
        int a = first;
        do {
            offer(x, insertion_delta(j, a), a);
            a = succ[a];
        } while (a != first);
    };
    for (int j : free_nodes) recompute(j);

    while (size < k) {
        // Choose the node with the best weighted 2-regret value.
        int best_idx = -1;
        double best_value = 1e18;
        for (int idx = 0; idx < static_cast<int>(free_nodes.size()); ++idx) {
            const Insertion& x = ins[free_nodes[idx]];
            const long long regret = x.delta2 - x.delta1;
            // Maximize the regret and minimize the best insertion cost.
            const double value = -(regret_weight * regret) + (1.0 - regret_weight) * x.delta1;
            if (value < best_value) {
                best_value = value;
                best_idx = idx;
            }
        }
        const int v = free_nodes[best_idx];
        const int a = ins[v].edge1;
        const int b = succ[a];

        // Insert v into edge a -> b.
        r.objective += ins[v].delta1;
        succ[a] = v;
        succ[v] = b;
        ++size;
        free_nodes[best_idx] = free_nodes.back();
        free_nodes.pop_back();

        // Update the cached insertions: edge a -> b was replaced by a -> v and v -> b.
        // Only a node whose best or second best edge was a -> b needs a full recomputation;
        // for the others it is enough to also consider the two new edges.
        for (int j : free_nodes) {
            Insertion& x = ins[j];
            if (x.edge1 == a || x.edge2 == a) {
                recompute(j);
            } else {
                offer(x, insertion_delta(j, a), a);
                offer(x, insertion_delta(j, v), v);
            }
        }
    }

    // Read the cycle from the successor array.
    r.tour.reserve(k);
    int a = partial[0];
    do {
        r.tour.push_back(a);
        a = succ[a];
    } while (a != partial[0]);
    return r;
}

LNSResult large_neighborhood_search(const Instance& inst, double time_limit_ms,
                                    std::uint32_t seed, const LNSConfig& config,
                                    std::vector<TrajectoryPoint>* trajectory) {
    using Clock = std::chrono::steady_clock;
    const auto start_time = Clock::now();
    auto elapsed = [&] {
        return std::chrono::duration<double, std::milli>(Clock::now() - start_time).count();
    };
    std::mt19937 rng(seed);

    // Random start; local search is always applied to the initial solution.
    Result x = local_search_move_list(inst, random_solution(inst, rng).tour);
    int iterations = 0;
    if (trajectory) trajectory->push_back({elapsed(), x.objective, x.objective, x.objective});

    while (elapsed() < time_limit_ms) {
        const Solution partial = destroy(inst, x.tour, config.destroy, config.destroy_fraction, rng);
        Result y = repair(inst, partial, config.regret_weight);
        const long long repaired_obj = y.objective;
        if (config.local_search) y = local_search_move_list(inst, y.tour);
        ++iterations;

        const long long candidate_obj = y.objective;
        if (y.objective < x.objective) x = std::move(y);
        if (trajectory) trajectory->push_back({elapsed(), repaired_obj, candidate_obj, x.objective});
    }
    return {std::move(x), iterations};
}
