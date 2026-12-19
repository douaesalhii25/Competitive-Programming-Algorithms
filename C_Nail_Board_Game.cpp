// Douae Salhi - 202338060032
// Problem C: Nail Board Game
// Time O(n^2 * alpha(n)), memory O(n).
#include <algorithm>
#include <iostream>
#include <limits>
#include <utility>
#include <vector>

using i64 = long long;

// A gap consists of elementary vertical intervals with no active nail strictly
// between them. When a y-coordinate ceases to be active, merge its two gaps.
class GapDSU {
    const std::vector<i64>& y;
    std::vector<int> parent, size, lo, hi;
public:
    i64 maxGap = 0;
    explicit GapDSU(const std::vector<i64>& coords)
        : y(coords), parent(coords.size() - 1), size(coords.size() - 1),
          lo(coords.size() - 1), hi(coords.size() - 1) {}

    void reset(const std::vector<int>& count) {
        const int last = static_cast<int>(y.size()) - 1;
        maxGap = 0;
        // Build all initial gaps in one scan. The two board edges are fixed.
        for (int start = 0; start < last;) {
            int end = start + 1;
            while (end < last && count[end] == 0) ++end;
            for (int k = start; k < end; ++k) parent[k] = start;
            size[start] = end - start;
            lo[start] = start;
            hi[start] = end;
            maxGap = std::max(maxGap, y[end] - y[start]);
            start = end;
        }
    }

    int find(int x) {
        while (parent[x] != x) {
            parent[x] = parent[parent[x]];
            x = parent[x];
        }
        return x;
    }

    void removeBoundary(int rank) {
        if (rank == 0 || rank + 1 == static_cast<int>(y.size())) return;
        int a = find(rank - 1), b = find(rank);
        if (a == b) return;
        if (size[a] < size[b]) std::swap(a, b);
        parent[b] = a;
        size[a] += size[b];
        lo[a] = std::min(lo[a], lo[b]);
        hi[a] = std::max(hi[a], hi[b]);
        maxGap = std::max(maxGap, y[hi[a]] - y[lo[a]]);
    }

    i64 lower(int root) const { return y[lo[root]]; }
    i64 upper(int root) const { return y[hi[root]]; }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    i64 L, R, w;
    int n;
    if (!(std::cin >> L >> R >> w >> n)) return 0;
    std::vector<std::pair<i64, i64>> nails(n);
    std::vector<i64> xs{0, L}, ys{0, R};
    for (auto& p : nails) {
        std::cin >> p.first >> p.second;
        xs.push_back(p.first);
        ys.push_back(p.second);
    }
    // The statement permits zero board dimensions, but a positive-area
    // rectangle does not exist in that case. Use zero as a degenerate fallback.
    if (L == 0 || R == 0) {
        std::cout << 0 << '\n';
        return 0;
    }

    auto uniqueSort = [](std::vector<i64>& a) {
        std::sort(a.begin(), a.end());
        a.erase(std::unique(a.begin(), a.end()), a.end());
    };
    uniqueSort(xs);
    uniqueSort(ys);
    int X = static_cast<int>(xs.size()), Y = static_cast<int>(ys.size());
    std::vector<std::vector<int>> atX(X);
    for (const auto& p : nails) {
        int x = static_cast<int>(std::lower_bound(xs.begin(), xs.end(), p.first) - xs.begin());
        int y = static_cast<int>(std::lower_bound(ys.begin(), ys.end(), p.second) - ys.begin());
        atX[x].push_back(y);
    }
    for (auto& group : atX) std::sort(group.begin(), group.end());

    // A vertical side can be moved to a board edge or a nail's x-coordinate
    // without decreasing profit if it has no existing corner nail.
    // Thus it suffices to consider pairs of these compressed x-coordinates.
    // Start with nails strictly between the first and last vertical sides.
    std::vector<int> suffix(Y, 0), count(Y, 0);
    for (int i = 1; i < X - 1; ++i)
        for (int y : atX[i]) ++suffix[y];

    GapDSU gaps(ys);
    constexpr i64 NEG = std::numeric_limits<i64>::min() / 4;
    i64 bestScore = NEG; // area + w * (number of existing corner nails)

    for (int left = 0; left < X - 1; ++left) {
        count = suffix;
        gaps.reset(count);
        // Sweep the right side backwards. Interior nails are deleted rather
        // than inserted, allowing gap queries and merges via a disjoint set.
        for (int right = X - 1; right > left; --right) {
            i64 width = xs[right] - xs[left];
            // Candidate without corner bonuses: largest empty vertical gap.
            bestScore = std::max(bestScore, width * gaps.maxGap);

            if (w > 0) {
                const auto& A = atX[left];
                const auto& B = atX[right];
                std::size_t a = 0, b = 0;
                int lastGap = -1;
                i64 bestLower = NEG;

                // In a gap, an endpoint can be moved to its extreme unless
                // it has an existing corner. Only boundary nails need scanning.
                auto process = [&](int root, i64 y, i64 bonus) {
                    if (root != lastGap) {
                        lastGap = root;
                        bestLower = NEG;
                    }
                    i64 low = gaps.lower(root), high = gaps.upper(root);
                    if (y > low)
                        bestScore = std::max(bestScore, width * (y - low) + bonus);
                    if (y < high)
                        bestScore = std::max(bestScore, width * (high - y) + bonus);

                    // Combine with the best previous (strictly lower) nail.
                    // For high y, its score is width*y + bonus + bestLower.
                    if (bestLower != NEG)
                        bestScore = std::max(bestScore, width * y + bonus + bestLower);
                    bestLower = std::max(bestLower, bonus - width * y);
                };

                // Merge sorted y-coordinates from the two vertical sides.
                while (a < A.size() || b < B.size()) {
                    int k = std::min(a < A.size() ? A[a] : Y,
                                     b < B.size() ? B[b] : Y);
                    int corners = 0;
                    if (a < A.size() && A[a] == k) { ++a; ++corners; }
                    if (b < B.size() && B[b] == k) { ++b; ++corners; }
                    i64 bonus = w * corners;

                    // A nail at an active y boundary can be an endpoint of
                    // either adjacent gap. Visit gaps in ascending y order.
                    int below = k > 0 ? gaps.find(k - 1) : -1;
                    int above = k < Y - 1 ? gaps.find(k) : -1;
                    if (below >= 0) process(below, ys[k], bonus);
                    if (above >= 0 && above != below) process(above, ys[k], bonus);
                }
            }

            // The next right side is currently inside our strip.
            if (right - 1 > left) {
                for (int y : atX[right - 1]) {
                    if (--count[y] == 0) gaps.removeBoundary(y);
                }
            }
        }
        // On the next outer iteration, the new left side is no longer interior.
        if (left + 1 < X - 1)
            for (int y : atX[left + 1]) --suffix[y];
    }

    // Four distinct corners: each absent nail costs w.
    std::cout << bestScore - 4 * w << '\n';
}
