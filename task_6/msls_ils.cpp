#include "msls_ils.hpp"

#include <algorithm>
#include <array>
#include <chrono>
#include <limits>
#include <numeric>
#include <random>
#include <vector>

namespace {

// Applies a single double-bridge (4-opt) move to `tour`.
// Splits the cycle into 4 segments (each of length >= 2) and reconnects
// S0 -> S1 -> S2 -> S3 as S0 -> S3 -> S2 -> S1.
void apply_double_bridge(Solution& tour, std::mt19937& rng) {
    const int k = static_cast<int>(tour.size());
    if (k < 8) return;

    // Rotate randomly so cut positions are not biased toward index 0.
    std::uniform_int_distribution<int> rot_dist(0, k - 1);
    std::rotate(tour.begin(), tour.begin() + rot_dist(rng), tour.end());

    // Choose 3 sorted cut points guaranteeing all 4 segments have length >= 2.
    const int slack = k - 8;
    std::uniform_int_distribution<int> cut_dist(0, slack);
    std::array<int, 3> x = {cut_dist(rng), cut_dist(rng), cut_dist(rng)};
    std::sort(x.begin(), x.end());

    const int i = 2 + x[0];
    const int j = 4 + x[1];
    const int l = 6 + x[2];

    Solution next_tour;
    next_tour.reserve(k);
    next_tour.insert(next_tour.end(), tour.begin(), tour.begin() + i);      // S0
    next_tour.insert(next_tour.end(), tour.begin() + l, tour.end());        // S3
    next_tour.insert(next_tour.end(), tour.begin() + j, tour.begin() + l);  // S2
    next_tour.insert(next_tour.end(), tour.begin() + i, tour.begin() + j);  // S1

    tour = std::move(next_tour);
}

// Replaces `num_swaps` distinct selected nodes in `tour` with distinct
// randomly chosen unselected nodes.
void apply_node_swaps(const Instance& inst, Solution& tour, int num_swaps, std::mt19937& rng) {
    const int k = static_cast<int>(tour.size());
    const int swaps = std::min({num_swaps, k, inst.n - k});
    if (swaps <= 0) return;

    std::vector<bool> in_tour(inst.n, false);
    for (int v : tour) in_tour[v] = true;

    std::vector<int> unselected;
    unselected.reserve(inst.n - k);
    for (int v = 0; v < inst.n; ++v) {
        if (!in_tour[v]) unselected.push_back(v);
    }

    std::vector<int> sel_indices(k);
    std::iota(sel_indices.begin(), sel_indices.end(), 0);

    std::shuffle(sel_indices.begin(), sel_indices.end(), rng);
    std::shuffle(unselected.begin(), unselected.end(), rng);

    for (int s = 0; s < swaps; ++s) {
        tour[sel_indices[s]] = unselected[s];
    }
}

Solution perturb(
    const Instance& inst,
    const Solution& current,
    const PerturbationConfig& config,
    std::mt19937& rng
) {
    Solution perturbed = current;

    for (int m = 0; m < config.double_bridge_moves; ++m) {
        apply_double_bridge(perturbed, rng);
    }

    if (config.node_swaps > 0) {
        apply_node_swaps(inst, perturbed, config.node_swaps, rng);
    }

    return perturbed;
}

}  // namespace

Result multiple_start_local_search(
    const Instance& inst,
    int num_iterations,
    std::uint32_t seed
) {
    std::mt19937 rng(seed);
    Result best;
    best.objective = std::numeric_limits<long long>::max();

    for (int iter = 0; iter < num_iterations; ++iter) {
        Result start = random_solution(inst, rng);
        Result candidate = local_search_move_list(inst, start.tour);

        if (candidate.objective < best.objective) {
            best = std::move(candidate);
        }
    }

    return best;
}

ILSResult iterated_local_search(
    const Instance& inst,
    double time_limit_ms,
    std::uint32_t seed,
    const PerturbationConfig& config,
    std::vector<TrajectoryPoint>* trajectory
) {
    using Clock = std::chrono::steady_clock;
    const auto start_time = Clock::now();

    std::mt19937 rng(seed);

    // Initial random solution + local search.
    Result initial = random_solution(inst, rng);
    Result best = local_search_move_list(inst, initial.tour);
    int ls_runs = 1;
    auto elapsed = [&] {
        return std::chrono::duration<double, std::milli>(Clock::now() - start_time).count();
    };
    if (trajectory) trajectory->push_back({elapsed(), best.objective, best.objective, best.objective});

    while (true) {
        const double elapsed_ms =
            std::chrono::duration<double, std::milli>(Clock::now() - start_time).count();
        if (elapsed_ms >= time_limit_ms) break;

        Solution perturbed = perturb(inst, best.tour, config, rng);
        Result candidate = local_search_move_list(inst, perturbed);
        ++ls_runs;

        const long long candidate_obj = candidate.objective;
        if (candidate.objective < best.objective) {
            best = std::move(candidate);
        }
        if (trajectory) {
            trajectory->push_back(
                {elapsed(), evaluate(inst, perturbed), candidate_obj, best.objective});
        }
    }

    return {std::move(best), ls_runs};
}