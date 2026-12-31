#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace bfs {

class Graph {
public:
    virtual ~Graph() = default;

    virtual std::size_t size() const = 0;

    virtual std::vector<std::uint32_t> get_neighbours(std::uint32_t v) const = 0;

    // out, чтобы память каждый раз не выделять
    virtual void get_neighbours(std::uint32_t v, std::vector<std::uint32_t>& out) const {
        out = get_neighbours(v);
    }
};

}
