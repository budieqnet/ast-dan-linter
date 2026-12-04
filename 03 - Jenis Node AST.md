# BAGIAN 3: Jenis Node AST

**Analogi:** node itu seperti jenis balok Lego. Jumlah jenisnya terbatas, tapi dari kombinasinya kamu bisa membangun program sebesar apa pun.

**Satu konsep kunci dulu:**
- **Statement** = melakukan sesuatu (`const a = 1;`, `if`, `return`)
- **Expression** = menghasilkan nilai (`1 + 2`, `foo()`, `a.b`)

Nama node di bawah mengikuti standar **ESTree** (dibahas di Bagian 7).

---

## A. Struktur Dasar

**Program** adalah akar pohon. Properti utamanya `body` (array statement) dan `sourceType` (`"script"` atau `"module"`).

**VariableDeclaration** adalah deklarasi `var`/`let`/`const`, dengan `kind` dan `declarations[]` (bisa lebih dari satu: `let a, b;`).
**VariableDeclarator** adalah pasangan `id` dan `init`.
**Identifier** adalah nama (variabel, fungsi, properti), dengan `name`.
**Literal** adalah nilai tetap (angka, string, boolean), dengan `value` dan `raw`.

```js
const a = 1;
```
```
Program
└── VariableDeclaration (const)
    └── VariableDeclarator
        ├── id:   Identifier (a)
        └── init: Literal (1)
```

---

## B. Ekspresi

**BinaryExpression** adalah operasi dua sisi, `a + b`, dengan `left`, `operator`, `right`.
**UnaryExpression** adalah operasi satu sisi, `!ok` atau `-x`, dengan `operator` dan `argument`.

**CallExpression** adalah pemanggilan fungsi, dengan `callee` dan `arguments[]`.
**MemberExpression** adalah akses properti, `user.name`, dengan `object` dan `property`.

Keduanya sering bergabung. Ini bentuk yang nanti dipakai linter untuk mendeteksi `console.log`:

```js
console.log(x)
```
```
CallExpression
├── callee: MemberExpression
│   ├── object:   Identifier (console)
│   └── property: Identifier (log)
└── arguments: [ Identifier (x) ]
```

**ObjectExpression** adalah `{ a: 1 }`, dengan `properties[]` yang masing-masing node `Property` (`key` dan `value`).
**ArrayExpression** adalah `[1, 2]`, dengan `elements[]`.

**ArrowFunctionExpression** adalah `(a, b) => a + b`, dengan `params[]` dan `body`. Body bisa langsung expression (`expression: true`) atau `BlockStatement`. Berbeda dengan `FunctionDeclaration`, arrow adalah *expression* dan **tidak punya `id`**.

---

## C. Statement dan Alur Kontrol

**FunctionDeclaration** adalah `function add(a, b) {...}`, dengan `id`, `params[]`, dan `body` (sebuah `BlockStatement`).
**ReturnStatement** adalah `return ...;`, dengan `argument`.

```js
function add(a, b) { return a + b; }
```
```
FunctionDeclaration
├── id:     Identifier (add)
├── params: [ Identifier (a), Identifier (b) ]
└── body:   BlockStatement
    └── ReturnStatement
        └── argument: BinaryExpression (+)
```

**IfStatement** punya tiga anak: `test` (kondisi), `consequent` (blok if), dan `alternate` (blok else, opsional). `else if` hanyalah `alternate` yang berisi `IfStatement` lagi.

**ForStatement** punya `init`, `test`, `update`, dan `body`, yaitu empat bagian dari `for (init; test; update) body`.

---

## D. Modul

**ImportDeclaration** adalah `import fs from "fs";`, dengan `specifiers[]` (apa yang diimpor) dan `source` (Literal path modul).

**Export** punya catatan penting: di ESTree **tidak ada** node bernama `ExportDeclaration` tunggal. Yang ada:
- `ExportNamedDeclaration`: `export const x = 1;`
- `ExportDefaultDeclaration`: `export default foo;`
- `ExportAllDeclaration`: `export * from "m";`

Ini penting nanti saat menulis rule linter: kamu harus mencocokkan nama node yang benar.

---

## Rangkuman

1. Statement melakukan sesuatu, expression menghasilkan nilai.
2. `Program` adalah akar, dan `VariableDeclaration` terdiri dari `VariableDeclarator` yang berpasangan `id` dan `init`.
3. `console.log(x)` adalah `CallExpression` yang `callee`-nya `MemberExpression`.
4. Fungsi: `FunctionDeclaration` (statement, punya `id`) vs `ArrowFunctionExpression` (expression, tanpa `id`).

**Tips praktik:** buka **astexplorer.net**, pilih parser `acorn`, lalu tempel kode apa pun untuk melihat AST aslinya. Itu cara tercepat membangun intuisi.

## Pertanyaan Evaluasi

1. Apa beda `Statement` dan `Expression`? Termasuk yang mana `const a = 1;` dan `1 + 2`?
2. Gambarkan AST untuk `const user = { name: "Budi" };`. Node apa saja yang muncul, dan di mana `Property` berada?
3. Kalau kamu ingin mendeteksi pemanggilan `eval("...")`, node apa yang harus dicari, dan properti mana yang dicek?
