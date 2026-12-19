// Douae Salhi - 202338060032
// Problem A: Digit Sum Computation
// Time O(max(|x|,|y|)), extra space O(1) beyond the input strings.
#include <iostream>
#include <string>

int main() {
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::string x, y;
    if (!(std::cin >> x >> y)) return 0;

    // Simulate decimal addition from least to most significant digit.
    // The numbers can contain 201 digits, so ordinary integers cannot hold them.
    int i = static_cast<int>(x.size()) - 1;
    int j = static_cast<int>(y.size()) - 1;
    int carry = 0, digitSum = 0;
    while (i >= 0 || j >= 0 || carry != 0) {
        int s = carry;
        if (i >= 0) s += x[i--] - '0';
        if (j >= 0) s += y[j--] - '0';
        digitSum += s % 10;
        carry = s / 10;
    }
    std::cout << digitSum << '\n';
}
