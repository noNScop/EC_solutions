// Assignment 6: Multiple Start Local Search (MSLS) and Iterated Local Search (ILS).
// Usage: task_6 output_dir instance1.csv [instance2.csv ...]
//   e.g. ./build/task_6 results/task_6 data/TSPA.csv data/TSPB.csv

#include <algorithm>
#include <chrono>
#include <climits>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "../common/instance.hpp"
#include "../common/solution.hpp"
#include "../task_1/heuristics.hpp"
#include "../task_2/regret_heuristics.hpp"
#include "../task_5/move_list.hpp"
#include "msls_ils.hpp"

namespace fs = std::filesystem;

constexpr int META_RUNS = 20;         // MSLS and ILS runs per instance (seeds 1..20)
constexpr int MSLS_ITERATIONS = 400;  // Basic LS runs per MSLS run
constexpr int LS_BASELINE_RUNS = 200; // Baseline LS runs (matches task_5)
constexpr float REGRET_WEIGHT = 0.6f;

// Grid of ILS perturbation parameters to test (every combination is evaluated).
const std::vector<int> DOUBLE_BRIDGE_VALUES = {0, 1, 2, 3};
const std::vector<int> NODE_SWAP_VALUES = {4, 8, 12, 16};

enum class TableMetric { Objective, TimeMs, LsRuns };

struct RunOutcome {
    Result result;
    int ls_runs = 0;
};

struct Stats {
    std::string instance, method;
    long long obj_min, obj_max;
    double obj_avg, time_min, time_max, time_avg;  // times in ms
    int ls_runs_min, ls_runs_max;
    double ls_runs_avg;
};

bool starts_with(const std::string& s, const std::string& prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

// Runs a method `num_runs` times with index `first_index .. first_index + num_runs - 1`,
// validates every result, logs to `all_csv`, writes the best tour, and returns summary stats.
bool run_experiment(const Instance& inst, const std::string& method_name, int first_index,
                    int num_runs, const std::function<RunOutcome(int)>& fn,
                    std::ofstream& all_csv, const fs::path& out_dir, Stats& out_stats) {
    Stats s{inst.name, method_name, LLONG_MAX, LLONG_MIN, 0.0, 1e300, 0.0, 0.0,
            INT_MAX,   INT_MIN,     0.0};
    Solution best;

    for (int i = 0; i < num_runs; ++i) {
        const int run_idx = first_index + i;

        const auto t0 = std::chrono::steady_clock::now();
        const RunOutcome outcome = fn(run_idx);
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();

        const Result& r = outcome.result;
        std::string error;
        if (!validate(inst, r.tour, &error)) {
            std::cerr << "Invalid solution: " << inst.name << " " << method_name
                      << " run " << run_idx << ": " << error << "\n";
            return false;
        }
        const long long obj = evaluate(inst, r.tour);
        if (obj != r.objective) {
            std::cerr << "Objective mismatch: " << inst.name << " " << method_name
                      << " run " << run_idx << ": tracked " << r.objective
                      << ", evaluated " << obj << "\n";
            return false;
        }

        all_csv << inst.name << "," << method_name << "," << run_idx << "," << obj << "," << ms
                << "," << outcome.ls_runs << "\n";

        s.obj_avg += obj;
        s.time_avg += ms;
        s.obj_max = std::max(s.obj_max, obj);
        s.time_min = std::min(s.time_min, ms);
        s.time_max = std::max(s.time_max, ms);
        s.ls_runs_avg += outcome.ls_runs;
        s.ls_runs_min = std::min(s.ls_runs_min, outcome.ls_runs);
        s.ls_runs_max = std::max(s.ls_runs_max, outcome.ls_runs);

        if (obj < s.obj_min) {
            s.obj_min = obj;
            best = r.tour;
        }
    }

    s.obj_avg /= num_runs;
    s.time_avg /= num_runs;
    s.ls_runs_avg /= num_runs;

    if (starts_with(method_name, "ils")) {
        std::printf("%-6s %-26s obj %10.2f (%lld - %lld)   time %9.3f ms   ls_runs %.2f (%d - %d)\n",
                    inst.name.c_str(), method_name.c_str(), s.obj_avg, s.obj_min, s.obj_max,
                    s.time_avg, s.ls_runs_avg, s.ls_runs_min, s.ls_runs_max);
    } else {
        std::printf("%-6s %-26s obj %10.2f (%lld - %lld)   time %9.3f ms\n",
                    inst.name.c_str(), method_name.c_str(), s.obj_avg, s.obj_min, s.obj_max,
                    s.time_avg);
    }
    std::fflush(stdout);

    std::ofstream best_file(out_dir / "best" / (inst.name + "_" + method_name + ".txt"));
    for (size_t i = 0; i < best.size(); ++i) best_file << (i ? "," : "") << best[i];
    best_file << "\n";

    out_stats = s;
    return true;
}

// Writes a table in the report format: rows = methods, columns = "av (min – max)" per instance.
void write_table(std::ostream& out, const std::vector<Stats>& stats,
                 const std::vector<std::string>& instances, TableMetric metric,
                 const std::string& method_prefix = "") {
    out << "| Method |";
    for (const auto& name : instances) out << " " << name << " |";
    out << "\n|---|";
    for (size_t i = 0; i < instances.size(); ++i) out << "---|";
    out << "\n";

    std::vector<std::string> methods;
    for (const auto& s : stats) {
        if (!method_prefix.empty() && !starts_with(s.method, method_prefix)) continue;
        if (std::find(methods.begin(), methods.end(), s.method) == methods.end())
            methods.push_back(s.method);
    }

    char cell[128];
    for (const auto& method : methods) {
        out << "| " << method << " |";
        for (const auto& name : instances) {
            for (const auto& s : stats) {
                if (s.instance != name || s.method != method) continue;
                if (metric == TableMetric::TimeMs) {
                    std::snprintf(cell, sizeof cell, "%.3f (%.3f – %.3f)", s.time_avg, s.time_min,
                                  s.time_max);
                } else if (metric == TableMetric::LsRuns) {
                    std::snprintf(cell, sizeof cell, "%.2f (%d – %d)", s.ls_runs_avg,
                                  s.ls_runs_min, s.ls_runs_max);
                } else {
                    std::snprintf(cell, sizeof cell, "%.2f (%lld – %lld)", s.obj_avg, s.obj_min,
                                  s.obj_max);
                }
                out << " " << cell << " |";
            }
        }
        out << "\n";
    }
}

int main(int argc, char** argv) {
    if (argc < 3) {
        std::cerr << "Usage: " << argv[0] << " output_dir instance.csv [instance.csv ...]\n";
        return 1;
    }
    const fs::path out_dir = argv[1];
    fs::create_directories(out_dir / "best");

    std::ofstream all(out_dir / "all_runs.csv");
    all << "instance,method,run,objective,time_ms,ls_runs\n";

    std::vector<Stats> stats;
    std::vector<std::string> instances;

    for (int a = 2; a < argc; ++a) {
        const Instance inst = load_instance(argv[a]);
        instances.push_back(inst.name);

        Stats s;

        // 1. Best construction heuristic (Assignment 2): run from every starting node 0..n-1.
        if (!run_experiment(
                inst, "regret_2_nn_any_w0.6", 0, inst.n,
                [&](int start_node) -> RunOutcome {
                    return {regret_2_nn_any(inst, start_node, REGRET_WEIGHT), 0};
                },
                all, out_dir, s)) {
            return 1;
        }
        stats.push_back(s);

        // 2. Best local search (Assignment 5): 200 runs with seeds 0..199.
        if (!run_experiment(
                inst, "ls_move_list", 0, LS_BASELINE_RUNS,
                [&](int seed) -> RunOutcome {
                    std::mt19937 rng(static_cast<std::uint32_t>(seed));
                    Solution start = random_solution(inst, rng).tour;
                    return {local_search_move_list(inst, start), 1};
                },
                all, out_dir, s)) {
            return 1;
        }
        stats.push_back(s);

        // 3. MSLS: 20 runs with seeds 1..20, 400 LS iterations each.
        Stats msls_stats;
        if (!run_experiment(
                inst, "msls", 1, META_RUNS,
                [&](int seed) -> RunOutcome {
                    Result r = multiple_start_local_search(
                        inst, MSLS_ITERATIONS, static_cast<std::uint32_t>(seed));
                    return {std::move(r), MSLS_ITERATIONS};
                },
                all, out_dir, msls_stats)) {
            return 1;
        }
        stats.push_back(msls_stats);

        // 4. ILS grid search: 20 runs with seeds 1..20, time limit = average MSLS running time.
        const double ils_time_limit_ms = msls_stats.time_avg;
        for (int db : DOUBLE_BRIDGE_VALUES) {
            for (int ns : NODE_SWAP_VALUES) {
                if (db == 0 && ns == 0) continue;  // Skip no-op perturbation

                const PerturbationConfig cfg{db, ns};
                const std::string name =
                    "ils_db" + std::to_string(db) + "_ns" + std::to_string(ns);

                if (!run_experiment(
                        inst, name, 1, META_RUNS,
                        [&](int seed) -> RunOutcome {
                            ILSResult r = iterated_local_search(
                                inst, ils_time_limit_ms, static_cast<std::uint32_t>(seed), cfg);
                            return {std::move(r.best), r.ls_runs};
                        },
                        all, out_dir, s)) {
                    return 1;
                }
                stats.push_back(s);
            }
        }
    }

    std::ofstream summary(out_dir / "summary.csv");
    summary << "instance,method,obj_min,obj_max,obj_avg,"
               "time_min_ms,time_max_ms,time_avg_ms,"
               "ls_runs_min,ls_runs_max,ls_runs_avg\n";
    for (const auto& s : stats) {
        summary << s.instance << "," << s.method << "," << s.obj_min << "," << s.obj_max << ","
                << s.obj_avg << "," << s.time_min << "," << s.time_max << "," << s.time_avg << ","
                << s.ls_runs_min << "," << s.ls_runs_max << "," << s.ls_runs_avg << "\n";
    }

    std::ofstream tables(out_dir / "tables.md");
    tables << "## Objective function: av (min – max)\n\n";
    write_table(tables, stats, instances, TableMetric::Objective);
    tables << "\n## Running time [ms]: av (min – max)\n\n";
    write_table(tables, stats, instances, TableMetric::TimeMs);
    tables << "\n## Number of basic LS runs (ILS): av (min – max)\n\n";
    write_table(tables, stats, instances, TableMetric::LsRuns, "ils");

    return 0;
}