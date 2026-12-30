// Assignment 8: similarity measures and correlation for global convexity tests.
#pragma once

#include <vector>

#include "../common/instance.hpp"
#include "../common/solution.hpp"

enum class Measure { CommonEdges, CommonNodes };

// A solution (cycle) prepared for fast similarity computation.
struct EncodedSolution {
    std::vector<int> nodes;  // selected nodes in cycle order
    std::vector<int> next;   // next[v] = successor of v in the cycle, -1 if v is not selected
};

EncodedSolution encode(const Solution& tour, int n);

// Number of undirected edges present in both cycles.
int common_edges(const EncodedSolution& a, const EncodedSolution& b);

// Number of nodes selected in both solutions.
int common_nodes(const EncodedSolution& a, const EncodedSolution& b);

int similarity(const EncodedSolution& a, const EncodedSolution& b, Measure measure);

// For every solution: its average similarity to all OTHER solutions.
std::vector<double> average_similarity(const std::vector<EncodedSolution>& solutions,
                                       Measure measure);

// For every solution: its similarity to one reference solution.
std::vector<double> similarity_to_reference(const std::vector<EncodedSolution>& solutions,
                                            const EncodedSolution& reference, Measure measure);

// Pearson correlation coefficient. Returns NaN if it is undefined (fewer than
// two points or zero variance).
double pearson(const std::vector<double>& x, const std::vector<double>& y);
