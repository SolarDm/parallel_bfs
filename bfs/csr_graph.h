#pragma once

#include "graph.h"

#include <utility>
#include <vector>

namespace bfs {

// for tests
class CsrGraph final : public Graph {
public:
    CsrGraph(std::vector<std::size_t> offsets, std::vector<std::uint32_t> edges)
        : offsets_(std::move(offsets)), edges_(std::move(edges)) {}

    std::size_t size() const override { return offsets_.size() - 1; }

    std::vector<std::uint32_t> get_neighbours(std::uint32_t v) const override {
        std::vector<std::uint32_t> result;
        get_neighbours(v, result);
        return result;
    }

    void get_neighbours(std::uint32_t v, std::vector<std::uint32_t>& out) const override {
        const std::size_t i = static_cast<std::size_t>(v);
        out.assign(edges_.begin() + offsets_[i], edges_.begin() + offsets_[i + 1]);
    }

private:
    std::vector<std::size_t> offsets_;
    std::vector<std::uint32_t> edges_;
};

}
