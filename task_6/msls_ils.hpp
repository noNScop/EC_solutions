#pragma once

#include "../task_1/heuristics.hpp"
#include "../task_5/move_list.hpp"

#include <cstdint>
#include <vector>

struct PerturbationConfig {
    // Number of double-bridge (4-opt) moves applied to the cycle structure.
    int double_bridge_moves = 1;

    // Number of distinct selected nodes randomly swapped with unselected nodes.
    int node_swaps = 6;
};

// One iteration of ILS/LNS, recorded only when a trajectory is requested.
struct TrajectoryPoint {
    double time_ms;         // time since the start of the run
    long long before_ls;    // objective after perturbation (ILS) or destroy-repair (LNS)
    long long candidate;    // objective after local search (= before_ls if LS is not used)
    long long current;      // objective of the current solution after acceptance
};

struct ILSResult {
    Result best;
    int ls_runs = 0;
};

// Multiple Start Local Search (MSLS):
// Runs `num_iterations` independent local searches from random starting solutions
// and returns the best solution found.
Result multiple_start_local_search(
    const Instance& inst,
    int num_iterations,
    std::uint32_t seed
);

// Iterated Local Search (ILS):
// Starts from a single random solution, runs local search, and repeatedly
// perturbs the current best solution + runs local search until `time_limit_ms`
// elapses. Returns the best solution found and the total number of LS runs.
// If `trajectory` is given, every iteration is recorded in it.
ILSResult iterated_local_search(
    const Instance& inst,
    double time_limit_ms,
    std::uint32_t seed,
    const PerturbationConfig& config = PerturbationConfig{},
    std::vector<TrajectoryPoint>* trajectory = nullptr
);