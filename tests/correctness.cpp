#include "bfs.h"
#include "csr_graph.h"

#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace {

struct TestCase {
    std::string name;
    bfs::CsrGraph graph;
    std::uint32_t source;
    std::vector<std::int32_t> expected;
};

std::vector<TestCase> make_cases() {
    std::vector<TestCase> cases{
        {"singleton", {{0, 0}, {}}, 0, {0}},
        {"cycle and duplicate edges", {{0, 1, 1, 5, 6}, {3, 0, 0, 2, 3, 2}}, 2, {1, -1, 0, 1}}
    };

    const std::uint32_t width = 16 * 1024;
    const auto target = 2 * width;
    std::vector<std::size_t> offsets{0};
    std::vector<std::uint32_t> edges;
    for (std::uint32_t v = 0; v < width; ++v) {
        edges.push_back(width + (v % 1024) * 16 + v / 1024);
        edges.push_back(target);
        offsets.push_back(edges.size());
    }
    offsets.resize(target + 2, edges.size());
    for (std::uint32_t v = 0; v < width; ++v) {
        edges.push_back(v);
    }
    offsets.push_back(edges.size());
    std::vector<std::int32_t> expected(target + 2, 2);
    std::fill_n(expected.begin(), width, 1);
    expected.back() = 0;
    cases.push_back({"shared target", {std::move(offsets), std::move(edges)},
                     target + 1, std::move(expected)});
    return cases;
}

}

int main(int argc, char** argv) {
    const std::string_view mode = argc == 2 ? argv[1] : "";
    if (mode != "seq" && mode != "par") {
        std::cerr << "Usage: correctness_tests seq|par\n";
        return 1;
    }

    const auto traverse = mode == "seq" ? bfs::bfs_seq : bfs::bfs_par;
    try {
        for (const auto& test : make_cases()) {
            const auto size = test.graph.size();
            if (test.expected.size() != size) {
                throw std::runtime_error("unexpected size of expected distances: " + test.name);
            }
            const auto distances = traverse(test.graph, test.source);
            if (!std::equal(test.expected.begin(), test.expected.end(), distances.get())) {
                throw std::runtime_error("unexpected distances: " + test.name);
            }
        }
        std::cout << "OK: " << mode << '\n';
    } catch (const std::exception& error) {
        std::cerr << "FAIL: " << error.what() << '\n';
        return 1;
    }
}
