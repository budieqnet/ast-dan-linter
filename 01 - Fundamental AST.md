# BAGIAN 1: Fundamental AST

**Analogi dulu.** Kalimat "Budi makan nasi" bukan sekadar 3 kata berurutan. Kita menguraikannya menjadi *subjek* (Budi), *predikat* (makan), dan *objek* (nasi). Komputer juga tidak bisa memahami source code sebagai teks mentah. Ia perlu **struktur**, dan struktur itu adalah **AST**.

## 1. Apa itu AST dan kenapa perlu?

**Abstract Syntax Tree** adalah representasi source code berbentuk pohon, dengan setiap node mewakili satu konstruksi bahasa (deklarasi, operasi, pemanggilan fungsi, dll.).

Bagi komputer, `let x = 5 + 3;` hanyalah deretan karakter. Tanpa struktur, ia tidak tahu bahwa `5 + 3` adalah nilai untuk `x`. Dengan AST, makna dan hubungan antarbagian kode menjadi eksplisit dan bisa diproses program.

## 2. Pipeline: dari teks ke AST

```
Source code  →  Lexer  →  Tokens  →  Parser  →  AST  →  Compiler / Linter / dll.
 "let x=5+3"   (pecah)   [let,x,=,5,+,3]  (susun)  (pohon)  (konsumen AST)
```

- **Lexer/Tokenizer**: memecah teks jadi potongan bermakna (*token*).
- **Parser**: menyusun token menjadi pohon sesuai aturan tata bahasa.
- **Konsumen AST**: compiler, interpreter, linter, dan lain-lain.

Bagian 2 membahas dua tahap pertama ini lebih dalam.

## 3. Contoh AST

Source: `let x = 5 + 3;`

```
Program
└── VariableDeclaration (kind: "let")
    └── VariableDeclarator
        ├── id:   Identifier (name: "x")
        └── init: BinaryExpression (operator: "+")
            ├── left:  Literal (5)
            └── right: Literal (3)
```

Perhatikan bahwa `;` dan spasi **tidak muncul**. Itulah arti "abstract": detail penulisan dibuang, hanya struktur makna yang dipertahankan.

## 4. Istilah node

- **Parent**: node di atas. `VariableDeclarator` adalah parent dari `Identifier` dan `BinaryExpression`.
- **Child**: node di bawah.
- **Sibling**: node sejajar dengan parent yang sama. `Identifier(x)` dan `BinaryExpression` bersaudara. `Literal(5)` dan `Literal(3)` juga.

## 5. CST vs AST vs Parse Tree

| | Parse Tree / CST | AST |
|---|---|---|
| Isi | Semua token, termasuk `;`, `(`, `)` | Hanya struktur bermakna |
| Ukuran | Besar | Ringkas |
| Tujuan | Mencerminkan tata bahasa persis | Memudahkan analisis |

Secara ketat, **Parse Tree = CST**. Dalam praktik, dua istilah ini sering dipakai bergantian. Contoh: `(5 + 3)` di CST punya node kurung, sedangkan di AST kurungnya hilang karena urutan sudah tercermin dari bentuk pohon.

## 6. Siapa yang memakai AST?

- **Compiler**: AST diubah jadi kode mesin atau bytecode.
- **Interpreter**: AST dijalankan langsung node demi node.
- **Transpiler** (Babel): AST diubah lalu dicetak jadi kode baru.
- **Bundler** (webpack/Rollup): AST dibaca untuk menemukan `import`/`export`.
- **Code analyzer/Linter**: AST diperiksa terhadap aturan.

Kesimpulannya, AST adalah "bahasa bersama" semua tools ini.

---

## Rangkuman

1. AST adalah pohon struktur dari source code, dengan detail sintaks dibuang.
2. Alurnya: source → token → AST → konsumen.
3. Node punya hubungan parent, child, dan sibling.
4. CST menyimpan semua detail, AST hanya makna.

## Pertanyaan Evaluasi

1. Kenapa `;` dan tanda kurung tidak ada di AST, tapi struktur `(5 + 3) * 2` tetap bisa dibedakan dari `5 + 3 * 2`?
2. Gambarkan AST (ASCII) untuk `const y = a + 1;`. Node apa saja yang muncul?
3. Dalam contoh `let x = 5 + 3;`, siapa saja sibling dari `Literal(5)`?
