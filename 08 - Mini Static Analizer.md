# BAGIAN 8: Membangun Mini Static Analyzer (Tahap 1)

Mulai bagian ini kita **praktik**. Aturannya: satu tahap, jalankan, uji, baru lanjut. Tahap 1: **baca file → parse → lihat AST**.

## Target akhir (peta)

```
mini-linter/
├── package.json
├── samples/          ← file JS untuk diuji
├── src/
│   ├── cli.js        ← pintu masuk (Tahap 1)
│   ├── parser.js     ← pembungkus Acorn (Tahap 1)
│   ├── walker.js     ← traversal (Tahap 2)
│   ├── engine.js     ← menjalankan rules (Tahap 3)
│   ├── rules/        ← no-var, no-console, dll. (Tahap 4+)
│   └── reporter.js   ← format laporan (akhir)
└── test/
```

Alasan desainnya: **satu file, satu tanggung jawab**. Parser bisa diganti (Acorn → Babel) tanpa menyentuh rules, dan rule bisa ditambah tanpa menyentuh parser.

## Setup

```bash
mkdir mini-linter && cd mini-linter
npm init -y
npm pkg set type=module
npm install acorn
mkdir src samples
```

`type=module` membuat Node memakai `import`/`export` (ES Modules). Cek `package.json`: harus ada `"type": "module"`.

## File 1: `samples/bad.js` (bahan uji)

```js
var unused = 1;
const password = "123456";
console.log(password);
```

## File 2: `src/parser.js`

```js
import * as acorn from "acorn";

export function parse(code) {
  return acorn.parse(code, {
    ecmaVersion: "latest",
    sourceType: "module",
    locations: true,
  });
}
```

Baris demi baris:
- `import * as acorn`: mengambil seluruh isi library Acorn.
- `export function parse`: modul lain bisa memakai fungsi ini.
- `ecmaVersion: "latest"`: pahami sintaks JS terbaru.
- `sourceType: "module"`: izinkan `import`/`export`. Defaultnya `"script"`.
- `locations: true`: setiap node membawa `loc` (baris/kolom), bahan untuk laporan lokasi error nanti.

## File 3: `src/cli.js`

```js
import { readFileSync } from "node:fs";
import { parse } from "./parser.js";

const file = process.argv[2];
if (!file) {
  console.error("Usage: node src/cli.js <file.js>");
  process.exit(1);
}

const code = readFileSync(file, "utf8");
const ast = parse(code);
console.log(JSON.stringify(ast, null, 2));
```

Baris demi baris:
- `process.argv` adalah array `[pathNode, pathScript, argumen1, ...]`, jadi file target ada di indeks `2`.
- `process.exit(1)` keluar dengan **exit code non-zero** (konsep severity `error` dari Bagian 4).
- `readFileSync(file, "utf8")` membaca file menjadi **string**.
- `JSON.stringify(ast, null, 2)` mencetak pohon dengan indentasi 2 spasi.

## Jalankan

```bash
node src/cli.js samples/bad.js
```

**Yang terjadi di balik layar:** Node membaca file jadi string → Acorn memecahnya jadi token → parser rekursif menyusun pohon → hasilnya objek JavaScript biasa → `JSON.stringify` mencetaknya.

## Uji 1: tampilan ringkas

Sementara ganti baris terakhir `cli.js` dengan:

```js
console.log(ast.body.map((n) => `${n.type} @ ${n.loc.start.line}:${n.loc.start.column}`));
```

Output yang diharapkan:

```
[ 'VariableDeclaration @ 1:0',
  'VariableDeclaration @ 2:0',
  'ExpressionStatement @ 3:0' ]
```

## Uji 2: kode yang rusak

Buat `samples/broken.js` berisi satu baris:

```js
const = ;
```

Jalankan `node src/cli.js samples/broken.js`. Kamu akan melihat `SyntaxError` dengan posisi (sekitar `1:6`) dan stack trace panjang. Itulah syntax error dari Bagian 4: parser gagal, **AST tidak terbentuk**.

---

## Checkpoint (sebelum Tahap 2)

1. Tempel output Uji 1 kamu. Sama dengan yang diharapkan?
2. Apa yang terjadi kalau `sourceType: "module"` dihapus, lalu kamu parse file berisi `import fs from "fs";`? Coba, lalu jelaskan kenapa.
3. **Rancang dulu:** stack trace mentah itu tidak ramah untuk pengguna linter. Kalau kamu yang mendesain `cli.js`, apa yang sebaiknya dilakukan saat parsing gagal? Pikirkan: pesan apa yang ditampilkan, lokasi dari mana, dan exit code berapa. Tulis idemu (pseudocode boleh), jangan langsung kode.

Berikutnya, **Tahap 2**: menulis `walker.js`.
