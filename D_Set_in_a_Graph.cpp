// Douae Salhi - 202338060032
// Problem D: Set in a Graph
// SCC condensation + layered maximum-weight closure via minimum cut.
// Reachability reduction: O((n+m) + E log E + E*n/64) worst-case.
// At most 10*n flow nodes and 10*m + 9*n + n directed arcs.
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

using i64 = long long;

// Highest-label push-relabel maximum flow with periodic global relabeling.
// Vertices that cannot reach the sink in the residual graph need not discharge
// their excess back to the source when only the maximum-flow value is needed.
class MaxFlow {
    struct Edge { int to, next, cap; };
    std::vector<Edge> edges;
    std::vector<int> head, height, cur, count, q;
    std::vector<int> excess;
    std::vector<std::vector<int>> buckets;
    int N, highest = -1, S = -1, T = -1;
    std::size_t work = 0;

    void activate(int u) {
        if (u != S && u != T && excess[u] > 0 && height[u] < N) {
            buckets[height[u]].push_back(u);
            highest = std::max(highest, height[u]);
        }
    }
    void globalRelabel() {
        std::fill(height.begin(), height.end(), N);
        int front = 0, back = 0;
        q[back++] = T;
        height[T] = 0;
        while (front < back) {
            int u = q[front++];
            for (int p = head[u]; p != -1; p = edges[p].next) {
                int v = edges[p].to;
                if (v != S && height[v] == N && edges[p ^ 1].cap > 0) {
                    height[v] = height[u] + 1;
                    q[back++] = v;
                }
            }
        }
        cur = head;
        std::fill(count.begin(), count.end(), 0);
        for (auto& b : buckets) b.clear();
        highest = -1;
        for (int u = 0; u < N; ++u) {
            ++count[height[u]];
            activate(u);
        }
        work = 0;
    }
    void gap(int h) {
        // No residual path to the sink can cross a missing height.
        for (int v = 0; v < N; ++v) {
            if (height[v] > h && height[v] < N) {
                --count[height[v]];
                height[v] = N;
                ++count[N];
            }
        }
    }
    void discharge(int u) {
        while (excess[u] > 0 && height[u] < N) {
            int& p = cur[u];
            if (p == -1) {
                int old = height[u], newer = N;
                for (int a = head[u]; a != -1; a = edges[a].next) {
                    ++work;
                    if (edges[a].cap > 0)
                        newer = std::min(newer, height[edges[a].to] + 1);
                }
                --count[old];
                height[u] = newer;
                ++count[newer];
                p = head[u];
                if (old > 0 && count[old] == 0) gap(old);
                continue;
            }
            ++work;
            Edge& e = edges[p];
            int v = e.to;
            if (e.cap > 0 && height[u] == height[v] + 1) {
                bool wasEmpty = excess[v] == 0;
                int f = std::min(excess[u], e.cap);
                e.cap -= f;
                edges[p ^ 1].cap += f;
                excess[u] -= f;
                excess[v] += f;
                if (wasEmpty) activate(v);
            } else p = e.next;
        }
    }

public:
    MaxFlow(int n, std::size_t arcCount)
        : head(n, -1), height(n), cur(n), count(n + 1), q(n),
          excess(n, 0), buckets(n), N(n) {
        edges.reserve(2 * arcCount);
    }
    void addEdge(int u, int v, int cap) {
        edges.push_back({v, head[u], cap});
        head[u] = static_cast<int>(edges.size()) - 1;
        edges.push_back({u, head[v], 0});
        head[v] = static_cast<int>(edges.size()) - 1;
    }
    int maxFlow(int s, int t, int bound) {
        S = s; T = t;
        // Saturate outgoing source edges to initialize a preflow.
        for (int p = head[S]; p != -1; p = edges[p].next) {
            int f = edges[p].cap;
            if (!f) continue;
            edges[p].cap = 0;
            edges[p ^ 1].cap += f;
            excess[edges[p].to] += f;
            excess[S] -= f;
        }
        globalRelabel();
        const std::size_t threshold = 4 * edges.size() + N;
        while (highest >= 0 && excess[T] < bound) {
            auto& b = buckets[highest];
            if (b.empty()) {
                --highest;
                continue;
            }
            int u = b.back();
            b.pop_back();
            if (height[u] != highest || excess[u] == 0) continue;
            discharge(u);
            if (work > threshold) globalRelabel();
        }
        return excess[T];
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    if (!(std::cin >> n >> m)) return 0;
    std::vector<int> d(n);
    for (int& x : d) std::cin >> x;
    std::vector<i64> w(n);
    for (i64& x : w) std::cin >> x;
    std::vector<std::vector<int>> g(n), rg(n);
    for (int i = 0; i < m; ++i) {
        int u, v;
        std::cin >> u >> v;
        --u; --v;
        g[u].push_back(v);
        rg[v].push_back(u);
    }

    // Iterative Kosaraju: finish order in the original graph.
    std::vector<unsigned char> seen(n, 0);
    std::vector<int> order;
    order.reserve(n);
    for (int start = 0; start < n; ++start) {
        if (seen[start]) continue;
        std::vector<std::pair<int, std::size_t>> stack;
        stack.emplace_back(start, 0);
        seen[start] = 1;
        while (!stack.empty()) {
            int u = stack.back().first;
            auto& i = stack.back().second;
            if (i < g[u].size()) {
                int v = g[u][i++];
                if (!seen[v]) {
                    seen[v] = 1;
                    stack.emplace_back(v, 0);
                }
            } else {
                order.push_back(u);
                stack.pop_back();
            }
        }
    }

    // The resulting component IDs are in topological order of the DAG.
    std::vector<int> comp(n, -1);
    int C = 0;
    for (int i = n - 1; i >= 0; --i) {
        int s = order[i];
        if (comp[s] != -1) continue;
        std::vector<int> stack{s};
        comp[s] = C;
        while (!stack.empty()) {
            int u = stack.back();
            stack.pop_back();
            for (int v : rg[u]) {
                if (comp[v] == -1) {
                    comp[v] = C;
                    stack.push_back(v);
                }
            }
        }
        ++C;
    }

    std::vector<std::vector<int>> dag(C);
    for (int u = 0; u < n; ++u)
        for (int v : g[u])
            if (comp[u] != comp[v]) dag[comp[u]].push_back(comp[v]);

    // Reduce redundant DAG arcs using reachability bitsets. This preserves
    // every directed path while reducing the size of the flow network.
    int words = (C + 63) / 64;
    std::vector<std::uint64_t> reach(static_cast<std::size_t>(C) * words, 0);
    std::vector<std::pair<int, int>> arcs;
    arcs.reserve(m);
    for (int u = C - 1; u >= 0; --u) {
        auto& adj = dag[u];
        std::sort(adj.begin(), adj.end());
        auto* row = reach.data() + static_cast<std::size_t>(u) * words;
        for (int v : adj) {
            std::uint64_t mask = 1ULL << (v % 64);
            if (row[v / 64] & mask) continue;
            arcs.emplace_back(u, v);
            row[v / 64] |= mask;
            const auto* other = reach.data() + static_cast<std::size_t>(v) * words;
            for (int k = 0; k < words; ++k) row[k] |= other[k];
        }
    }

    // Compress levels to those that actually appear (at most ten).
    std::vector<int> levels = d;
    std::sort(levels.begin(), levels.end());
    levels.erase(std::unique(levels.begin(), levels.end()), levels.end());
    int K = static_cast<int>(levels.size());
    auto id = [K](int c, int k) { return c * K + k; };

    // Tasks with the same SCC and level force each other, so aggregate weights.
    std::vector<int> weight(C * K, 0);
    std::vector<unsigned int> origins(C, 0);
    for (int u = 0; u < n; ++u) {
        int k = static_cast<int>(std::lower_bound(levels.begin(), levels.end(), d[u]) - levels.begin());
        weight[id(comp[u], k)] += static_cast<int>(w[u]);
        origins[comp[u]] |= 1U << k;
    }
    int positive = 0;
    for (int x : weight) if (x > 0) positive += x;
    if (positive == 0) {
        std::cout << 0 << '\n';
        return 0;
    }
    // Two bitmasks per component:
    //   incoming: levels that could propagate here from an ancestor task;
    //   targets: levels of tasks reachable from this component.
    // Arc order is reverse topological by source, so both passes are linear.
    std::vector<unsigned int> incoming = origins, targets = origins;
    for (const auto& [a, b] : arcs) targets[a] |= targets[b];
    for (auto it = arcs.rbegin(); it != arcs.rend(); ++it)
        incoming[it->second] |= incoming[it->first];

    // An activation threshold k only matters at the greatest reachable level
    // not exceeding k. Thresholds with no reachable tasks are unnecessary.
    // This coalesces equivalent layers and avoids building all ten copies of
    // every arc, especially for bipartite and sparse-level graphs.
    std::vector<int> canonical(C * K, -1);
    std::vector<unsigned int> effective(C, 0);
    for (int c = 0; c < C; ++c) {
        int last = -1;
        for (int k = 0; k < K; ++k) {
            if (targets[c] & (1U << k)) last = k;
            canonical[id(c, k)] = last;
            if (last >= 0 && (incoming[c] & (1U << k)))
                effective[c] |= 1U << last;
        }
    }

    // Total positive weight is at most 5000*100000, so int capacities are safe.
    // An infinite dependency arc costs more than any finite cut.
    const int INF = positive + 1;
    int S = C * K, T = S + 1;
    std::size_t arcCount = static_cast<std::size_t>(C) * (2 * K - 1);
    for (const auto& [a, b] : arcs)
        for (int k = 0; k < K; ++k)
            if ((effective[a] & (1U << k)) && canonical[id(b, k)] >= 0)
                ++arcCount;
    MaxFlow flow(T + 1, arcCount);

    for (int c = 0; c < C; ++c) {
        int prev = -1;
        for (int k = 0; k < K; ++k) {
            if (!(effective[c] & (1U << k))) continue;
            int u = id(c, k);
            if (weight[u] > 0) flow.addEdge(S, u, weight[u]);
            if (weight[u] < 0) flow.addEdge(u, T, -weight[u]);
            // Selecting a higher threshold forces the lower thresholds.
            if (prev >= 0) flow.addEdge(u, id(c, prev), INF);
            prev = k;
        }
    }
    // Across an arc, retain the threshold, canonicalized for the destination.
    for (const auto& [a, b] : arcs) {
        for (int k = 0; k < K; ++k) {
            if (!(effective[a] & (1U << k))) continue;
            int v = canonical[id(b, k)];
            if (v >= 0) flow.addEdge(id(a, k), id(b, v), INF);
        }
    }

    // Source-side nodes of any finite minimum cut are closed under dependency
    // arcs. Maximum profit = total positive weight minus minimum cut.
    std::cout << positive - flow.maxFlow(S, T, positive) << '\n';
}
