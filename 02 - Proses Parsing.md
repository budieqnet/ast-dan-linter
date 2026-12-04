# BAGIAN 2: Proses Parsing

Kita pakai satu contoh sepanjang bab ini:

```js
const total = 10 + 20 * 5;
```

**Analogi:** membaca kalimat. Pertama kita kenali kata-katanya (lexer), lalu kita cek susunan tata bahasanya (parser), lalu kita pahami maknanya (AST).

## Tahap 1: Lexical Analysis dan Tokenization

Lexer membaca teks **karakter demi karakter** dan mengelompokkannya menjadi **token**. Dua istilah ini sebenarnya satu proses: *lexical analysis* adalah prosesnya, *tokenization* adalah hasilnya (daftar token).

```
Karakter: c o n s t _ t o t a l _ = _ 1 0 _ + _ 2 0 _ * _ 5 ;
            └────┘   └─────┘   │   └┘   │   └┘   │   │
            const    total     =   10    +   20   *   5  ;
```

Spasi dibuang karena tidak bermakna di sini. Hasil token:

| # | Tipe token | Nilai |
|---|---|---|
| 1 | Keyword | `const` |
| 2 | Identifier | `total` |
| 3 | Punctuator | `=` |
| 4 | Numeric | `10` |
| 5 | Punctuator | `+` |
| 6 | Numeric | `20` |
| 7 | Punctuator | `*` |
| 8 | Numeric | `5` |
| 9 | Punctuator | `;` |

**Penting:** lexer hanya tahu *"ini kata apa"*. Ia **tidak tahu** apakah urutannya valid. `const = = 10 const` juga lolos tokenization, tapi nanti ditolak parser.

## Tahap 2: Syntax Analysis dan Parsing

Parser menerima token dan mengecek apakah urutannya sesuai **grammar** bahasa. Contoh aturan grammar (disederhanakan):

```
VariableDeclaration → ("const"|"let"|"var") Identifier "=" Expression ";"
Expression          → Expression ("+"|"*") Expression | Literal
```

Syntax Analysis adalah tugasnya (mengecek aturan), Parsing adalah prosesnya (mengikuti aturan sambil membangun struktur). Kalau urutan salah, muncul **SyntaxError**. Kalau benar, parser membangun pohon.

## Tahap 3: AST Generation dan Operator Precedence

Pertanyaan kunci: `10 + 20 * 5` dibaca `(10 + 20) * 5` atau `10 + (20 * 5)`?

Aturan matematika: `*` lebih tinggi prioritasnya (**precedence**) daripada `+`, jadi `20 * 5` harus dihitung dulu. Parser menerjemahkan ini ke **kedalaman node**:

```
Program
└── VariableDeclaration (kind: "const")
    └── VariableDeclarator
        ├── id: Identifier (name: "total")
        └── init: BinaryExpression (+)
            ├── left:  Literal (10)
            └── right: BinaryExpression (*)
                ├── left:  Literal (20)
                └── right: Literal (5)
```

**Aturan emasnya:** operator yang prioritasnya lebih tinggi berada **lebih dalam** di pohon, sehingga dievaluasi lebih dulu. Evaluasi berjalan dari daun ke akar:

```
20 * 5   = 100      (node paling dalam)
10 + 100 = 110      (node di atasnya)
total    = 110
```

Kalau ditulis `(10 + 20) * 5`, kurung memaksa `+` turun lebih dalam, dan akarnya menjadi `*`. Itulah jawaban untuk pertanyaan 1 di Bagian 1: kurung tidak perlu node sendiri karena **bentuk pohon sudah menyimpan urutan**.

## Hubungan Antar-Node

- `VariableDeclarator` adalah parent dari `Identifier` dan `BinaryExpression(+)` (mereka sibling).
- `BinaryExpression(+)` adalah parent dari `Literal(10)` dan `BinaryExpression(*)` (sibling).
- `BinaryExpression(*)` adalah parent dari `Literal(20)` dan `Literal(5)`.

---

## Rangkuman

```
Teks → [Lexer] → Token → [Parser + Grammar] → AST
         "kata apa?"        "susunan valid?"     "struktur & makna"
```

1. Lexer mengubah karakter menjadi token (tipe + nilai).
2. Parser mengecek urutan token terhadap grammar dan membangun pohon.
3. Precedence menentukan kedalaman node: prioritas lebih tinggi berarti lebih dalam.

## Pertanyaan Evaluasi

1. Apa bedanya tugas lexer dan parser? Kenapa `const = = 10` lolos lexer tapi gagal di parser?
2. Gambarkan AST untuk `let r = 2 * 3 + 4;`. Operator mana yang jadi akar `init`, dan kenapa?
3. Tebak tanpa melihat: kalau kita tulis `let r = 2 * (3 + 4);`, AST-nya berubah di bagian mana?
