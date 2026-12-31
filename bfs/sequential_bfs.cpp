#include "bfs.h"

#include <algorithm>
#include <queue>
#include <vector>

namespace bfs {

std::unique_ptr<std::int32_t[]> bfs_seq(const Graph& g, std::uint32_t start) {
    const std::size_t size = g.size();
    std::unique_ptr<std::int32_t[]> dist(new std::int32_t[size]);
    std::fill_n(dist.get(), size, UNREACHABLE);
    std::queue<std::uint32_t> order;
    // Чтобы использовать те же оптимизации, что и в параллельной версии
    std::vector<std::uint32_t> neighbours;

    dist[start] = 0;
    order.push(start);

    while (!order.empty()) {
        std::uint32_t cur = order.front();
        order.pop();

        g.get_neighbours(cur, neighbours);
        for (std::uint32_t u : neighbours) {
            if (dist[u] == UNREACHABLE) {
                dist[u] = dist[cur] + 1;
                order.push(u);
            }
        }
    }

    return dist;
}

}
