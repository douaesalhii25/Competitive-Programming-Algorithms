// Douae Salhi - 202338060032
// Problem B: Magic Forest
// Time O(n*m), memory O(m). All energies and path sums use 64 bits.
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <vector>

class RNG {
    std::uint64_t seed;
public:
    explicit RNG(std::uint64_t s) : seed(s) {}
    std::uint64_t next_INT() {
        // Exactly the generator and constants specified by the problem.
        seed = (1664525ULL * seed + 1013904223ULL) % (1ULL << 32);
        return seed % 1000000000ULL;
    }
};

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    int n, m;
    std::uint64_t seed;
    if (!(std::cin >> n >> m >> seed)) return 0;
    RNG rng(seed);

    std::vector<long long> dp(m, 0), row(m);
    // Reverse the path: from top-right to bottom-left, move down or left.
    // Read each row left-to-right (as specified), then process right-to-left.
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < m; ++j) row[j] = rng.next_INT();
        for (int j = m - 1; j >= 0; --j) {
            if (i == 0 && j == m - 1) dp[j] = row[j];
            else if (i == 0) dp[j] = row[j] + dp[j + 1];
            else if (j == m - 1) dp[j] += row[j];
            else dp[j] = row[j] + std::max(dp[j], dp[j + 1]);
        }
    }
    std::cout << dp[0] << '\n';
}
