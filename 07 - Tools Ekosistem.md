# BAGIAN 7: Tools dan Ekosistem AST

**Peta besar dulu.** Delapan nama ini tidak sejajar, perannya berbeda:

```
SPESIFIKASI : ESTree                 (aturan bentuk AST, bukan program)
PARSER      : Acorn, Espree, Babel Parser, TS Compiler API, Tree-sitter
PEMAKAI AST : ESLint (linter), Prettier (formatter)
```

## 1. ESTree (spesifikasi)

Kesepakatan komunitas tentang **bentuk node AST untuk JavaScript**: `Identifier`, `Literal`, `BinaryExpression`, dan seterusnya, termasuk properti masing-masing. Semua nama node di Bagian 3 berasal dari sini. Berasal dari format parser SpiderMonkey milik Mozilla. ESTree bukan library, hanya "kontrak".

## 2. Acorn

- **Fungsi:** parser JavaScript yang kecil dan cepat.
- **Cara kerja:** tokenisasi lalu recursive-descent parsing, menghasilkan AST berformat **ESTree**.
- **Kelebihan:** ringan, mudah dipahami, bisa diperluas lewat plugin (misalnya JSX).
- **Keterbatasan:** tidak mengenal TypeScript secara bawaan, dan hanya parser (tidak ada analisis).
- **Cocok untuk:** belajar dan proyek kita di Bagian 8.

```js
import * as acorn from "acorn";
const ast = acorn.parse("let x = 1", { ecmaVersion: "latest", locations: true });
```

## 3. Espree

- **Fungsi:** parser **bawaan ESLint**.
- **Cara kerja:** dibangun di atas Acorn, outputnya ESTree.
- **Keterbatasan:** tidak mendukung TypeScript, dan fokus mengikuti kebutuhan ESLint.
- **Catatan opsi:** memakai `loc: true`, bukan `locations`.

```js
import * as espree from "espree";
const ast = espree.parse("let x = 1", { ecmaVersion: "latest", loc: true });
```

## 4. Babel Parser (`@babel/parser`)

- **Fungsi:** parser untuk ekosistem Babel (transpiler).
- **Cara kerja:** parsing JS modern, JSX, TypeScript, Flow, dan proposal fitur baru lewat plugin.
- **Kelebihan:** mendukung sintaks paling lengkap dan paling cepat mengikuti fitur baru.
- **Keterbatasan:** bentuk AST-nya **mirip tapi tidak sama** dengan ESTree. Contoh: `StringLiteral`/`NumericLiteral` menggantikan `Literal`, dan akarnya `File → Program`. Ada plugin `estree` untuk menyamakannya.
- **Cocok untuk:** transformasi kode dan sintaks eksperimental.

```js
import { parse } from "@babel/parser";
const ast = parse("let x: number = 1", { sourceType: "module", plugins: ["typescript"] });
```

## 5. ESLint

- **Fungsi:** linter paling populer di JavaScript.
- **Cara kerja:** parser (default Espree) → AST → satu traversal yang menjalankan semua rule (visitor) → laporan, persis alur Bagian 5 dan 6.
- **Hubungan AST:** semua rule adalah visitor berbasis ESTree.
- **Kelebihan:** rule sendiri bisa ditulis, ada ekosistem plugin besar, dan mendukung autofix.
- **Keterbatasan:** analisis tipe tidak ada secara bawaan, dan untuk TypeScript perlu parser pengganti (`@typescript-eslint/parser`) yang mengonversi hasil ke bentuk ESTree.

## 6. TypeScript Compiler API

- **Fungsi:** akses ke compiler TypeScript dari kode.
- **Cara kerja:** `ts.createSourceFile` menghasilkan AST dengan **format sendiri** (bukan ESTree), dan node dibedakan lewat `SyntaxKind`. Tambahan penting: ada **type checker**.
- **Kelebihan:** satu-satunya jalur di daftar ini yang memberi **informasi tipe** (semantic).
- **Keterbatasan:** lebih berat, API lebih rumit, dan bentuk AST tidak kompatibel langsung dengan tool ESTree.
- **Cocok untuk:** refactoring dan analisis yang butuh tipe.

```js
import ts from "typescript";
const sf = ts.createSourceFile("a.ts", "let x = 1;", ts.ScriptTarget.Latest, true);
```

## 7. Tree-sitter

- **Fungsi:** parser generator yang **incremental**: saat kamu mengetik satu karakter, hanya bagian pohon yang berubah yang dihitung ulang.
- **Cara kerja:** menghasilkan **concrete syntax tree** (CST), tahan terhadap kode yang belum selesai atau salah, dan punya bahasa *query* untuk mencari pola. Ada puluhan grammar bahasa.
- **Kelebihan:** multi-bahasa, sangat cepat, dan error-tolerant (cocok untuk editor).
- **Keterbatasan:** bukan ESTree, jadi rule ESLint tidak bisa dipakai langsung, dan tidak ada analisis semantic.
- **Cocok untuk:** syntax highlighting, navigasi kode, dan tool lintas bahasa (termasuk AI coding agent).

## 8. Prettier

- **Fungsi:** **formatter**, bukan linter.
- **Cara kerja:** parsing kode memakai parser (Babel, TypeScript, dll.) → AST → mencetak ulang teks dengan aturan gayanya sendiri, sehingga format asli kamu sebagian besar diabaikan (komentar tetap dipertahankan).
- **Hubungan AST:** pencetakan dilakukan **dari AST**, bukan dari teks.
- **Keterbatasan:** tidak mendeteksi bug dan hanya sedikit opsi gaya.

```js
import * as prettier from "prettier";
await prettier.format("let   x=1", { parser: "babel" }); // "let x = 1;\n"
```

---

## Bagaimana ESTree menciptakan interoperabilitas

```
Acorn ──────┐
Espree ─────┼──► AST format ESTree ──► rule ESLint
Babel+estree┘                      ├──► scope analyzer
                                   └──► code generator (astring, escodegen)
```

Karena semua parser menghasilkan **bentuk yang sama**, satu rule (misalnya `no-console`) cukup ditulis sekali dan berjalan di parser mana pun. Scope analyzer dan code generator juga bisa dipakai bersama. Yang tidak berformat ESTree (Babel standar, TypeScript, Tree-sitter) butuh **adapter** atau konversi.

| | AST | Semantic (tipe) | Fokus |
|---|---|---|---|
| Acorn / Espree | ESTree | ❌ | parsing JS |
| Babel Parser | Babel AST | ❌ | sintaks lengkap |
| TS Compiler API | milik TS | ✅ | TypeScript |
| Tree-sitter | CST | ❌ | multi-bahasa, editor |

---

## Rangkuman

1. ESTree = kontrak bentuk AST. Acorn, Espree, dan Babel+estree mengikutinya.
2. ESLint = linter pemakai ESTree, Prettier = formatter berbasis AST.
3. TypeScript API unggul di informasi tipe, Tree-sitter unggul di kecepatan, toleransi error, dan multi-bahasa.
4. Pilih tool sesuai kebutuhan: belajar dan linter JS memakai Acorn, sintaks eksperimental memakai Babel, analisis tipe memakai TS API.

## Pertanyaan Evaluasi

1. Kenapa rule ESLint yang kita tulis untuk Espree bisa jalan di Acorn, tapi tidak langsung di Tree-sitter?
2. Kamu ingin mendeteksi "fungsi yang mengembalikan `string` padahal deklarasinya `number`". Tool mana yang cocok, dan kenapa Acorn tidak cukup?
3. Prettier dan ESLint sama-sama memakai AST. Apa perbedaan **tujuan** mereka dalam memakai AST tersebut?
