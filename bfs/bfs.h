#pragma once

#include "graph.h"

#include <cstdint>
#include <memory>

namespace bfs {

const std::int32_t UNREACHABLE = -1;

std::unique_ptr<std::int32_t[]> bfs_seq(const Graph& g, std::uint32_t start);
std::unique_ptr<std::int32_t[]> bfs_par(const Graph& g, std::uint32_t start);

}
