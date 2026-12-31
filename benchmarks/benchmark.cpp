#include "bfs.h"
#include "cube_graph.h"

#include <chrono>
#include <exception>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <string_view>

namespace {

void verify_cube(const std::int32_t* distances, const bfs::CubeGraph& graph, std::uint32_t source) {
    const auto [sx, sy, sz] = graph.coordinates(source);
    const auto abs_diff = [](std::size_t a, std::size_t b) { return a > b ? a - b : b - a; };
    for (std::size_t v = 0; v < graph.size(); ++v) {
        const auto [x, y, z] = graph.coordinates(v);
        const auto expected = static_cast<std::int32_t>(
            abs_diff(x, sx) + abs_diff(y, sy) + abs_diff(z, sz));
        if (distances[v] != expected) {
            throw std::runtime_error("unexpected distance at vertex " + std::to_string(v));
        }
    }
}

}

int main(int argc, char** argv) {
    const std::string_view mode = argc > 1 ? argv[1] : "seq";
    if (argc > 2 || (mode != "seq" && mode != "par")) {
        std::cerr << "Usage: PARLAY_NUM_THREADS=N benchmark [seq|par]\n";
        return 1;
    }

    const auto traverse = mode == "seq" ? bfs::bfs_seq : bfs::bfs_par;
    try {
        const bfs::CubeGraph graph(500);
        std::mt19937_64 rng(887);
        const auto last_vertex = static_cast<std::uint32_t>(graph.size() - 1);
        std::uniform_int_distribution<std::uint32_t> pick(0, last_vertex);
        const auto source = pick(rng);
        const auto start = std::chrono::steady_clock::now();
        const auto distances = traverse(graph, source);
        const auto finish = std::chrono::steady_clock::now();

        verify_cube(distances.get(), graph, source);
        const std::chrono::duration<double> elapsed = finish - start;
        std::cout << std::setprecision(9) << elapsed.count() << '\n';
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
