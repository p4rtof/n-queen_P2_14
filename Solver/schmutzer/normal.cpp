#include <cstddef>
#include <cstdint>
#include <vector>

#include "nqueens.h"

namespace {

struct SpeedSolver {
    int n;
    int last_row;
    uint32_t all_mask;
    uint32_t row_allow[32];
    int board[32];
    std::vector<std::vector<int>>& solutions;

    SpeedSolver(int sz, std::vector<std::vector<int>>& out)
        : n(sz), last_row(sz - 1), all_mask((1u << sz) - 1u), solutions(out) {}

    inline void emitAll8(const int* inv) {
        int s[8][32];
        const int L = last_row;
        for (int i = 0; i < n; ++i) {
            int bi = board[i];
            int bl = board[L - i];
            int ii = inv[i];
            int il = inv[L - i];
            s[0][i] = bi;
            s[1][i] = L - bi;
            s[2][i] = bl;
            s[3][i] = L - bl;
            s[4][i] = ii;
            s[5][i] = L - ii;
            s[6][i] = il;
            s[7][i] = L - il;
        }
        std::vector<std::vector<int>>& out = solutions;
        for (int k = 0; k < 8; ++k) {
            out.emplace_back(s[k], s[k] + n);
        }
    }

    inline void recordCorner() {
        int inv[32];
        for (int i = 0; i < n; ++i) inv[board[i]] = i;

        int cmp = 0;
        for (int i = 1; i < n; ++i) {
            if (board[i] != inv[i]) {
                cmp = (board[i] < inv[i]) ? -1 : 1;
                break;
            }
        }
        if (cmp > 0) return;

        if (cmp < 0) {
            emitAll8(inv);
            return;
        }

        int s1[32], s2[32], s3[32];
        const int L = last_row;
        for (int i = 0; i < n; ++i) {
            int bi = board[i];
            int bl = board[L - i];
            s1[i] = L - bi;
            s2[i] = bl;
            s3[i] = L - bl;
        }
        solutions.emplace_back(board, board + n);
        solutions.emplace_back(s1, s1 + n);
        solutions.emplace_back(s2, s2 + n);
        solutions.emplace_back(s3, s3 + n);
    }

    inline bool eqArr(const int* a, const int* b) const {
        for (int i = 0; i < n; ++i) {
            if (a[i] != b[i]) return false;
        }
        return true;
    }

    inline void recordInterior(int c0) {
        const int L = last_row;
        const int a = board[L];
        const int hi = L - c0;
        bool has_sym = false;

        // Quick check on board[L] before computing inv[]
        if (a == c0) {
            int cmp = 0;
            for (int i = 1; i < n; ++i) {
                int v = board[L - i];
                if (v != board[i]) { cmp = (v < board[i]) ? -1 : 1; break; }
            }
            if (cmp < 0) return;
            if (cmp == 0) has_sym = true;
        } else if (a == hi) {
            int cmp = 0;
            for (int i = 1; i < n; ++i) {
                int v = L - board[L - i];
                if (v != board[i]) { cmp = (v < board[i]) ? -1 : 1; break; }
            }
            if (cmp < 0) return;
            if (cmp == 0) has_sym = true;
        }

        // Build inv now only if needed
        int inv[32];
        for (int i = 0; i < n; ++i) inv[board[i]] = i;

        const int d = inv[0];
        const int e = inv[L];

        // Fast-path: if all sides > c0 and < hi, emit directly without more checks
        if (!has_sym && d > c0 && d < hi && e > c0 && e < hi) {
            emitAll8(inv);
            return;
        }

        // Check remaining tie conditions
        if (d == c0) {
            int cmp = 0;
            for (int i = 1; i < n; ++i) {
                int v = inv[i];
                if (v != board[i]) { cmp = (v < board[i]) ? -1 : 1; break; }
            }
            if (cmp < 0) return;
            if (cmp == 0) has_sym = true;
        }
        if (d == hi) {
            int cmp = 0;
            for (int i = 1; i < n; ++i) {
                int v = L - inv[i];
                if (v != board[i]) { cmp = (v < board[i]) ? -1 : 1; break; }
            }
            if (cmp < 0) return;
            if (cmp == 0) has_sym = true;
        }
        if (e == c0) {
            int cmp = 0;
            for (int i = 1; i < n; ++i) {
                int v = inv[L - i];
                if (v != board[i]) { cmp = (v < board[i]) ? -1 : 1; break; }
            }
            if (cmp < 0) return;
            if (cmp == 0) has_sym = true;
        }
        if (e == hi) {
            int cmp = 0;
            for (int i = 1; i < n; ++i) {
                int v = L - inv[L - i];
                if (v != board[i]) { cmp = (v < board[i]) ? -1 : 1; break; }
            }
            if (cmp < 0) return;
            if (cmp == 0) has_sym = true;
        }

        if (!has_sym) {
            emitAll8(inv);
            return;
        }

        // Build full output array only for tie cases
        int out[8][32];
        for (int i = 0; i < n; ++i) {
            int bi = board[i];
            int bl = board[L - i];
            int ii = inv[i];
            int il = inv[L - i];
            out[0][i] = bi;
            out[1][i] = L - bi;
            out[2][i] = bl;
            out[3][i] = L - bl;
            out[4][i] = ii;
            out[5][i] = L - ii;
            out[6][i] = il;
            out[7][i] = L - il;
        }

        solutions.emplace_back(out[0], out[0] + n);
        for (int k = 1; k < 8; ++k) {
            bool dup = false;
            for (int j = 0; j < k; ++j) {
                if (out[j][0] == out[k][0] && eqArr(out[j], out[k])) {
                    dup = true;
                    break;
                }
            }
            if (!dup) solutions.emplace_back(out[k], out[k] + n);
        }
    }

    void search(int startRow, uint32_t cols0, uint32_t d1_0, uint32_t d2_0, bool cornerCase, int c0) {
        uint32_t cols_st[32];
        uint32_t d1_st[32];
        uint32_t d2_st[32];
        uint32_t avail_st[32];

        int r = startRow;
        uint32_t cols_v = cols0;
        uint32_t d1_v = d1_0;
        uint32_t d2_v = d2_0;
        uint32_t avail = row_allow[r] & ~(cols_v | d1_v | d2_v);
        if (!avail) return;

        const int leaf_row = last_row - 2;
        const uint32_t allow_mid = row_allow[leaf_row + 1];
        const uint32_t ban_last = all_mask & ~row_allow[last_row];

        for (;;) {
            if (r == leaf_row) {
                uint32_t rem3 = all_mask & ~cols_v;
                while (avail) {
                    uint32_t b0 = avail & (~avail + 1u);
                    avail ^= b0;

                    uint32_t c1 = cols_v | b0;
                    uint32_t d1_1 = (d1_v | b0) << 1;
                    uint32_t d2_1 = (d2_v | b0) >> 1;
                    uint32_t avail1 = allow_mid & ~(c1 | d1_1 | d2_1);
                    if (!avail1) continue;

                    uint32_t rem2 = rem3 ^ b0;
                    bool b0_set = false;

                    while (avail1) {
                        uint32_t b1 = avail1 & (~avail1 + 1u);
                        avail1 ^= b1;

                        uint32_t last_bit = rem2 ^ b1;
                        uint32_t d1_2 = (d1_1 | b1) << 1;
                        uint32_t d2_2 = (d2_1 | b1) >> 1;
                        // Single branch: merged allow_last + diagonal check
                        if (!(last_bit & (d1_2 | d2_2 | ban_last))) {
                            if (!b0_set) {
                                board[r] = __builtin_ctz(b0);
                                b0_set = true;
                            }
                            board[r + 1] = __builtin_ctz(b1);
                            board[last_row] = __builtin_ctz(last_bit);
                            if (cornerCase) recordCorner();
                            else recordInterior(c0);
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

            uint32_t next_allow = row_allow[r + 1];
            while (avail) {
                uint32_t bit = avail & (~avail + 1u);
                avail ^= bit;

                uint32_t nc = cols_v | bit;
                uint32_t nd1 = (d1_v | bit) << 1;
                uint32_t nd2 = (d2_v | bit) >> 1;
                uint32_t next_avail = next_allow & ~(nc | nd1 | nd2);

                if (next_avail) {
                    board[r] = __builtin_ctz(bit);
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
        // Reserve based on n: 11-12 gets 16384, others get 2^n (stable, no realloc)
        int res_shift = (n >= 11 && n <= 12) ? 14 : ((n <= 14) ? n : 14);
        solutions.reserve(1u << res_shift);

        // Kasus 1: Ratu di pojok (0, 0)
        for (int r = 0; r < n; ++r) row_allow[r] = all_mask;
        board[0] = 0;
        if (n >= 5) {
            uint32_t bit0 = 1u;
            uint32_t d1_r1 = bit0 << 1;
            for (int c1 = 2; c1 < n; ++c1) {
                uint32_t bit1 = 1u << c1;
                board[1] = c1;
                for (int r = 2; r < c1; ++r) row_allow[r] &= ~2u;
                search(2, bit0 | bit1, (d1_r1 | bit1) << 1, bit1 >> 1, true, 0);
                for (int r = 2; r < c1; ++r) row_allow[r] |= 2u;
            }
        }

        // Kasus 2: Tidak ada ratu di pojok, c0 = 1 .. n/2 - 1
        int half = n >> 1;
        uint32_t edge_mask = 1u | (1u << last_row);
        for (int c0 = 1; c0 < half; ++c0) {
            for (int r = 1; r < last_row; ++r) {
                row_allow[r] = (r < c0 || r > last_row - c0) ? (all_mask & ~edge_mask) : all_mask;
            }
            uint32_t hi_mask = (1u << (last_row - c0 + 1)) - 1u;
            uint32_t lo_mask = (1u << c0) - 1u;
            row_allow[last_row] = hi_mask ^ lo_mask;

            uint32_t bit = 1u << c0;
            board[0] = c0;
            search(1, bit, bit << 1, bit >> 1, false, c0);
        }
    }
};

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> solutions;
    if (n == 1) {
        solutions.push_back({0});
    } else if (n >= 4 && n <= 31) {
        SpeedSolver solver(n, solutions);
        solver.solve();
    }
    return solutions;
}