#pragma once

#include <cstdint>
#include <random>
#include <string>

#include "../task_1/heuristics.hpp"
#include "../task_5/move_list.hpp"
#include "../task_6/msls_ils.hpp"  // TrajectoryPoint

// Destroy operators. Each one removes `fraction` of the selected nodes (30% by default).
enum class DestroyType {
    RandomNodes,       // randomly chosen nodes, anywhere in the cycle
    SingleSubpath,     // one subpath of consecutive nodes starting at a random position
    MultipleSubpaths,  // 3-5 subpaths of random lengths at random, non-overlapping positions
};

std::string destroy_name(DestroyType type);

struct LNSConfig {
    DestroyType destroy = DestroyType::RandomNodes;
    double destroy_fraction = 0.3;
    bool local_search = true;     // run LS after destroy-repair (LS on the start is always used)
    float regret_weight = 0.5f;   // weight of the 2-regret in the repair heuristic
};

struct LNSResult {
    Result best;
    int iterations = 0;  // iterations of the main loop (destroy-repair[-LS] applications)
};

// Removes nodes from `tour` according to `type`; the remaining nodes keep their
// order, so the result is a shorter cycle (the gaps are closed by direct edges).
Solution destroy(const Instance& inst, const Solution& tour, DestroyType type, double fraction,
                 std::mt19937& rng);

// Weighted 2-regret greedy cycle insertion that starts from a partial cycle and
// inserts nodes until the cycle has k nodes. Any unselected node may be inserted,
// including the ones removed by destroy.
Result repair(const Instance& inst, const Solution& partial, float regret_weight);

// Large Neighborhood Search: random start + LS, then destroy -> repair -> (LS) until
// `time_limit_ms` elapses. A new solution is accepted only if it is better.
// If `trajectory` is given, every iteration is recorded in it.
LNSResult large_neighborhood_search(const Instance& inst, double time_limit_ms,
                                    std::uint32_t seed, const LNSConfig& config,
                                    std::vector<TrajectoryPoint>* trajectory = nullptr);
