#include <cstddef>
#include <cstdint>
#include <vector>

#include "nqueens.h"

namespace {

constexpr uint32_t kDeBruijn = 0x077CB531u;
constexpr int kCtz[32] = {
     0,  1, 28,  2, 29, 14, 24,  3,
    30, 22, 20, 15, 25, 17,  4,  8,
    31, 27, 13, 23, 21, 19, 16,  7,
    26, 12, 18,  6, 11,  5, 10,  9
};

inline int bitIndex(uint32_t b) {
    return kCtz[(b * kDeBruijn) >> 27];
}

struct MemorySolver {
    int n;
    int last_row;
    uint32_t all_mask;
    int board[32];
    std::vector<std::vector<int>>& solutions;

    MemorySolver(int sz, std::vector<std::vector<int>>& out)
        : n(sz), last_row(sz - 1), all_mask((1u << sz) - 1u), solutions(out) {}

    std::size_t countHalf(int startRow, uint32_t cols0, uint32_t d1_0, uint32_t d2_0) const {
        uint32_t cols_st[32];
        uint32_t d1_st[32];
        uint32_t d2_st[32];
        uint32_t avail_st[32];

        int r = startRow;
        uint32_t cols_v = cols0;
        uint32_t d1_v = d1_0;
        uint32_t d2_v = d2_0;
        uint32_t avail = all_mask & ~(cols_v | d1_v | d2_v);
        if (!avail) return 0;

        const int leaf_row = last_row - 2;
        std::size_t cnt = 0;

        for (;;) {
            if (r == leaf_row) {
                uint32_t rem3 = all_mask & ~cols_v;
                while (avail) {
                    uint32_t b0 = avail & (~avail + 1u);
                    avail ^= b0;

                    uint32_t c1 = cols_v | b0;
                    uint32_t d1_1 = ((d1_v | b0) << 1) & all_mask;
                    uint32_t d2_1 = (d2_v | b0) >> 1;
                    uint32_t avail1 = all_mask & ~(c1 | d1_1 | d2_1);
                    if (!avail1) continue;

                    uint32_t rem2 = rem3 ^ b0;
                    while (avail1) {
                        uint32_t b1 = avail1 & (~avail1 + 1u);
                        avail1 ^= b1;

                        uint32_t last_bit = rem2 ^ b1;
                        uint32_t d1_2 = (d1_1 | b1) << 1;
                        uint32_t d2_2 = (d2_1 | b1) >> 1;
                        cnt += !(last_bit & (d1_2 | d2_2));
                    }
                }
                if (r == startRow) return cnt;
                --r;
                avail = avail_st[r];
                cols_v = cols_st[r];
                d1_v = d1_st[r];
                d2_v = d2_st[r];
                continue;
            }

            while (avail) {
                uint32_t bit = avail & (~avail + 1u);
                avail ^= bit;

                uint32_t nc = cols_v | bit;
                uint32_t nd1 = ((d1_v | bit) << 1) & all_mask;
                uint32_t nd2 = (d2_v | bit) >> 1;
                uint32_t next_avail = all_mask & ~(nc | nd1 | nd2);

                if (next_avail) {
                    cols_st[r] = cols_v;
                    d1_st[r] = d1_v;
                    d2_st[r] = d2_v;
                    avail_st[r] = avail;

                    cols_v = nc;
                    d1_v = nd1;
                    d2_v = nd2;
                    avail = next_avail;
                    ++r;
                    goto next_row;
                }
            }

            if (r == startRow) return cnt;
            --r;
            avail = avail_st[r];
            cols_v = cols_st[r];
            d1_v = d1_st[r];
            d2_v = d2_st[r];
            continue;

            next_row:;
        }
    }

    std::size_t countTotalSolutions() const {
        int half = n >> 1;
        std::size_t half_count = 0;

        for (int c = 0; c < half; ++c) {
            uint32_t bit = 1u << c;
            half_count += countHalf(1, bit, (bit << 1) & all_mask, bit >> 1);
        }

        if (n & 1) {
            uint32_t bit0 = 1u << half;
            uint32_t d1_r1 = (bit0 << 1) & all_mask;
            uint32_t d2_r1 = bit0 >> 1;

            for (int c1 = 0; c1 < half - 1; ++c1) {
                uint32_t bit1 = 1u << c1;
                half_count += countHalf(2, bit0 | bit1,
                                        ((d1_r1 | bit1) << 1) & all_mask,
                                        (d2_r1 | bit1) >> 1);
            }
        }

        return half_count << 1;
    }

    inline void recordWithMirror() {
        solutions.emplace_back(board, board + n);
        int mirror[32];
        for (int i = 0; i < n; ++i)
            mirror[i] = last_row - board[i];
        solutions.emplace_back(mirror, mirror + n);
    }

    void fillHalf(int startRow, uint32_t cols0, uint32_t d1_0, uint32_t d2_0) {
        uint32_t cols_st[32];
        uint32_t d1_st[32];
        uint32_t d2_st[32];
        uint32_t avail_st[32];

        int r = startRow;
        uint32_t cols_v = cols0;
        uint32_t d1_v = d1_0;
        uint32_t d2_v = d2_0;
        uint32_t avail = all_mask & ~(cols_v | d1_v | d2_v);
        if (!avail) return;

        const int leaf_row = last_row - 2;

        for (;;) {
            if (r == leaf_row) {
                uint32_t rem3 = all_mask & ~cols_v;
                while (avail) {
                    uint32_t b0 = avail & (~avail + 1u);
                    avail ^= b0;

                    uint32_t c1 = cols_v | b0;
                    uint32_t d1_1 = ((d1_v | b0) << 1) & all_mask;
                    uint32_t d2_1 = (d2_v | b0) >> 1;
                    uint32_t avail1 = all_mask & ~(c1 | d1_1 | d2_1);
                    if (!avail1) continue;

                    uint32_t rem2 = rem3 ^ b0;
                    bool b0_set = false;

                    while (avail1) {
                        uint32_t b1 = avail1 & (~avail1 + 1u);
                        avail1 ^= b1;

                        uint32_t last_bit = rem2 ^ b1;
                        uint32_t d1_2 = (d1_1 | b1) << 1;
                        uint32_t d2_2 = (d2_1 | b1) >> 1;
                        if (!(last_bit & (d1_2 | d2_2))) {
                            if (!b0_set) {
                                board[r] = bitIndex(b0);
                                b0_set = true;
                            }
                            board[r + 1] = bitIndex(b1);
                            board[last_row] = bitIndex(last_bit);
                            recordWithMirror();
                        }
                    }
                }
                if (r == startRow) return;
                --r;
                avail = avail_st[r];
                cols_v = cols_st[r];
                d1_v = d1_st[r];
                d2_v = d2_st[r];
                continue;
            }

            while (avail) {
                uint32_t bit = avail & (~avail + 1u);
                avail ^= bit;

                uint32_t nc = cols_v | bit;
                uint32_t nd1 = ((d1_v | bit) << 1) & all_mask;
                uint32_t nd2 = (d2_v | bit) >> 1;
                uint32_t next_avail = all_mask & ~(nc | nd1 | nd2);

                if (next_avail) {
                    board[r] = bitIndex(bit);
                    cols_st[r] = cols_v;
                    d1_st[r] = d1_v;
                    d2_st[r] = d2_v;
                    avail_st[r] = avail;

                    cols_v = nc;
                    d1_v = nd1;
                    d2_v = nd2;
                    avail = next_avail;
                    ++r;
                    goto next_row;
                }
            }

            if (r == startRow) return;
            --r;
            avail = avail_st[r];
            cols_v = cols_st[r];
            d1_v = d1_st[r];
            d2_v = d2_st[r];
            continue;

            next_row:;
        }
    }

    void solve() {
        std::size_t total = countTotalSolutions();
        if (total == 0) return;

        solutions.reserve(total);

        int half = n >> 1;

        for (int c = 0; c < half; ++c) {
            uint32_t bit = 1u << c;
            board[0] = c;
            fillHalf(1, bit, (bit << 1) & all_mask, bit >> 1);
        }

        if (n & 1) {
            uint32_t bit0 = 1u << half;
            board[0] = half;
            uint32_t d1_r1 = (bit0 << 1) & all_mask;
            uint32_t d2_r1 = bit0 >> 1;

            for (int c1 = 0; c1 < half - 1; ++c1) {
                uint32_t bit1 = 1u << c1;
                board[1] = c1;
                fillHalf(2, bit0 | bit1,
                         ((d1_r1 | bit1) << 1) & all_mask,
                         (d2_r1 | bit1) >> 1);
            }
        }
    }
};

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> solutions;
    if (n == 1) {
        solutions.push_back({0});
    } else if (n >= 4 && n <= 31) {
        MemorySolver solver(n, solutions);
        solver.solve();
    }
    return solutions;
}
