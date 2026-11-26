#include <cstddef>
#include <cstdint>
#include <vector>

#include "nqueens.h"

namespace {

struct NormalNQueensSolver {
    int n;
    int last_row;
    uint32_t all_mask;
    int board[32];
    std::vector<std::vector<int>>& solutions;

    NormalNQueensSolver(int board_size, std::vector<std::vector<int>>& out)
        : n(board_size),
          last_row(board_size - 1),
          all_mask((1u << board_size) - 1u),
          solutions(out) {}

    // Pass 1: Hitung total solusi murni di register (0 byte alokasi heap)
    std::size_t countDfs(int r, uint32_t cols, uint32_t d1, uint32_t d2) const {
        uint32_t avail = all_mask & ~(cols | d1 | d2);

        // Lookahead baris kedua terakhir untuk memangkas panggilan rekursi di level daun
        if (r == last_row - 1) {
            std::size_t cnt = 0;
            while (avail) {
                uint32_t bit = avail & (~avail + 1u);
                avail ^= bit;
                uint32_t last_avail =
                    all_mask & ~((cols | bit) | ((d1 | bit) << 1) | ((d2 | bit) >> 1));
                cnt += (last_avail != 0u);
            }
            return cnt;
        }

        std::size_t cnt = 0;
        while (avail) {
            uint32_t bit = avail & (~avail + 1u);
            avail ^= bit;
            cnt += countDfs(r + 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
        return cnt;
    }

    std::size_t countTotalSolutions() const {
        int half = n >> 1;
        std::size_t half_count = 0;

        for (int c = 0; c < half; ++c) {
            uint32_t bit = 1u << c;
            half_count += countDfs(1, bit, bit << 1, bit >> 1);
        }

        if (n & 1) {
            uint32_t bit0 = 1u << half;
            uint32_t d1_r1 = bit0 << 1;
            uint32_t d2_r1 = bit0 >> 1;

            for (int c1 = 0; c1 < half - 1; ++c1) {
                uint32_t bit1 = 1u << c1;
                half_count += countDfs(2, bit0 | bit1, (d1_r1 | bit1) << 1, (d2_r1 | bit1) >> 1);
            }
        }

        return half_count << 1;
    }

    // Simpan solusi asli + cerminan horizontal langsung dari stack buffer
    inline void recordWithMirror() {
        solutions.emplace_back(board, board + n);
        int mirror[32];
        for (int i = 0; i < n; ++i) {
            mirror[i] = last_row - board[i];
        }
        solutions.emplace_back(mirror, mirror + n);
    }

    // Pass 2: Isi solusi ke vector yang sudah di-reserve tepat sebesar jumlah akhir
    void fillDfs(int r, uint32_t cols, uint32_t d1, uint32_t d2) {
        uint32_t avail = all_mask & ~(cols | d1 | d2);

        if (r == last_row - 1) {
            while (avail) {
                uint32_t bit = avail & (~avail + 1u);
                avail ^= bit;

                uint32_t last_avail =
                    all_mask & ~((cols | bit) | ((d1 | bit) << 1) | ((d2 | bit) >> 1));
                if (last_avail) {
                    board[r] = __builtin_ctz(bit);
                    board[last_row] = __builtin_ctz(last_avail);
                    recordWithMirror();
                }
            }
            return;
        }

        while (avail) {
            uint32_t bit = avail & (~avail + 1u);
            avail ^= bit;
            board[r] = __builtin_ctz(bit);
            fillDfs(r + 1, cols | bit, (d1 | bit) << 1, (d2 | bit) >> 1);
        }
    }

    void solve() {
        std::size_t total = countTotalSolutions();
        if (total == 0) return;

        // Alokasi presisi agar std::vector tidak pernah realokasi / memboroskan heap
        solutions.reserve(total);

        int half = n >> 1;

        // Kasus 1: Ratu baris 0 di separuh kiri papan (0 .. n/2 - 1)
        for (int c = 0; c < half; ++c) {
            uint32_t bit = 1u << c;
            board[0] = c;
            fillDfs(1, bit, bit << 1, bit >> 1);
        }

        // Kasus 2: Jika n ganjil, ratu baris 0 di tengah, baris 1 di sisi kiri (0 .. half - 2)
        if (n & 1) {
            uint32_t bit0 = 1u << half;
            board[0] = half;
            uint32_t d1_r1 = bit0 << 1;
            uint32_t d2_r1 = bit0 >> 1;

            for (int c1 = 0; c1 < half - 1; ++c1) {
                uint32_t bit1 = 1u << c1;
                board[1] = c1;
                fillDfs(2, bit0 | bit1, (d1_r1 | bit1) << 1, (d2_r1 | bit1) >> 1);
            }
        }
    }
};

}  // namespace

std::vector<std::vector<int>> solveNQueens(int n) {
    std::vector<std::vector<int>> solutions;
    if (n == 1) {
        solutions.push_back({0});
    } else if (n >= 4) {
        NormalNQueensSolver solver(n, solutions);
        solver.solve();
    }
    return solutions;
}