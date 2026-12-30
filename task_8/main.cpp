// Assignment 8: global convexity (fitness-distance correlation) tests.
// Usage: task_8 output_dir instance1.csv good1.txt [instance2.csv good2.txt ...]
//   good*.txt is a very good solution of the preceding instance, in the format
//   of the results/*/best/ files (comma-separated node indices).

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <vector>

#include "../common/instance.hpp"
#include "../common/solution.hpp"
#include "../task_1/heuristics.hpp"
#include "../task_3/local_search.hpp"
#include "convexity_tests.hpp"

namespace fs = std::filesystem;

constexpr int RUNS = 1000;

// One chart: similarity of each local optimum, for one reference and one measure.
struct Series {
    std::string reference;  // "average", "best" or "good"
    Measure measure;
    std::vector<double> values;  // one per local optimum
    int skip;                    // index left out of the chart, -1 if none
    double correlation;
    int points;
};

const char* measure_name(Measure m) { return m == Measure::CommonEdges ? "edges" : "nodes"; }

bool load_solution(const Instance& inst, const std::string& path, Solution& tour,
                   std::string& error) {
    std::ifstream in(path);
    if (!in) {
        error = "cannot open file";
        return false;
    }
    tour.clear();
    char c;
    std::string number;
    auto flush = [&]() {
        if (number.empty()) return true;
        if (number.size() > 9 || std::stoi(number) >= inst.n) return false;
        tour.push_back(std::stoi(number));
        number.clear();
        return true;
    };
    while (in.get(c)) {
        if (std::isdigit(static_cast<unsigned char>(c))) {
            number += c;
        } else if (c == ',' || std::isspace(static_cast<unsigned char>(c))) {
            if (!flush()) break;
        } else {
            error = std::string("unexpected character '") + c + "'";
            return false;
        }
    }
    if (!flush()) {
        error = "node index out of range: " + number;
        return false;
    }
    return validate(inst, tour, &error);
}

// Correlation between objective and similarity, without the skipped solution.
void correlate(Series& s, const std::vector<double>& objectives) {
    std::vector<double> x, y;
    for (int i = 0; i < static_cast<int>(objectives.size()); ++i) {
        if (i == s.skip) continue;
        x.push_back(objectives[i]);
        y.push_back(s.values[i]);
    }
    s.correlation = pearson(x, y);
    s.points = static_cast<int>(x.size());
}

int main(int argc, char** argv) {
    if (argc < 4 || (argc - 2) % 2 != 0) {
        std::cerr << "Usage: " << argv[0]
                  << " output_dir instance.csv good_solution.txt [instance.csv good.txt ...]\n";
        return 1;
    }
    const fs::path out_dir = argv[1];
    fs::create_directories(out_dir / "best");

    std::ofstream data(out_dir / "similarities.csv");
    data << "instance,run,objective,average_edges,average_nodes,best_edges,best_nodes,"
            "good_edges,good_nodes\n";
    std::ofstream corr(out_dir / "correlations.csv");
    corr << "instance,reference,measure,correlation,points,reference_objective\n";
    std::ofstream tables(out_dir / "tables.md");
    tables << "## Correlation between objective and similarity\n\n"
              "| Instance | Similarity to | Common edges | Common nodes |\n"
              "|---|---|---|---|\n";

    for (int a = 2; a + 1 < argc; a += 2) {
        const Instance inst = load_instance(argv[a]);

        // Load the good solution first, so a wrong path fails before the long part.
        Solution good;
        std::string error;
        if (!load_solution(inst, argv[a + 1], good, error)) {
            std::cerr << "Invalid good solution " << argv[a + 1] << " for " << inst.name << ": "
                      << error << "\n";
            return 1;
        }
        const long long good_obj = evaluate(inst, good);

        std::printf("%s: running greedy local search %d times...\n", inst.name.c_str(), RUNS);
        std::fflush(stdout);

        std::vector<Solution> optima;
        std::vector<EncodedSolution> encoded;
        std::vector<double> objectives;
        for (int run = 0; run < RUNS; ++run) {
            std::mt19937 rng(run);  // same seeding as in Assignment 3
            const Solution start = random_solution(inst, rng).tour;
            const Result r = local_search(inst, start, SearchType::Greedy,
                                          IntraMove::EdgesExchange, rng);
            if (!validate(inst, r.tour, &error)) {
                std::cerr << "Invalid solution: " << inst.name << " run " << run << ": " << error
                          << "\n";
                return 1;
            }
            optima.push_back(r.tour);
            encoded.push_back(encode(r.tour, inst.n));
            objectives.push_back(static_cast<double>(evaluate(inst, r.tour)));
        }

        const int best = static_cast<int>(
            std::min_element(objectives.begin(), objectives.end()) - objectives.begin());
        const long long best_obj = static_cast<long long>(objectives[best]);
        double obj_sum = 0;
        for (const double o : objectives) obj_sum += o;
        const double obj_max = *std::max_element(objectives.begin(), objectives.end());

        std::printf("  local optima: av %.2f (%lld - %.0f)\n", obj_sum / RUNS, best_obj, obj_max);
        std::printf("  good solution: %lld\n", good_obj);
        if (good_obj >= best_obj)
            std::printf("  WARNING: the good solution is not better than the best local optimum\n");

        std::ofstream best_file(out_dir / "best" / (inst.name + "_best_of_1000.txt"));
        for (size_t i = 0; i < optima[best].size(); ++i)
            best_file << (i ? "," : "") << optima[best][i];
        best_file << "\n";

        const EncodedSolution good_encoded = encode(good, inst.n);
        const Measure measures[] = {Measure::CommonEdges, Measure::CommonNodes};

        // Order matches the columns of similarities.csv.
        std::vector<Series> series;
        for (const Measure m : measures)
            series.push_back({"average", m, average_similarity(encoded, m), -1, 0, 0});
        for (const Measure m : measures)
            series.push_back(
                {"best", m, similarity_to_reference(encoded, encoded[best], m), best, 0, 0});
        for (const Measure m : measures)
            series.push_back(
                {"good", m, similarity_to_reference(encoded, good_encoded, m), -1, 0, 0});

        for (auto& s : series) {
            correlate(s, objectives);
            const std::string ref_obj = s.reference == "best"   ? std::to_string(best_obj)
                                        : s.reference == "good" ? std::to_string(good_obj)
                                                                : "";
            corr << inst.name << "," << s.reference << "," << measure_name(s.measure) << ","
                 << s.correlation << "," << s.points << "," << ref_obj << "\n";
            std::printf("  %-8s %-6s r = %7.4f\n", s.reference.c_str(), measure_name(s.measure),
                        s.correlation);
        }

        for (int run = 0; run < RUNS; ++run) {
            data << inst.name << "," << run << "," << static_cast<long long>(objectives[run]);
            for (const auto& s : series) {
                data << ",";
                if (run != s.skip) data << s.values[run];  // empty = not on the chart
            }
            data << "\n";
        }

        const char* labels[] = {"all other local optima (average)", "best of 1000 local optima",
                                "very good solution"};
        for (int i = 0; i < 3; ++i) {
            char row[256];
            std::snprintf(row, sizeof row, "| %s | %s | %.4f | %.4f |\n", inst.name.c_str(),
                          labels[i], series[2 * i].correlation, series[2 * i + 1].correlation);
            tables << row;
        }
    }

    std::printf("Results saved to %s\n", out_dir.string().c_str());
    return 0;
}
