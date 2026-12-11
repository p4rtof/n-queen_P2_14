#include "nqueens.h"
#include <vector>
#include <utility>
#include <cstdlib>

// PRE-PLACED - backtracking bitmask dengan Static MRV pada baris bebas.
//  * Serangan ratu terkunci dihitung sekali ke cm0, d1_0, d2_0.
//  * Baris bebas diurutkan berdasarkan jumlah kandidat awal paling sedikit
//    (fail-fast) menggunakan bitmask diagonal 32-bit.
namespace {
struct Ctx {
  int n;
  int freeCount;
  int freeRows[16];
  unsigned avail0[16];
  int cols[16];
  std::vector<std::vector<int>>* out;
};

void place(Ctx& x, int idx, unsigned cm, unsigned d1, unsigned d2) {
  int r = x.freeRows[idx];
  unsigned avail = x.avail0[r] & ~cm & ~(d1 >> r) & ~(d2 >> (x.n - 1 - r));
  if (idx == x.freeCount - 1) {
    while (avail) {
      unsigned bit = avail & -avail;
      avail ^= bit;
      x.cols[r] = __builtin_ctz(bit);
      x.out->emplace_back(x.cols, x.cols + x.n);
    }
    return;
  }
  int s2 = x.n - 1 - r;
  while (avail) {
    unsigned bit = avail & -avail;
    avail ^= bit;
    x.cols[r] = __builtin_ctz(bit);
    place(x, idx + 1, cm | bit, d1 | (bit << r), d2 | (bit << s2));
  }
}
}  // namespace

std::vector<std::vector<int>> solvePreplaced(int n, const std::vector<std::pair<int, int>>& preplaced) {
  std::vector<std::vector<int>> found;
  Ctx x{};
  x.n = n;
  x.out = &found;
  bool isFixed[16] = {};

  unsigned cm0 = 0, d1_0 = 0, d2_0 = 0;
  for (const auto& p : preplaced) {
    int r = p.first, c = p.second;
    unsigned bit = 1u << c;
    unsigned b1 = bit << r;
    unsigned b2 = bit << (n - 1 - r);
    if (isFixed[r] || (cm0 & bit) || (d1_0 & b1) || (d2_0 & b2)) return found;
    isFixed[r] = true;
    x.cols[r] = c;
    cm0 |= bit;
    d1_0 |= b1;
    d2_0 |= b2;
  }

  unsigned full = (1u << n) - 1;
  int cnt[16];
  x.freeCount = 0;
  for (int r = 0; r < n; ++r) {
    if (isFixed[r]) continue;
    unsigned a = full & ~cm0 & ~(d1_0 >> r) & ~(d2_0 >> (n - 1 - r));
    if (!a) return found;
    x.avail0[r] = a;
    cnt[r] = __builtin_popcount(a);
    x.freeRows[x.freeCount++] = r;
  }

  if (x.freeCount == 0) {
    found.emplace_back(x.cols, x.cols + n);
    return found;
  }

  for (int i = 1; i < x.freeCount; ++i) {
    int key = x.freeRows[i];
    int kcnt = cnt[key];
    int j = i - 1;
    while (j >= 0 && cnt[x.freeRows[j]] > kcnt) {
      x.freeRows[j + 1] = x.freeRows[j];
      --j;
    }
    x.freeRows[j + 1] = key;
  }

  place(x, 0, cm0, d1_0, d2_0);
  return found;
}