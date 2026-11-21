#include "nqueens.h"
#include <vector>
#include <string>

// Holes: lubang hanya melarang ratu di sel itu. Serangan tetap lewat lubang,
// jadi aturan kolom/diagonal sama persis dengan Normal. Bedanya, kandidat kolom
// di tiap baris dibatasi oleh free[r] (bit 1 = sel bukan lubang).
namespace {
void place(int n, unsigned full, int r, unsigned colM, unsigned d1, unsigned d2,
           const std::vector<unsigned>& freeM, std::vector<int>& cols,
           std::vector<std::vector<int>>& out) {
  if (r == n) { out.push_back(cols); return; }
  unsigned avail = ~(colM | d1 | d2) & freeM[r];
  while (avail) {
    unsigned bit = avail & -avail;
    avail ^= bit;
    cols[r] = __builtin_ctz(bit);
    place(n, full, r + 1, colM | bit, ((d1 | bit) << 1) & full, (d2 | bit) >> 1, freeM, cols, out);
  }
}
}  // namespace

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<int>> found;
  unsigned full = (1u << n) - 1;
  std::vector<unsigned> freeM(n, 0);
  for (int r = 0; r < n; ++r)
    for (int c = 0; c < n; ++c)
      if (grid[r][c] != 'H') freeM[r] |= 1u << c;
  std::vector<int> cols(n);
  place(n, full, 0, 0, 0, 0, freeM, cols, found);
  return found;
}