#include "nqueens.h"
#include <vector>
#include <string>
#include <utility>

namespace {

const int kMaxN = 12;                     
const int kMaxSeg = (kMaxN + 1) / 2;     
const int kMaxQueens = kMaxN * kMaxSeg;   
struct NoWallSearch {
  int n;
  unsigned full;
  unsigned char col[kMaxN];
  std::vector<std::vector<std::pair<int, int>>>* out;

  void emit() {
    std::vector<std::pair<int, int>> a, b;
    a.reserve((size_t)n);
    b.reserve((size_t)n);
    for (int r = 0; r < n; ++r) {
      a.emplace_back(r, col[r]);
      b.emplace_back(r, n - 1 - col[r]);
    }
    out->push_back(std::move(a));
    out->push_back(std::move(b));
  }

  void place(int r, unsigned cm, unsigned d1, unsigned d2) {
    unsigned avail = ~(cm | d1 | d2) & full;
    while (avail) {
      unsigned bit = avail & (0u - avail);
      avail ^= bit;
      col[r] = (unsigned char)__builtin_ctz(bit);
      if (r == n - 1) emit();
      else place(r + 1, cm | bit, ((d1 | bit) << 1) & full, (d2 | bit) >> 1);
    }
  }

  void run() {
    int half = n / 2;
    for (int c = 0; c < half; ++c) {
      unsigned bit = 1u << c;
      col[0] = (unsigned char)c;
      place(1, bit, (bit << 1) & full, bit >> 1);
    }
    if (n & 1) {  
      unsigned bit = 1u << half, d1 = (bit << 1) & full, d2 = bit >> 1;
      col[0] = (unsigned char)half;
      unsigned avail = ~(bit | d1 | d2) & full & ((1u << half) - 1);
      while (avail) {
        unsigned b = avail & (0u - avail);
        avail ^= b;
        col[1] = (unsigned char)__builtin_ctz(b);
        place(2, bit | b, ((d1 | b) << 1) & full, (d2 | b) >> 1);
      }
    }
  }
};


struct Solver {
  const std::vector<std::string>* grid;
  std::vector<std::vector<std::pair<int, int>>>* out;
  int n;
  unsigned full;
  int orient;                          // rotasi papan yang dipakai (0..3)
  int best;                            // jumlah ratu terbanyak yang ditemukan
  int goal;                            // jumlah ratu minimal yang masih dicari
  int limit;                           // batas atas dari akar pencarian
  int depth;                           // banyak ratu pada jalur sekarang
  bool collect;                        // false = tahap 1, true = tahap 2

  unsigned short wall[kMaxN + 1];      // bit c = 1 jika sel (r, c) wall; wall[n] = 0
  unsigned short freeCell[kMaxN];      // sel bukan wall di baris r
  unsigned short seg[kMaxN][kMaxSeg];  // mask tiap segmen di baris r
  unsigned char segCount[kMaxN];       // banyak segmen di baris r
  unsigned char remSegs[kMaxN + 2];    // jumlah segmen baris dari baris r ke bawah
  unsigned char extraCol[kMaxN + 1];   // kelonggaran batas karena kolom terpotong wall
  unsigned char cur[kMaxQueens];       // ratu pada jalur sekarang (baris * 16 + kolom)

  
  void toOriginal(int r, int c, int& i, int& j) const {
    switch (orient) {
      case 0: i = r; j = c; break;
      case 1: i = n - 1 - c; j = r; break;
      case 2: i = n - 1 - r; j = n - 1 - c; break;
      default: i = c; j = n - 1 - r; break;
    }
  }

  bool isWall(int r, int c) const {
    int i, j;
    toOriginal(r, c, i, j);
    return (*grid)[i][j] == 'W';
  }

  void init() {
    full = (1u << n) - 1;
    for (int r = 0; r < n; ++r) {
      unsigned w = 0, run = 0;
      int k = 0;
      for (int c = 0; c < n; ++c) {
        if (isWall(r, c)) {
          w |= 1u << c;
          if (run) { seg[r][k++] = (unsigned short)run; run = 0; }
        } else {
          run |= 1u << c;
        }
      }
      if (run) seg[r][k++] = (unsigned short)run;
      wall[r] = (unsigned short)w;
      freeCell[r] = (unsigned short)(full & ~w);
      segCount[r] = (unsigned char)k;
    }
    wall[n] = 0;
    remSegs[n] = remSegs[n + 1] = 0;
    for (int r = n - 1; r >= 0; --r) remSegs[r] = (unsigned char)(remSegs[r + 1] + segCount[r]);
    for (int r = 0; r <= n; ++r) extraCol[r] = 0;
    int colSegs = 0;
    for (int c = 0; c < n; ++c) {
      int runs = 0;
      bool inRun = false;
      for (int r = n - 1; r >= 0; --r) {
        if (isWall(r, c)) inRun = false;
        else if (!inRun) { ++runs; inRun = true; }
        if (runs > 1) extraCol[r] = (unsigned char)(extraCol[r] + runs - 1);
      }
      colSegs += runs;
    }
    limit = remSegs[0] < colSegs ? remSegs[0] : colSegs;
    depth = 0;
  }

  
  int bound(int r, unsigned x, unsigned y, unsigned z) const {
    unsigned cols = 0;
    int rows = 0;
    for (int q = r; q < n; ++q) {
      unsigned a = freeCell[q] & ~(x | y | z);
      if (a) {
        if (segCount[q] == 1) ++rows;
        else for (int k = 0; k < segCount[q]; ++k) if (a & seg[q][k]) ++rows;
        cols |= a;
      }
      unsigned w = wall[q + 1];
      x &= ~w;
      y = ((y << 1) & full) & ~w;
      z = (z >> 1) & ~w;
    }
    int c = __builtin_popcount(cols) + extraCol[r];
    return rows < c ? rows : c;
  }

  void save() {
    out->emplace_back();
    std::vector<std::pair<int, int>>& b = out->back();
    b.reserve((size_t)depth);
    for (int k = 0; k < depth; ++k) {
      int i, j;
      toOriginal(cur[k] >> 4, cur[k] & 15, i, j);
      b.emplace_back(i, j);
    }
  }

  
  void go(int r, unsigned x, unsigned y, unsigned z, int cnt) {
    if (collect) {
      if (cnt == best) { save(); return; }       
    } else {
      if (cnt > best) { best = cnt; goal = cnt + 1; }
      if (best >= limit) return;                
    }
    if (r == n) return;
    if (cnt + remSegs[r] < goal) return;        
    if (cnt + bound(r, x, y, z) < goal) return; 
    unsigned avail = freeCell[r] & ~(x | y | z);
    unsigned w = wall[r + 1];
    if (segCount[r] == 1) {
      for (unsigned m = avail; m; m &= m - 1) {  
        unsigned b = m & (0u - m);
        cur[depth++] = (unsigned char)(r * 16 + __builtin_ctz(b));
        go(r + 1, (x | b) & ~w, (((y | b) << 1) & full) & ~w, ((z | b) >> 1) & ~w, cnt + 1);
        --depth;
      }
      go(r + 1, x & ~w, ((y << 1) & full) & ~w, (z >> 1) & ~w, cnt);  
    } else {
      pick(r, 0, avail, x, y, z, 0, cnt);
    }
  }

  
  void pick(int r, int j, unsigned avail, unsigned x, unsigned y, unsigned z, unsigned s, int cnt) {
    if (j == segCount[r]) {
      unsigned w = wall[r + 1];
      go(r + 1, (x | s) & ~w, (((y | s) << 1) & full) & ~w, ((z | s) >> 1) & ~w, cnt);
      return;
    }
    for (unsigned m = avail & seg[r][j]; m; m &= m - 1) {
      unsigned b = m & (0u - m);
      cur[depth++] = (unsigned char)(r * 16 + __builtin_ctz(b));
      pick(r, j + 1, avail, x, y, z, s | b, cnt + 1);
      --depth;
    }
    pick(r, j + 1, avail, x, y, z, s, cnt);
  }
};

}  

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<std::pair<int, int>>> out;
  if (n < 1 || n > kMaxN) return out;

  bool noWall = true;
  for (int r = 0; r < n && noWall; ++r)
    for (int c = 0; c < n; ++c)
      if (grid[r][c] == 'W') { noWall = false; break; }
  if (noWall && n >= 4) {
    NoWallSearch k;
    k.n = n;
    k.full = (1u << n) - 1;
    k.out = &out;
    k.run();
    return out;
  }

  
  long long score[4] = {0, 0, 0, 0};
  for (int r = 0; r < n; ++r) {
    int f = 0;
    for (int c = 0; c < n; ++c) if (grid[r][c] != 'W') ++f;
    score[0] += (long long)f * (n - 1 - r);
    score[2] += (long long)f * r;
  }
  for (int c = 0; c < n; ++c) {
    int f = 0;
    for (int r = 0; r < n; ++r) if (grid[r][c] != 'W') ++f;
    score[1] += (long long)f * (n - 1 - c);
    score[3] += (long long)f * c;
  }
  int o = 0;
  for (int k = 1; k < 4; ++k) if (score[k] < score[o]) o = k;

  Solver s;
  s.grid = &grid;
  s.out = &out;
  s.n = n;
  s.orient = o;
  s.init();

  s.best = 0;               
  s.goal = 1;
  s.collect = false;
  s.go(0, 0, 0, 0, 0);

  s.goal = s.best;          
  s.collect = true;
  s.depth = 0;
  s.go(0, 0, 0, 0, 0);
  return out;
}