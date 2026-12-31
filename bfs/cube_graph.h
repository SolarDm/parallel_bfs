#pragma once

#include "graph.h"

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <vector>

namespace bfs {

class CubeGraph final : public Graph {
public:
    struct Cell {
        std::size_t x;
        std::size_t y;
        std::size_t z;
    };

    explicit CubeGraph(std::size_t side) : side_(side) {
        const std::size_t vertex_limit =
            static_cast<std::size_t>(std::numeric_limits<std::int32_t>::max()) + 1;
        if (side == 0 || side > vertex_limit / side / side) {
            throw std::invalid_argument("cube side is out of range");
        }
        plane_ = side * side;
        size_ = plane_ * side;
    }

    std::size_t size() const noexcept override { return size_; }

    Cell coordinates(std::size_t v) const noexcept {
        return {v / plane_, (v / side_) % side_, v % side_};
    }

    std::vector<std::uint32_t> get_neighbours(std::uint32_t vertex) const noexcept override {
        std::vector<std::uint32_t> neighbours;
        get_neighbours(vertex, neighbours);
        return neighbours;
    }

    void get_neighbours(std::uint32_t vertex, std::vector<std::uint32_t>& neighbours) const override {
        const std::size_t v = static_cast<std::size_t>(vertex);
        const Cell cell = coordinates(v);
        neighbours.clear();
        neighbours.reserve(6);
        if (cell.x != 0) {
            neighbours.push_back(static_cast<std::uint32_t>(v - plane_));
        }
        if (cell.x + 1 < side_) {
            neighbours.push_back(static_cast<std::uint32_t>(v + plane_));
        }
        if (cell.y != 0) {
            neighbours.push_back(static_cast<std::uint32_t>(v - side_));
        }
        if (cell.y + 1 < side_) {
            neighbours.push_back(static_cast<std::uint32_t>(v + side_));
        }
        if (cell.z != 0) {
            neighbours.push_back(static_cast<std::uint32_t>(v - 1));
        }
        if (cell.z + 1 < side_) {
            neighbours.push_back(static_cast<std::uint32_t>(v + 1));
        }
    }

private:
    std::size_t side_;
    std::size_t plane_;
    std::size_t size_;
};

}
