#include "bfs.h"

#include <algorithm>
#include <atomic>
#include <limits>
#include <memory>
#include <numeric>
#include <utility>
#include <vector>

#include <parlay/parallel.h>

namespace bfs {

const std::size_t BLOCK_SIZE = 1024;
const std::size_t FILL_BLOCK_SIZE = 16384;
const std::size_t SCAN_THRESHOLD = 1024;

template <typename F>
void par_for(std::size_t l, std::size_t r, std::size_t block_size, const F& body) {
    if (r - l <= block_size) {
        for (std::size_t i = l; i < r; i++) {
            body(i);
        }
        return;
    }

    std::size_t m = l + (r - l) / 2;
    parlay::par_do(
        [&]{ par_for(l, m, block_size, body); },
        [&]{ par_for(m, r, block_size, body); }
    );
}

void up(std::size_t* offsets, std::size_t l, std::size_t r) {
    if (r - l <= SCAN_THRESHOLD) {
        // кажется в этом дз стандартные функции разрешены
        offsets[r - 1] = std::accumulate(offsets + l, offsets + r, 0);
        return;
    }

    std::size_t m = l + (r - l) / 2;
    parlay::par_do(
        [&] { up(offsets, l, m); },
        [&] { up(offsets, m, r); }
    );

    offsets[r - 1] += offsets[m - 1];
}

void down(std::size_t* offsets, std::size_t l, std::size_t r, std::size_t prefix) {
    if (r - l <= SCAN_THRESHOLD) {
        for (std::size_t i = l; i < r - 1; i++) {
            std::size_t size = offsets[i];
            offsets[i] = prefix;
            prefix += size;
        }

        offsets[r - 1] = prefix;
        return;
    }

    std::size_t m = (r + l) / 2;

    std::size_t right_prefix = prefix + offsets[m - 1];

    parlay::par_do(
        [&] { down(offsets, l, m, prefix); },
        [&] { down(offsets, m, r, right_prefix); }
    );
}

std::size_t exclusive_scan(std::size_t* offsets, std::size_t cnt) {
    if (cnt <= SCAN_THRESHOLD) {
        std::size_t total = 0;
        for (std::size_t i = 0; i < cnt; i++) {
            std::size_t size = offsets[i];
            offsets[i] = total;
            total += size;
        }
        return total;
    }

    up(offsets, 0, cnt);
    std::size_t total = offsets[cnt - 1];
    down(offsets, 0, cnt, 0);
    return total;
}

const std::size_t BITS = std::numeric_limits<std::uint64_t>::digits;

std::size_t word_count(std::size_t size) {
    return size / BITS + (size % BITS != 0);
}

// Изначально пробовал просто массив булов, но оказалось медленно, поэтому стал хванить used так
std::unique_ptr<std::atomic<std::uint64_t>[]> make_seen(std::size_t size) {
    std::size_t cnt = word_count(size);
    std::unique_ptr<std::atomic<std::uint64_t>[]> seen(new std::atomic<std::uint64_t>[cnt]);
    par_for(0, cnt, FILL_BLOCK_SIZE, [&](std::size_t i) {
        std::atomic_init(&seen[i], std::uint64_t{0});
    });
    return seen;
}

bool try_mark_seen(std::atomic<std::uint64_t>* seen, std::uint32_t vertex) {
    std::atomic<std::uint64_t>& word = seen[vertex / BITS];
    std::uint64_t bit = std::uint64_t{1} << (vertex % BITS);
    std::uint64_t current = word.load(std::memory_order_relaxed);
    // из-за того, что к одному значению теперь относятся несколько вершин, обновлять его пришлось так
    while ((current & bit) == 0) {
        // Интересный факт -- cas в плюсах ещё и значение на текущее обновляет
        if (word.compare_exchange_strong(current, current | bit, std::memory_order_relaxed)) {
            return true;
        }
    }
    return false;
}

void mark_unreachable(const std::atomic<std::uint64_t>* seen, std::int32_t* dist, std::size_t size) {
    par_for(0, word_count(size), BLOCK_SIZE, [&](std::size_t i) {
        const std::uint64_t word = seen[i].load(std::memory_order_relaxed);
        if (word == std::numeric_limits<std::uint64_t>::max()) {
            return;
        }
        std::size_t first = i * BITS;
        std::size_t last = std::min(first + BITS, size);
        for (std::size_t v = first; v < last; ++v) {
            if ((word & (std::uint64_t{1} << (v - first))) == 0) {
                dist[v] = UNREACHABLE;
            }
        }
    });
}

void expand_block(const Graph& graph, std::atomic<std::uint64_t>* seen,
                         std::uint32_t* first, std::uint32_t* last,
                         std::vector<std::uint32_t>& neighbour_buffer,
                         std::vector<std::uint32_t>& found_buffer) {
    std::vector<std::uint32_t> neighbours = std::move(neighbour_buffer);
    std::vector<std::uint32_t> found = std::move(found_buffer);
    found.clear();
    for (std::uint32_t* it = first; it != last; ++it) {
        graph.get_neighbours(*it, neighbours);
        for (std::uint32_t u : neighbours) {
            if (try_mark_seen(seen, u)) {
                found.push_back(u);
            }
        }
    }
    neighbour_buffer = std::move(neighbours);
    found_buffer = std::move(found);
}

std::unique_ptr<std::int32_t[]> bfs_par(const Graph& g, std::uint32_t start) {
    if (g.size() == 0) {
        return nullptr;
    }

    std::size_t size = g.size();
    std::unique_ptr<std::int32_t[]> dist(new std::int32_t[size]);
    std::unique_ptr<std::atomic<std::uint64_t>[]> seen = make_seen(size);
    try_mark_seen(seen.get(), start);
    dist[start] = 0;

    std::unique_ptr<std::uint32_t[]> frontier(new std::uint32_t[size]);
    std::unique_ptr<std::uint32_t[]> next_frontier(new std::uint32_t[size]);
    std::unique_ptr<std::size_t[]> offsets(new std::size_t[1 + (size - 1) / BLOCK_SIZE]);
    std::size_t frontier_size = 1;
    frontier[0] = start;
    std::vector<std::vector<std::uint32_t>> neighbours_by_block;
    std::vector<std::vector<std::uint32_t>> found_by_block;

    while (frontier_size != 0) {
        std::size_t block_count = 1 + (frontier_size - 1) / BLOCK_SIZE;
        if (found_by_block.size() < block_count) {
            // Не очень хорошо, так как при больших фронтирах может быть долгим, но на бенче работает,
            // а читается это приятнее, чем отдельные проходы без инициализации
            neighbours_by_block.resize(block_count);
            found_by_block.resize(block_count);
        }
        std::int32_t level = dist[frontier[0]];

        par_for(0, block_count, 1, [&](std::size_t b) {
            std::size_t first = b * BLOCK_SIZE;
            std::size_t last = std::min(first + BLOCK_SIZE, frontier_size);
            expand_block(g, seen.get(), frontier.get() + first, frontier.get() + last,
                         neighbours_by_block[b], found_by_block[b]);
            offsets[b] = found_by_block[b].size();
        });

        std::size_t next_size = exclusive_scan(offsets.get(), block_count);
        par_for(0, block_count, 1, [&](std::size_t b) {
            std::size_t pos = offsets[b];
            for (std::uint32_t u : found_by_block[b]) {
                next_frontier[pos++] = u;
                dist[u] = level + 1;
            }
        });

        frontier.swap(next_frontier);
        frontier_size = next_size;
    }

    mark_unreachable(seen.get(), dist.get(), size);
    return dist;
}

}
