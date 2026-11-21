#include "nqueens.h"
#include <vector>

// Backtracking dengan bitmask: kolom dan dua diagonal disimpan sebagai bit.
static void place(int n, int r, unsigned colM, unsigned d1, unsigned d2,
                  std::vector<int>& cols, std::vector<std::vector<int>>& out) {
  if (r == n) { out.push_back(cols); return; }
  unsigned avail = ~(colM | d1 | d2) & ((1u << n) - 1);
  while (avail) {
    unsigned bit = avail & -avail;   // ambil bit paling kanan
    avail ^= bit;
    cols[r] = __builtin_ctz(bit);    // indeks bit = nomor kolom
    place(n, r + 1, colM | bit, (d1 | bit) << 1, (d2 | bit) >> 1, cols, out);
  }
}

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> found;
  std::vector<int> cols(n);
  place(n, 0, 0, 0, 0, cols, found);
  return found;
}