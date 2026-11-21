# N-Queens Solver: Backtracking + Bitmask Pruning

Solver N-Queens untuk 4 kasus berbeda (Normal, Pre-placed, Holes, Walled), ditulis dalam C++17 dan dikompilasi ke WebAssembly untuk dijalankan di dalam tester.

Fokus implementasi ini ada pada dua hal:

- **Waktu**: pencarian dipangkas sekuat mungkin dan setiap node pencarian hanya memakai operasi bit O(1).
- **Memori**: pencarian tidak memakai alokasi heap sama sekali. Heap hanya dipakai untuk hasil, dan setiap hasil dialokasikan dengan ukuran tepat.

| File | Kasus | Fungsi |
|---|---|---|
| `Solver/mine/optimal-normal.cpp` | Normal | `solveNQueens` |
| `Solver/mine/optimal-preplaced.cpp` | Pre-placed | `solvePreplaced` |
| `Solver/mine/optimal-holes.cpp` | Holes | `solveHoles` |
| `Solver/mine/optimal-walled.cpp` | Walled | `solveWalled` |

---

## Konsep Dasar

### Backtracking

Backtracking menjelajahi ruang solusi secara rekursif, lalu memangkas cabang (*pruning*) begitu ditemukan pelanggaran constraint, tanpa meneruskan pencarian ke bawah cabang itu.

Pada N-Queens, pencarian dilakukan baris per baris (baris 0 sampai N-1). Tiap baris diberi tepat satu ratu pada kolom yang aman. Jika tidak ada kolom aman, algoritma mundur (*backtrack*) ke baris sebelumnya dan mencoba kolom lain.

### Representasi Bitmask

Tiga constraint (kolom, dua diagonal) disimpan sebagai bitmask integer, sehingga satu baris dicek dengan satu ekspresi bitwise.

| Mask | Arti |
|---|---|
| `cm` | bit ke-c menyala berarti kolom c sudah terisi ratu |
| `d1` | kolom yang terancam diagonal "`\`" (turun ke kanan) pada baris sekarang, digeser **kiri** tiap turun baris |
| `d2` | kolom yang terancam diagonal "`/`" (turun ke kiri) pada baris sekarang, digeser **kanan** tiap turun baris |

Kolom aman di baris sekarang:

```cpp
unsigned avail = ~(cm | d1 | d2) & full;   // full = (1u << n) - 1
```

Setiap bit yang menyala di `avail` adalah kolom valid. Bit paling kanan diambil dengan `avail & -avail`, indeks kolomnya didapat lewat `__builtin_ctz`, dan bit yang sudah dicoba dibuang dengan `avail ^= bit`.

```cpp
while (avail) {
  unsigned bit = avail & -avail;
  avail ^= bit;
  cols[r] = __builtin_ctz(bit);
  place(r + 1, cm | bit, ((d1 | bit) << 1) & full, (d2 | bit) >> 1);
}
```

Pergeseran `d1 << 1` dan `d2 >> 1` adalah kuncinya. Ancaman diagonal bergeser satu posisi tiap turun satu baris, sehingga proyeksi diagonal tetap akurat tanpa iterasi sel.

### Optimasi yang dipakai di semua kasus

1. **Baris terakhir tidak direkursi.** Tiap bit yang tersisa di `avail` pada baris terakhir langsung menjadi satu solusi. Ini menghemat satu level pemanggilan fungsi untuk setiap solusi.
2. **Memori kerja O(N) di stack.** Array `cols`, `freeM`, `blocked`, dan sejenisnya berukuran tetap di stack. Selama pencarian tidak ada `new` atau `malloc`.
3. **Hasil berukuran tepat.** Setiap solusi adalah `vector<int>` dengan kapasitas tepat N (dibuat dari rentang `cols .. cols+n`), tanpa slot kosong.

---

## Kasus 1: Normal (`optimal-normal.cpp`)

**Tujuan:** menempatkan N ratu di papan N×N kosong, mengembalikan semua susunan valid.

**Aturan:** tidak ada dua ratu yang berbagi baris, kolom, atau diagonal.

### Algoritma

Dasarnya backtracking bitmask seperti di atas, dengan dua tambahan.

**Simetri cermin.** Jika `s` adalah solusi, maka `s'[r] = n-1-s[r]` juga solusi. Karena itu hanya separuh papan yang ditelusuri, separuhnya lagi diperoleh dengan mencerminkan.

```
untuk c = 0 .. n/2 - 1:            // baris 0 hanya di separuh kiri
    cols[0] = c
    place(baris 1, ...)            // tiap solusi ditemukan -> simpan s dan cerminannya

jika n ganjil:                     // kolom tengah
    cols[0] = n/2
    batasi baris 1 hanya ke kolom < n/2   // supaya solusi dan cerminannya tidak dihitung dua kali
    place(baris 2, ...)
```

Pada kolom tengah, baris 1 tidak mungkin berada di kolom tengah atau tetangganya. Solusi dengan `cols[1] < n/2` dan cerminannya (`cols[1] > n/2`) saling lepas, jadi tiap pasangan tepat satu kali dicari. Hasilnya waktu pencarian turun sekitar setengah.

**Capacity pas.** Jumlah solusi N-Queens untuk N ≤ 12 (OEIS A000170) dipakai sebagai petunjuk `reserve`, sehingga vector luar tidak pernah tumbuh dan tidak ada realokasi.

```cpp
const int kCount[] = {1, 1, 0, 0, 2, 10, 4, 40, 92, 352, 724, 2680, 14200};
if (n <= 12) found.reserve(kCount[n]);   // hanya petunjuk kapasitas, tidak mempengaruhi kebenaran
```

### Snippet Kunci

```cpp
inline void emit(Ctx& x) {                  // simpan solusi dan cerminannya
  x.out->emplace_back(x.cols, x.cols + x.n);
  std::vector<int> m(x.n);
  for (int i = 0; i < x.n; ++i) m[i] = x.n - 1 - x.cols[i];
  x.out->push_back(std::move(m));
}
```

---

## Kasus 2: Pre-placed (`optimal-preplaced.cpp`)

**Tujuan:** sebagian ratu sudah terkunci di posisi tertentu. Temukan semua susunan N ratu valid yang mempertahankan ratu terkunci tersebut.

**Aturan:** sama seperti Normal, ditambah ratu terkunci wajib berada di posisi aslinya.

### Algoritma

**1. Validasi awal.** Jika dua ratu terkunci sudah saling menyerang (baris sama, kolom sama, atau diagonal sama), langsung dikembalikan daftar kosong.

**2. Preprocessing `blocked[r]`.** Untuk tiap ratu terkunci `(pr, pc)` dan tiap baris `r ≠ pr`, kolom `pc ± |r - pr|` (dua titik diagonalnya) ditandai terlarang di baris `r`. Serangan ratu terkunci jadi dihitung **sekali** di awal, bukan di tiap node.

```cpp
for (const auto& p : preplaced)
  for (int r = 0; r < n; ++r) {
    int d = std::abs(r - p.first);
    if (d == 0) continue;
    if (p.second - d >= 0) blocked[r] |= 1u << (p.second - d);
    if (p.second + d <  n) blocked[r] |= 1u << (p.second + d);
  }
```

Kolom ratu terkunci dimasukkan ke `cm` awal (`cm0`), sehingga baris bebas tidak bisa memakai kolom yang sudah dipesan.

**3. DFS hanya di baris bebas.** Baris terkunci dilewati, tetapi diagonal tetap digeser satu langkah agar proyeksinya tetap benar.

```cpp
while (r < n && fixedCol[r] >= 0) {   // lewati baris terkunci
  ++r;
  d1 = (d1 << 1) & full;
  d2 >>= 1;
}
unsigned avail = ~(cm | d1 | d2 | blocked[r]) & full;
```

Karena baris terkunci tidak dicabangkan dan semua serangan dari ratu terkunci sudah ada di `blocked[r]` (termasuk ke baris di atasnya), ruang pencarian mengecil. Semakin banyak ratu terkunci, semakin cepat pencarian.

---

## Kasus 3: Holes (`optimal-holes.cpp`)

**Tujuan:** papan memiliki lubang (`H`). Ratu tidak boleh berdiri di atas lubang, tetapi serangan tetap menembus lubang. Temukan semua susunan valid.

**Aturan:** sama seperti Normal, ditambah larangan menaruh ratu di sel berlubang.

### Algoritma

Perbedaannya dari Normal hanya pada himpunan kolom kandidat. Saat preprocessing dibuat `freeM[r]`, yaitu bitmask kolom non-lubang di baris `r`.

```cpp
for (int r = 0; r < n; ++r) {
  for (int c = 0; c < n; ++c)
    if (grid[r][c] != 'H') freeM[r] |= 1u << c;
  if (!freeM[r]) return found;          // satu baris penuh lubang: tidak ada solusi
}
```

Saat DFS cukup satu operasi AND tambahan:

```cpp
unsigned avail = ~(cm | d1 | d2) & freeM[r];
```

Karena serangan menembus lubang, `d1` dan `d2` diperbarui persis seperti kasus Normal, tanpa perbedaan logika diagonal. Baris yang seluruhnya lubang langsung memutuskan bahwa tidak ada solusi.

---

## Kasus 4: Walled (`optimal-walled.cpp`)

**Tujuan:** papan memiliki tembok (`W`). Tembok memblokir serangan. Tujuannya bukan tepat N ratu, melainkan **sebanyak mungkin ratu**, dan semua susunan dengan jumlah ratu maksimum harus dikembalikan.

**Aturan:**

- Ratu tidak boleh berdiri di atas tembok.
- Serangan berhenti di tembok.
- Satu baris boleh berisi lebih dari satu ratu jika dipisahkan tembok.
- Tembok tidak menyerang.

### Ide Utama: Segmen = Klik

Pada kasus ini representasi `cols[r]` tidak cukup, dan menelusuri sel satu per satu di antara dua ratu terlalu lambat. Sebagai gantinya, tiap garis dipecah oleh tembok menjadi **segmen**:

- baris, kolom, diagonal "`\`", dan diagonal "`/`" masing-masing dipotong di tiap tembok;
- dua ratu saling serang **jika dan hanya jika** mereka berada di segmen yang sama (tidak ada tembok di antaranya);
- jadi satu segmen boleh berisi paling banyak satu ratu.

Tiap segmen disimpan sebagai bitset 192-bit (`3 × uint64`) atas indeks sel bebas. Untuk tiap sel `i` dihitung juga `conf[i]`, yaitu gabungan keempat segmen yang memuat sel itu, yang berarti "semua sel yang bentrok dengan `i`".

```cpp
struct Bs { uint64_t w[3]; };            // 192 bit, cukup untuk papan sampai 13x13
Bs seg[576];                             // semua segmen (4 jenis garis)
Bs conf[192];                            // sel yang bentrok dengan sel i (termasuk i)
```

### Branch and Bound

```
rec(avail, cnt):
    jika avail kosong -> catat solusi, selesai

    untuk tiap jenis garis (baris, kolom, diag1, diag2):
        c = banyak segmen yang masih punya sel kandidat di avail
        jika cnt + c < terbaik -> pangkas        // bound

    pilih segmen baris/kolom dengan kandidat paling sedikit
    untuk tiap sel v di segmen itu:
        taruh ratu di v -> rec(avail tanpa conf[v], cnt + 1)
    segmen ini dikosongkan -> rec(avail tanpa segmen itu, cnt)
```

**Bound.** Tiap jenis garis adalah penutup klik dari seluruh sel, sehingga sisa ratu paling banyak sama dengan banyaknya segmen yang masih punya kandidat. Dari empat jenis garis diambil yang paling kecil. Cabang dipangkas jika `cnt + bound < terbaik`. Jika **sama** dengan terbaik, cabang tetap dijelajahi karena semua susunan terbaik harus dikembalikan.

**Pemilihan cabang.** Dipilih segmen baris/kolom yang paling sempit (kandidat paling sedikit, prinsip *minimum remaining values*). Cabang "segmen dikosongkan" biasanya langsung terpangkas begitu jumlah ratu terbaik sudah tercapai, karena bound-nya turun satu.

**Tanpa duplikat.** Tiap himpunan ratu muncul tepat satu kali: ia memilih satu sel di segmen terpilih, atau tidak memilih sel mana pun di segmen itu.

```cpp
void rec(const Bs& avail, int cnt) {
  if (!bAny(avail)) { record(cnt); return; }
  // ... hitung bound per jenis garis dan pilih segmen terpendek ...
  for (setiap sel v di segmen terpilih) {
    cur[depth++] = v;
    rec(bAndNot(avail, conf[v]), cnt + 1);   // taruh ratu di v
    --depth;
  }
  rec(bAndNot(avail, seg[bseg]), cnt);       // segmen ini kosong
}
```

### Jalur Cepat Tanpa Tembok

Jika papan tidak memiliki tembok sama sekali, soalnya identik dengan Normal. Solver langsung memakai bitmask + simetri cermin (seperti Kasus 1) dan mengubah hasilnya menjadi pasangan `(row, col)`. Cara ini jauh lebih cepat daripada branch and bound umum.

### Penyimpanan Solusi

Selama pencarian, solusi disimpan di buffer datar `vector<uint8_t>` dengan 1 byte per ratu (indeks sel). Ketika ditemukan susunan yang lebih baik, buffer dikosongkan. Baru di akhir buffer diubah menjadi `vector<vector<pair<int,int>>>` dengan `reserve` pas. Tidak ada alokasi per solusi selama pencarian, dan susunan yang akhirnya bukan yang terbaik tidak pernah menjadi objek vector.

---

## Analisis Kompleksitas

| Kasus | Waktu | Memori kerja | Memori hasil |
|---|---|---|---|
| Normal | O(jumlah node pencarian), batas atas O(N!), dengan simetri ≈ setengahnya | O(N) | O(S·N) |
| Pre-placed | sama, ruang pencarian hanya mencakup baris bebas | O(N) | O(S·N) |
| Holes | sama dengan Normal, ruang pencarian mengecil sesuai lubang | O(N) | O(S·N) |
| Walled | eksponensial di kasus terburuk (mencari semua himpunan independen maksimum), dipangkas oleh bound | O(N²) (bitset dan array tetap, N ≤ 13) | O(S·Q) |

Keterangan: S adalah jumlah solusi dan Q adalah jumlah ratu per susunan.

Pada Normal, Pre-placed, dan Holes tiap node pencarian membutuhkan waktu O(1) (operasi bit pada integer 32-bit), sehingga waktu total sebanding dengan banyak node yang dijelajahi.

---

## Pengujian

### Kebenaran

- **Normal:** jumlah solusi untuk N = 4 sampai 12 cocok dengan tabel OEIS A000170 (2, 10, 4, 40, 92, 352, 724, 2680, 14200). N = 13 menghasilkan 73.712 solusi, juga cocok.
- **Pre-placed dan Holes:** dibandingkan dengan brute force pada ratusan papan acak (N = 4 sampai 8), tanpa selisih. Kasus dua ratu terkunci yang saling menyerang menghasilkan daftar kosong.
- **Walled:** himpunan susunan terbaik dibandingkan dengan brute force atas semua subset sel (N ≤ 5) dan dengan solver pembanding pada 400 papan acak (N ≤ 10), semuanya identik.
- Semua solver dijalankan dengan AddressSanitizer dan UndefinedBehaviorSanitizer tanpa temuan.
- Pada tiap kasus, parameter kosong (P = 0, H = 0, W = 0) menghasilkan jawaban yang sama dengan Normal.

### Performa

Diukur secara native (`g++ -O2`), bukan di dalam WASM tester, sehingga angkanya sebagai gambaran relatif. Sebagai pembanding, contoh brute force dari tester tercatat sekitar 8 detik untuk N = 12 pada kasus Normal (menurut README tester).

| Kasus (N = 12) | Waktu | Jumlah solusi |
|---|---|---|
| Normal | ≈ 7 ms | 14.200 |
| Pre-placed, P = 0 | ≈ 11 ms | 14.200 |
| Pre-placed, P = 1 | ≈ 1 ms | 1.639 (contoh papan) |
| Holes, H = 0 | ≈ 11 ms | 14.200 |
| Holes, H = 6 | ≈ 6 ms | bergantung papan |
| Walled, W = 0 | ≈ 9 ms | 14.200 |
| Walled, W = 5 sampai 30 | ≈ 1 sampai 40 ms | bergantung papan |

Kasus Walled yang terberat adalah papan N = 12 dengan tepat 1 tembok (sekitar 0,5 detik pada sampel acak), jauh di bawah batas waktu tester.

### Memori

Memori kerja pencarian hanya array di stack. Heap peak praktis hanya hasilnya: untuk Normal N = 12, 14.200 solusi × 12 `int` ≈ 1,2 MB, yaitu batas bawah yang tidak bisa dikurangi selama tipe hasil adalah `vector<vector<int>>`.

---

## Perbandingan Singkat

| Kasus | Constraint tambahan | Teknik khusus | Return type |
|---|---|---|---|
| Normal | — | Bitmask + simetri cermin + `reserve` pas | `vector<vector<int>>` |
| Pre-placed | Ratu terkunci di baris tertentu | Validasi awal + `blocked[r]` + lewati baris terkunci | `vector<vector<int>>` |
| Holes | Sel tertentu tidak bisa diisi | `freeM[r]` per baris, serangan menembus lubang | `vector<vector<int>>` |
| Walled | Tembok memblokir serangan; maksimum ratu | Segmen sebagai klik + branch and bound (bitset 192-bit) | `vector<vector<pair<int,int>>>` |

Kasus 1 sampai 3 mengembalikan satu kolom per baris (`solution[r]` = kolom ratu di baris `r`). Kasus 4 mengembalikan daftar posisi `(row, col)` karena satu baris bisa kosong atau berisi lebih dari satu ratu.

---

## Cara Menjalankan

Taruh keempat file di `Solver/mine/`, lalu dari root proyek tester:

```bash
npm install
npm run build:solvers     # atau: npm run build:solvers -- --native
npm run dev
```

Pilih solver dari grup `mine` di dropdown tester, sesuai kasus yang dipilih.

## Batasan

- Bitmask `unsigned` (32-bit) membatasi Normal, Pre-placed, dan Holes pada N ≤ 16; bitset Walled membatasi N ≤ 13. Tester sendiri membatasi N sampai 12.
- Solver tidak memakai `NQ_SNAPSHOT`, sehingga Debug run tidak menampilkan jejak pencarian.
- Waktu pada tester (WASM) dapat berbeda dari angka native di atas.