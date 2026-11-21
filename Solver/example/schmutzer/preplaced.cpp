#include "nqueens.h"
#include <vector>
#include <utility>

// Pre-placed: sebagian ratu sudah dikunci. Kolom dan diagonal ratu itu ditandai
// dulu, lalu baris lain diisi dengan backtracking bitmask.
// Diagonal diberi indeks tetap: d1 = r + c, d2 = r - c + n - 1 (bukan digeser),
// supaya ratu yang dikunci di baris mana pun bisa ditandai langsung.
namespace {
struct Ctx {
  int n;
  unsigned full;
  std::vector<int> fixedCol;                  // fixedCol[r] = kolom ratu terkunci, -1 jika bebas
  std::vector<int> cols;
  std::vector<std::vector<int>>* out;
};

void place(Ctx& x, int r, unsigned colM, unsigned d1, unsigned d2) {
  while (r < x.n && x.fixedCol[r] >= 0) ++r;  // lewati baris yang sudah terisi
  if (r == x.n) { x.out->push_back(x.cols); return; }
  unsigned avail = ~colM & x.full;
  while (avail) {
    unsigned bit = avail & -avail;
    avail ^= bit;
    int c = __builtin_ctz(bit);
    unsigned a = 1u << (r + c), b = 1u << (r - c + x.n - 1);
    if ((d1 & a) || (d2 & b)) continue;
    x.cols[r] = c;
    place(x, r + 1, colM | bit, d1 | a, d2 | b);
  }
}
}  // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> found;
  Ctx x{n, (1u << n) - 1, std::vector<int>(n, -1), std::vector<int>(n, -1), &found};
  unsigned colM = 0, d1 = 0, d2 = 0;
  for (const auto& p : preplaced) {
    int r = p.first, c = p.second;
    unsigned bit = 1u << c, a = 1u << (r + c), b = 1u << (r - c + n - 1);
    // dua ratu terkunci saling menyerang -> tidak ada solusi
    if (x.fixedCol[r] >= 0 || (colM & bit) || (d1 & a) || (d2 & b)) return found;
    x.fixedCol[r] = c;
    x.cols[r] = c;
    colM |= bit; d1 |= a; d2 |= b;
  }
  place(x, 0, colM, d1, d2);
  return found;
}