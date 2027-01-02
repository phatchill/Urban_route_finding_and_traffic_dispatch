#include "bellman_ford.h"
#include "bfs_dfs.h"
#include "dijkstra.h"
#include "graph.h"

#include <chrono>
#include <cmath>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kRuns = 5;
volatile double gWarmupChecksum = 0.0;
volatile long long gWarmupSecondary = 0;

template <typename Run, typename Checksum, typename Secondary>
void measure(Run run, Checksum checksum, Secondary secondary) {
    // Untimed warmup run to reduce cold-cache/page-fault spikes on run 1.
    const auto warmup = run();
    gWarmupChecksum = static_cast<double>(checksum(warmup));
    gWarmupSecondary = static_cast<long long>(secondary(warmup));
    std::cout << "WARMUP_DONE\n" << std::flush;

    for (int iteration = 1; iteration <= kRuns; ++iteration) {
        const auto start = std::chrono::steady_clock::now();
        const auto result = run();
        const auto stop = std::chrono::steady_clock::now();
        const std::chrono::duration<double, std::milli> elapsed = stop - start;

        std::cout << "RUN," << iteration << ',' << std::setprecision(9)
                  << elapsed.count() << ',' << std::setprecision(17)
                  << checksum(result) << ',' << secondary(result) << '\n'
                  << std::flush;
    }
}

std::vector<std::vector<AdjEdge>> makeAdjacency(const Graph& graph) {
    std::vector<std::vector<AdjEdge>> adjacency(graph.nodes.size());
    for (const Arc& arc : graph.arcs) {
        if (!std::isfinite(arc.length) || arc.length < 0.0) {
            throw std::runtime_error(
                "Dijkstra requires finite, non-negative LENGTH weights");
        }
        adjacency[arc.from].push_back({arc.to, arc.length});
    }
    return adjacency;
}
} // namespace

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: benchmark_worker <dataset-folder> <algorithm>\n";
        return 2;
    }

    try {
        const std::filesystem::path datasetDir(argv[1]);
        const std::string algorithm(argv[2]);
        Graph graph;
        graph.load((datasetDir / "nodes.csv").string(),
                   (datasetDir / "edges.csv").string());
        if (graph.nodes.empty()) {
            throw std::runtime_error("dataset contains no nodes");
        }

        const int nodeCount = static_cast<int>(graph.nodes.size());
        const int start = 0;
        const int target = nodeCount - 1;
        std::cout << "META," << nodeCount << ',' << graph.arcs.size() << '\n'
                  << std::flush;

        if (algorithm == "bellman_ford") {
            measure(
                [&]() { return bellmanFord(graph, start, WeightMode::LENGTH); },
                [](const BFResult& result) {
                    return result.dist.empty() ? 0.0 : result.dist.back();
                },
                [](const BFResult& result) { return result.hasNegCycle ? 1 : 0; });
        } else if (algorithm == "bfs_fewest_segments") {
            measure(
                [&]() { return fewestSegments(graph, start, target); },
                [](const Route& route) { return route.found ? route.length : -1.0; },
                [](const Route& route) {
                    return route.path.empty()
                               ? 0
                               : static_cast<int>(route.path.size()) - 1;
                });
        } else if (algorithm == "zero_one_bfs_fewest_turns") {
            measure(
                [&]() { return fewestTurns(graph, start, target); },
                [](const Route& route) { return route.found ? route.length : -1.0; },
                [](const Route& route) { return route.turns; });
        } else if (algorithm == "dfs_reachable") {
            measure(
                [&]() { return reachableFrom(graph, start); },
                [](const std::vector<bool>& reached) {
                    int count = 0;
                    for (bool node : reached) {
                        count += node ? 1 : 0;
                    }
                    return count;
                },
                [](const std::vector<bool>& reached) {
                    return static_cast<int>(reached.size());
                });
        } else if (algorithm == "connected_components") {
            measure(
                [&]() { return connectedComponents(graph); },
                [](const std::vector<std::vector<int>>& components) {
                    return static_cast<int>(components.size());
                },
                [](const std::vector<std::vector<int>>& components) {
                    int count = 0;
                    for (const auto& component : components) {
                        count += static_cast<int>(component.size());
                    }
                    return count;
                });
        } else if (algorithm == "dijkstra_array" ||
                   algorithm == "dijkstra_indexed_heap") {
            const auto adjacency = makeAdjacency(graph);
            if (algorithm == "dijkstra_array") {
                measure(
                    [&]() {
                        return dijkstraArray(nodeCount, adjacency, start);
                    },
                    [](const DijkstraResult& result) {
                        return result.dist.empty() ? 0.0 : result.dist.back();
                    },
                    [](const DijkstraResult& result) {
                        return result.relaxations;
                    });
            } else {
                measure(
                    [&]() {
                        return dijkstraIndexedHeap(nodeCount, adjacency, start);
                    },
                    [](const DijkstraResult& result) {
                        return result.dist.empty() ? 0.0 : result.dist.back();
                    },
                    [](const DijkstraResult& result) {
                        return result.relaxations;
                    });
            }
        } else {
            throw std::runtime_error("unknown algorithm: " + algorithm);
        }
    } catch (const std::exception& error) {
        std::cerr << "ERROR: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
