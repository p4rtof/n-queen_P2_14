#include "nqueens.h"
#include <vector>
#include <string>
#include <utility>

// Walled: dinding memutus serangan dan tidak menyerang. Dua ratu saling serang
// hanya jika sebaris/sekolom/sediagonal TANPA dinding di antaranya.
// Ide: pecah tiap garis (baris, kolom, dua diagonal) menjadi "segmen" yang
// dipisah dinding. Satu segmen boleh berisi paling banyak satu ratu.
// Lalu cari semua himpunan sel dengan jumlah ratu terbanyak (branch and bound).
namespace {
struct Cell { int r, c, rs, cs, ds, as; };

struct Solver {
  int n, M, best = -1;
  std::vector<Cell> cells;
  std::vector<char> rowU, colU, dU, aU;
  std::vector<int> rowSeen, colSeen;
  int tick = 0;
  std::vector<std::pair<int, int>> cur;
  std::vector<std::vector<std::pair<int, int>>> out;

  // Batas atas sisa ratu: segmen baris / kolom berbeda yang masih bisa dipakai.
  int bound(int k) {
    ++tick;
    int rr = 0, cc = 0;
    for (int i = k; i < M; ++i) {
      const Cell& x = cells[i];
      if (rowU[x.rs] || colU[x.cs] || dU[x.ds] || aU[x.as]) continue;
      if (rowSeen[x.rs] != tick) { rowSeen[x.rs] = tick; ++rr; }
      if (colSeen[x.cs] != tick) { colSeen[x.cs] = tick; ++cc; }
    }
    return rr < cc ? rr : cc;
  }

  void record(int cnt) {
    if (cnt > best) { best = cnt; out.clear(); }
    out.push_back(cur);
  }

  void rec(int k, int cnt) {
    int ub = bound(k);
    if (cnt + ub < best) return;          // tidak mungkin menyamai yang terbaik
    if (ub == 0) { record(cnt); return; } // tidak ada lagi yang bisa ditaruh
    const Cell& x = cells[k];
    if (!rowU[x.rs] && !colU[x.cs] && !dU[x.ds] && !aU[x.as]) {
      rowU[x.rs] = colU[x.cs] = dU[x.ds] = aU[x.as] = 1;
      cur.push_back({x.r, x.c});
      rec(k + 1, cnt + 1);
      cur.pop_back();
      rowU[x.rs] = colU[x.cs] = dU[x.ds] = aU[x.as] = 0;
    }
    rec(k + 1, cnt);                      // sel ini dikosongkan
  }
};
}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  Solver s;
  s.n = n;
  auto wall = [&](int r, int c) { return grid[r][c] == 'W'; };
  std::vector<int> rs(n * n, -1), cs(n * n, -1), ds(n * n, -1), as(n * n, -1);
  int idR = 0, idC = 0, idD = 0, idA = 0;
  for (int r = 0; r < n; ++r) {
    int seg = idR++;
    for (int c = 0; c < n; ++c) { if (wall(r, c)) seg = idR++; else rs[r * n + c] = seg; }
  }
  for (int c = 0; c < n; ++c) {
    int seg = idC++;
    for (int r = 0; r < n; ++r) { if (wall(r, c)) seg = idC++; else cs[r * n + c] = seg; }
  }
  for (int sr = 0; sr < n; ++sr)
    for (int sc = 0; sc < n; ++sc) {
      if (sr == 0 || sc == 0) {          // awal diagonal "\"
        int seg = idD++;
        for (int r = sr, c = sc; r < n && c < n; ++r, ++c) { if (wall(r, c)) seg = idD++; else ds[r * n + c] = seg; }
      }
      if (sr == 0 || sc == n - 1) {      // awal diagonal "/"
        int seg = idA++;
        for (int r = sr, c = sc; r < n && c >= 0; ++r, --c) { if (wall(r, c)) seg = idA++; else as[r * n + c] = seg; }
      }
    }
  for (int r = 0; r < n; ++r)
    for (int c = 0; c < n; ++c)
      if (!wall(r, c)) s.cells.push_back({r, c, rs[r * n + c], cs[r * n + c], ds[r * n + c], as[r * n + c]});
  s.M = (int)s.cells.size();
  int m = n * n + 1;
  s.rowU.assign(m, 0); s.colU.assign(m, 0); s.dU.assign(m, 0); s.aU.assign(m, 0);
  s.rowSeen.assign(m, 0); s.colSeen.assign(m, 0);
  s.rec(0, 0);
  return s.out;
}