#include "nqueens.h"
#include <vector>
#include <utility>

// NORMAL - backtracking bitmask + simetri cermin + capacity pas.
//  * Waktu : O(jumlah node pencarian) dengan operasi bit O(1) per node.
//            Simetri cermin: hanya setengah papan yang ditelusuri, setengahnya
//            lagi didapat dengan mencerminkan (waktu ~ 1/2).
//            Baris terakhir tidak direkursi, langsung diubah jadi solusi.
//  * Memori: pencarian hanya memakai array di stack, O(N). Heap hanya dipakai
//            untuk hasil; vector luar di-reserve pas, tiap solusi tepat N int.
namespace {
// Jumlah solusi N-Queens (OEIS A000170), hanya dipakai sebagai petunjuk capacity.
const int kCount[] = {1, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};

struct Ctx {
  int n;
  unsigned full;
  int cols[16];
  std::vector<std::vector<int>>* out;
};

// simpan solusi dan cerminannya
inline void emit(Ctx& x) {
  x.out->emplace_back(x.cols, x.cols + x.n);
  std::vector<int> m(x.n);
  for (int i = 0; i < x.n; ++i) m[i] = x.n - 1 - x.cols[i];
  x.out->push_back(std::move(m));
}

void place(Ctx& x, int r, unsigned cm, unsigned d1, unsigned d2) {
  unsigned avail = ~(cm | d1 | d2) & x.full;
  if (r == x.n - 1) {                       // baris terakhir: tiap bit = 1 solusi
    while (avail) {
      unsigned bit = avail & -avail;
      avail ^= bit;
      x.cols[r] = __builtin_ctz(bit);
      emit(x);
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

std::vector<std::vector<int>> solveNQueens(int n) {
  std::vector<std::vector<int>> found;
  if (n == 1) { found.push_back({0}); return found; }
  if (n < 4) return found;
  if (n <= 12) found.reserve(kCount[n]);
  Ctx x{n, (1u << n) - 1, {}, &found};
  int half = n / 2;
  for (int c = 0; c < half; ++c) {          // baris 0 di separuh kiri
    unsigned bit = 1u << c;
    x.cols[0] = c;
    place(x, 1, bit, (bit << 1) & x.full, bit >> 1);
  }
  if (n & 1) {                              // kolom tengah: batasi baris 1 ke kiri
    unsigned bit = 1u << half;
    unsigned cm = bit, d1 = (bit << 1) & x.full, d2 = bit >> 1;
    x.cols[0] = half;
    unsigned avail = ~(cm | d1 | d2) & x.full & ((1u << half) - 1);
    while (avail) {
      unsigned b = avail & -avail;
      avail ^= b;
      x.cols[1] = __builtin_ctz(b);
      place(x, 2, cm | b, ((d1 | b) << 1) & x.full, (d2 | b) >> 1);
    }
  }
  return found;
}