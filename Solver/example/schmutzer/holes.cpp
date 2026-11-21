#include "nqueens.h"
#include <vector>
#include <string>

// HOLES - backtracking bitmask; lubang hanya melarang ratu di selnya.
//  * Waktu : serangan tetap melewati lubang, jadi kolom/diagonal sama seperti
//            Normal. Kandidat tiap baris = ~(kolom|diag1|diag2) & freeMask[r],
//            semua O(1). Baris terakhir tidak direkursi. Baris yang seluruhnya
//            lubang langsung berarti tidak ada solusi.
//  * Memori: pencarian memakai array di stack (O(N)); heap hanya untuk hasil,
//            tiap solusi tepat N int. Satu pass saja (pass hitung tambahan
//            menggandakan waktu tapi hanya menghemat beberapa persen memori).
namespace {
struct Ctx {
  int n;
  unsigned full;
  unsigned freeM[16];
  int cols[16];
  std::vector<std::vector<int>>* out;
};

void place(Ctx& x, int r, unsigned cm, unsigned d1, unsigned d2) {
  unsigned avail = ~(cm | d1 | d2) & x.freeM[r];
  if (r == x.n - 1) {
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

std::vector<std::vector<int>> solveHoles(int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<int>> found;
  Ctx x{};
  x.n = n;
  x.full = (1u << n) - 1;
  x.out = &found;
  for (int r = 0; r < n; ++r) {
    for (int c = 0; c < n; ++c)
      if (grid[r][c] != 'H') x.freeM[r] |= 1u << c;
    if (!x.freeM[r]) return found;          // baris penuh lubang
  }
  place(x, 0, 0, 0, 0);
  return found;
}