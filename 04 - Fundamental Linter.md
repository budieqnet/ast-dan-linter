# BAGIAN 4: Fundamental Linter

**Analogi:** Linter itu seperti **editor naskah**. Ia membaca tulisanmu dan menandai masalah ("kalimat ini ambigu", "kata ini salah ketik"), tapi ia tidak menjalankan ceritanya dan tidak menulis ulang tanpa izin.

## 1. Apa itu Linter?

Linter adalah tool **static analysis** yang membaca source code dan melaporkan masalah: potensi bug, praktik buruk, dan pelanggaran gaya, **tanpa menjalankan kodenya**. Nama "lint" berasal dari tool untuk bahasa C di Bell Labs pada akhir 1970-an.

## 2. Mengapa diperlukan?

JavaScript itu dinamis dan tidak punya tahap compile yang ketat, jadi banyak bug baru muncul saat **runtime**. Linter memindahkan penemuan bug ke **saat menulis kode**. Manfaat lainnya: gaya kode tim jadi seragam dan pelanggaran keamanan terdeteksi dini.

## 3. Linter vs Formatter vs Compiler vs Static Analyzer

| Tool | Tugas | Contoh |
|---|---|---|
| **Compiler** | Menerjemahkan kode ke bentuk lain, menolak kode yang salah secara bahasa | `tsc`, `gcc` |
| **Linter** | Mencari masalah di kode yang **sudah valid secara sintaks** | ESLint |
| **Formatter** | Merapikan tampilan (spasi, kutip), **makna tidak berubah** | Prettier |
| **Static Analyzer** | Analisis lebih dalam (data flow, lintas file, celah keamanan) | SonarQube, CodeQL |

Batasnya kabur. Linter bisa dianggap *static analyzer versi ringan*.

## 4 & 5. Tiga jenis kesalahan

```
syntax error    →  const = ;            parser gagal, AST tidak terbentuk
semantic error  →  console.log(abc);    sintaks valid, tapi `abc` tidak pernah dideklarasikan
style violation →  var x = 1;           valid dan jalan, tapi melanggar konvensi (pakai let/const)
```

Linter mendeteksi masalah dengan alur: **parse → AST → periksa pola di AST**. Kalau parsing gagal (syntax error), linter hanya bisa melapor *parsing error*, karena tidak ada pohon untuk diperiksa.

## 6. Bagaimana rule dibuat

Sebuah rule pada dasarnya terdiri dari empat bagian:

```
1. POLA   : node apa yang dicari?       → VariableDeclaration
2. KONDISI: kapan dianggap salah?       → kind === "var"
3. PESAN  : apa yang dilaporkan?        → "Gunakan let atau const"
4. FIX    : (opsional) cara memperbaiki → ganti "var" dengan "let"
```

Pseudocode (versi lengkapnya kita bangun di Bagian 8–9):

```js
// rule: no-var
onNode("VariableDeclaration", (node) => {
  if (node.kind === "var") report(node, "Gunakan let atau const");
});
```

## 7. Warning vs Error

Setiap rule punya **severity**: `off`, `warn`, atau `error`.
- `warn`: ditampilkan, build tetap lolos.
- `error`: ditampilkan, dan **exit code non-zero** sehingga CI/pipeline gagal.

Satu temuan disebut **diagnostic**, isinya kira-kira:

```
{ ruleId: "no-var", severity: "error", message: "...", line: 3, column: 1 }
```

## 8. Autofix

Rule yang mendukung autofix tidak cuma melapor, tapi juga memberi **instruksi perubahan teks**: "ganti karakter di posisi sekian sampai sekian dengan teks ini". Linter lalu menerapkannya ke source code. Detail mekanismenya ada di Bagian 5 dan 9.

## 9. Menganalisis tanpa menjalankan

Linter hanya membaca **struktur** (AST), tidak mengeksekusi kode. Analogi: arsitek memeriksa **blueprint**, bukan menguji gedung yang sudah berdiri. Konsekuensinya:
- ✅ Aman dan cepat, tidak perlu input atau environment.
- ⚠️ Tidak tahu **nilai runtime**. Linter tahu `x` ada, tapi tidak tahu isinya apa, sehingga kadang muncul *false positive* (salah lapor) atau *false negative* (terlewat).

## 10. Dampak pada kualitas, keamanan, maintainability

- **Kualitas:** menangkap variabel tak terpakai dan kode mati.
- **Keamanan:** melarang `eval()` dan mendeteksi credential yang ditulis langsung di kode.
- **Maintainability:** menjaga gaya konsisten dan membatasi kompleksitas fungsi.

---

## Rangkuman

```
Source → Parse → AST → [Rules memeriksa pola] → Diagnostics → Laporan
```

1. Linter adalah static analysis ringan yang bekerja pada AST tanpa menjalankan kode.
2. Compiler menolak kode salah, formatter merapikan tampilan, linter mencari masalah di kode yang valid.
3. Rule = pola node + kondisi + pesan + (opsional) fix.
4. Severity `error` bisa menggagalkan CI, `warn` tidak.

## Pertanyaan Evaluasi

1. Kenapa linter tidak bisa memeriksa rule style kalau kodenya mengandung syntax error?
2. Klasifikasikan masing-masing: (a) `let a = ;` (b) `let a = 1;` yang tidak pernah dipakai (c) `if(x){` tanpa spasi sesuai standar tim. Termasuk syntax, semantic, atau style?
3. Kenapa linter bisa memberi *false positive* walaupun tidak pernah menjalankan kode?
