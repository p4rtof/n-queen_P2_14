#include "nqueens.h"
#include <vector>
#include <utility>
#include <cstdlib>

// PRE-PLACED - backtracking bitmask, baris terkunci dilewati.
//  * Waktu : serangan ratu terkunci dihitung SEKALI per baris (blocked[r]) di
//            awal, jadi tiap node pencarian tetap O(1) dan hanya baris bebas
//            yang dicabangkan. Baris bebas terakhir tidak direkursi.
//  * Memori: pencarian memakai array di stack (O(N)); heap hanya untuk hasil,
//            tiap solusi tepat N int. Sengaja satu pass saja: pass hitung
//            tambahan menggandakan waktu tapi hanya menghemat beberapa persen.
namespace {
struct Ctx {
  int n;
  unsigned full;
  int fixedCol[16];
  unsigned blocked[16];
  int cols[16];
  int lastFree;
  std::vector<std::vector<int>>* out;
};

void place(Ctx& x, int r, unsigned cm, unsigned d1, unsigned d2) {
  while (r < x.n && x.fixedCol[r] >= 0) {   // lewati baris terkunci, diagonal tetap bergeser
    ++r;
    d1 = (d1 << 1) & x.full;
    d2 >>= 1;
  }
  if (r == x.n) { x.out->emplace_back(x.cols, x.cols + x.n); return; }
  unsigned avail = ~(cm | d1 | d2 | x.blocked[r]) & x.full;
  if (r == x.lastFree) {                    // baris bebas terakhir: tiap bit = 1 solusi
    while (avail) {
      unsigned bit = avail & -avail;
      avail ^= bit;
      x.cols[r] = __builtin_ctz(bit);
      x.out->emplace_back(x.cols, x.cols + x.n);
    }
    return;
  }
  while (avail) {
    unsigned bit = avail & -avail;
    avail ^= bit;
    x.cols[r] = __builtin_ctz(bit);
    place(x, r + 1, cm | bit, ((d1 | bit) << 1) & x.full, (d2 | bit) >> 1);
  }
}
}  // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> found;
  Ctx x{};
  x.n = n;
  x.full = (1u << n) - 1;
  x.out = &found;
  for (int r = 0; r < n; ++r) { x.fixedCol[r] = -1; x.cols[r] = -1; }

  // validasi: ratu terkunci tidak boleh saling menyerang
  unsigned cm0 = 0;
  for (size_t i = 0; i < preplaced.size(); ++i) {
    int r = preplaced[i].first, c = preplaced[i].second;
    if (x.fixedCol[r] >= 0 || (cm0 >> c & 1)) return found;
    for (size_t j = 0; j < i; ++j)
      if (std::abs(preplaced[j].first - r) == std::abs(preplaced[j].second - c)) return found;
    x.fixedCol[r] = c;
    x.cols[r] = c;
    cm0 |= 1u << c;
  }
  // blocked[r]: kolom di baris r yang diserang diagonal ratu terkunci
  for (const auto& p : preplaced)
    for (int r = 0; r < n; ++r) {
      int d = std::abs(r - p.first);
      if (d == 0) continue;
      if (p.second - d >= 0) x.blocked[r] |= 1u << (p.second - d);
      if (p.second + d < n) x.blocked[r] |= 1u << (p.second + d);
    }
  x.lastFree = -1;
  for (int r = 0; r < n; ++r) if (x.fixedCol[r] < 0) x.lastFree = r;

  place(x, 0, cm0, 0, 0);
  return found;
}