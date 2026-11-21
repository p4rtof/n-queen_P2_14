#include "nqueens.h"
#include <vector>
#include <string>
#include <utility>
#include <cstdint>

// WALLED - branch and bound pada graf konflik, memakai bitset 192-bit.
//
// Model : dinding memutus serangan. Tiap baris, kolom, diagonal "\" dan "/"
//         dipecah dinding menjadi SEGMEN. Satu segmen boleh berisi paling
//         banyak satu ratu (segmen = klik pada graf konflik). Ratu legal <=>
//         tidak ada dua ratu yang berbagi segmen.
// Bound : tiap jenis garis adalah penutup klik dari seluruh sel, jadi sisa ratu
//         <= banyaknya segmen (per jenis) yang masih punya sel kandidat.
//         Diambil minimum dari 4 jenis; cabang dipangkas jika
//         ratu_sekarang + bound < terbaik (sama dengan terbaik tetap dijelajahi,
//         karena SEMUA papan terbaik harus dikembalikan).
// Cabang: pilih segmen paling sempit (kandidat paling sedikit), lalu
//         "taruh ratu di salah satu selnya" atau "segmen ini kosong".
//         Tiap himpunan ratu tepat satu kali, tanpa duplikat.
// Memori: kerja = array tetap di stack (N <= 13). Solusi disimpan di buffer
//         1 byte per ratu; baru di akhir diubah ke vector hasil yang
//         di-reserve pas.
namespace {
constexpr int kWords = 3;            // 192 bit >= 13*13 sel
constexpr int kMaxCells = 64 * kWords;
constexpr int kMaxSeg = 4 * kMaxCells;

struct Bs { uint64_t w[kWords]; };
inline Bs bAnd(const Bs& a, const Bs& b) { Bs r; for (int i = 0; i < kWords; ++i) r.w[i] = a.w[i] & b.w[i]; return r; }
inline Bs bAndNot(const Bs& a, const Bs& b) { Bs r; for (int i = 0; i < kWords; ++i) r.w[i] = a.w[i] & ~b.w[i]; return r; }
inline bool bAny(const Bs& a) { return (a.w[0] | a.w[1] | a.w[2]) != 0; }
inline int bPop(const Bs& a) { return __builtin_popcountll(a.w[0]) + __builtin_popcountll(a.w[1]) + __builtin_popcountll(a.w[2]); }
inline void bSet(Bs& a, int i) { a.w[i >> 6] |= 1ull << (i & 63); }

struct Solver {
  int M = 0;
  int typeStart[5] = {0, 0, 0, 0, 0};
  Bs seg[kMaxSeg];
  Bs conf[kMaxCells];                // semua sel yang bentrok dengan sel i (termasuk i)
  int rowOf[kMaxCells], colOf[kMaxCells];
  int cur[kMaxCells], depth = 0;
  int best = -1;
  long long nsol = 0;
  std::vector<uint8_t> flat;         // nsol * best byte: indeks sel tiap ratu

  void record(int cnt) {
    if (cnt > best) { best = cnt; nsol = 0; flat.clear(); }
    if (cnt == best) {
      for (int i = 0; i < cnt; ++i) flat.push_back((uint8_t)cur[i]);
      ++nsol;
    }
  }

  void rec(const Bs& avail, int cnt) {
    if (!bAny(avail)) { record(cnt); return; }
    int bseg = -1, bpop = 1 << 30;
    for (int t = 0; t < 4; ++t) {
      int c = 0;
      for (int s = typeStart[t]; s < typeStart[t + 1]; ++s) {
        Bs x = bAnd(seg[s], avail);
        if (!bAny(x)) continue;
        ++c;
        int p = bPop(x);
        if (t < 2 && p < bpop) { bpop = p; bseg = s; }   // cabang hanya di baris/kolom
      }
      if (cnt + c < best) return;    // bound dari jenis garis ini sudah tak cukup
    }
    Bs cand = bAnd(seg[bseg], avail);
    for (int i = 0; i < kWords; ++i) {
      uint64_t w = cand.w[i];
      while (w) {
        int v = (i << 6) + __builtin_ctzll(w);
        w &= w - 1;
        cur[depth++] = v;
        rec(bAndNot(avail, conf[v]), cnt + 1);
        --depth;
      }
    }
    rec(bAndNot(avail, seg[bseg]), cnt);   // segmen ini dikosongkan
  }
};
// Tanpa dinding, soal ini sama dengan Normal: bitmask + simetri cermin
// jauh lebih cepat daripada branch and bound umum.
struct NoWall {
  int n;
  unsigned full;
  int cols[16];
  std::vector<std::vector<std::pair<int, int>>>* out;
  void emit() {
    std::vector<std::pair<int, int>> a, b;
    a.reserve(n); b.reserve(n);
    for (int r = 0; r < n; ++r) { a.emplace_back(r, cols[r]); b.emplace_back(r, n - 1 - cols[r]); }
    out->push_back(std::move(a));
    out->push_back(std::move(b));
  }
  void place(int r, unsigned cm, unsigned d1, unsigned d2) {
    unsigned avail = ~(cm | d1 | d2) & full;
    while (avail) {
      unsigned bit = avail & -avail;
      avail ^= bit;
      cols[r] = __builtin_ctz(bit);
      if (r == n - 1) emit();
      else place(r + 1, cm | bit, ((d1 | bit) << 1) & full, (d2 | bit) >> 1);
    }
  }
  void run() {
    int half = n / 2;
    for (int c = 0; c < half; ++c) {
      unsigned bit = 1u << c;
      cols[0] = c;
      place(1, bit, (bit << 1) & full, bit >> 1);
    }
    if (n & 1) {                            // kolom tengah: batasi baris 1 ke kiri
      unsigned bit = 1u << half, d1 = (bit << 1) & full, d2 = bit >> 1;
      cols[0] = half;
      unsigned avail = ~(bit | d1 | d2) & full & ((1u << half) - 1);
      while (avail) {
        unsigned b = avail & -avail;
        avail ^= b;
        cols[1] = __builtin_ctz(b);
        place(2, bit | b, ((d1 | b) << 1) & full, (d2 | b) >> 1);
      }
    }
  }
};
}  // namespace

std::vector<std::vector<std::pair<int, int>>> solveWalled(int n, const std::vector<std::string>& grid) {
  std::vector<std::vector<std::pair<int, int>>> out;
  if (n > 13) return out;            // di luar batas bitset (tester: N <= 12)
  bool noWall = true;
  for (int r = 0; r < n && noWall; ++r)
    for (int c = 0; c < n; ++c) if (grid[r][c] == 'W') { noWall = false; break; }
  if (noWall) {
    if (n == 1) { out.push_back({{0, 0}}); return out; }
    if (n < 4) {                      // N=2,3: papan terbaik = ratu maksimum, cukup pakai jalur umum
      /* lanjut ke jalur umum di bawah */
    } else {
      NoWall w{n, (1u << n) - 1, {}, &out};
      w.run();
      return out;
    }
  }
  Solver s;
  int id[4][13 * 13];                // id segmen mentah tiap jenis per sel
  int cellIdx[13 * 13];
  int nxt[4] = {0, 0, 0, 0};
  auto wall = [&](int r, int c) { return grid[r][c] == 'W'; };

  for (int r = 0; r < n; ++r) {      // baris
    int g = nxt[0]++;
    for (int c = 0; c < n; ++c) { if (wall(r, c)) g = nxt[0]++; else id[0][r * n + c] = g; }
  }
  for (int c = 0; c < n; ++c) {      // kolom
    int g = nxt[1]++;
    for (int r = 0; r < n; ++r) { if (wall(r, c)) g = nxt[1]++; else id[1][r * n + c] = g; }
  }
  for (int sr = 0; sr < n; ++sr)
    for (int sc = 0; sc < n; ++sc) {
      if (sr == 0 || sc == 0) {      // diagonal "\"
        int g = nxt[2]++;
        for (int r = sr, c = sc; r < n && c < n; ++r, ++c) { if (wall(r, c)) g = nxt[2]++; else id[2][r * n + c] = g; }
      }
      if (sr == 0 || sc == n - 1) {  // diagonal "/"
        int g = nxt[3]++;
        for (int r = sr, c = sc; r < n && c >= 0; ++r, --c) { if (wall(r, c)) g = nxt[3]++; else id[3][r * n + c] = g; }
      }
    }

  {
    int k = 0;
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c)
        if (!wall(r, c)) { cellIdx[r * n + c] = k; s.rowOf[k] = r; s.colOf[k] = c; ++k; }
    s.M = k;
  }

  // susun mask segmen rapat per jenis
  int nseg = 0;
  for (int t = 0; t < 4; ++t) {
    s.typeStart[t] = nseg;
    int dense[2 * 13 * 13];            // id mentah <= 2N-1 + N*N
    for (int i = 0; i <= nxt[t]; ++i) dense[i] = -1;
    for (int r = 0; r < n; ++r)
      for (int c = 0; c < n; ++c) {
        if (wall(r, c)) continue;
        int raw = id[t][r * n + c];
        if (dense[raw] < 0) { dense[raw] = nseg++; s.seg[dense[raw]] = Bs{{0, 0, 0}}; }
        bSet(s.seg[dense[raw]], cellIdx[r * n + c]);
        id[t][r * n + c] = dense[raw];
      }
  }
  s.typeStart[4] = nseg;
  for (int i = 0; i < s.M; ++i) {
    Bs m{{0, 0, 0}};
    int r = s.rowOf[i], c = s.colOf[i];
    for (int t = 0; t < 4; ++t)
      for (int k = 0; k < kWords; ++k) m.w[k] |= s.seg[id[t][r * n + c]].w[k];
    s.conf[i] = m;
  }

  Bs all{{0, 0, 0}};
  for (int i = 0; i < s.M; ++i) bSet(all, i);
  s.rec(all, 0);

  // ubah buffer rapat menjadi hasil akhir (capacity pas)
  out.reserve((size_t)s.nsol);
  size_t q = (size_t)s.best;
  for (long long k = 0; k < s.nsol; ++k) {
    std::vector<std::pair<int, int>> board;
    board.reserve(q);
    for (size_t j = 0; j < q; ++j) {
      int cell = s.flat[(size_t)k * q + j];
      board.emplace_back(s.rowOf[cell], s.colOf[cell]);
    }
    out.push_back(std::move(board));
  }
  return out;
}