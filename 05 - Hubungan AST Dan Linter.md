# BAGIAN 5: Hubungan AST dengan Linter

**Ide inti:** linter **tidak membaca kode sebagai teks**. Linter membaca **pohon**, lalu bertanya pada setiap node: *"Apakah kamu melanggar aturan?"*

Contoh yang kita pakai:

```js
const password = "123456";
console.log(password);
```

## Langkah 1 & 2: Parse dan bentuk AST

Parser dipanggil dengan opsi **location** aktif, sehingga setiap node membawa posisinya:

```
Program
├── VariableDeclaration (const)              baris 1
│   └── VariableDeclarator
│       ├── id:   Identifier (password)      baris 1, kolom 6
│       └── init: Literal ("123456")         baris 1, kolom 17
└── ExpressionStatement                      baris 2
    └── CallExpression                       baris 2, kolom 0
        ├── callee: MemberExpression
        │   ├── object:   Identifier (console)
        │   └── property: Identifier (log)
        └── arguments: [ Identifier (password) ]
```

Setiap node punya `loc: { start: {line, column}, end: {...} }` dan juga `start`/`end` berupa **offset karakter** dari awal file. Di Acorn, `line` dimulai dari 1 dan `column` dari 0.

## Langkah 3: Traversal

Linter menelusuri pohon dengan **DFS** (masuk sedalam mungkin dulu), dan di setiap node ia berhenti untuk memeriksa:

```
Program → VariableDeclaration → VariableDeclarator → Identifier(password) → Literal
→ ExpressionStatement → CallExpression → MemberExpression
→ Identifier(console) → Identifier(log) → Identifier(password)
```

(Mekanisme traversal dibahas penuh di Bagian 6.)

## Langkah 4 & 5: Mengenali node dan mencocokkan rule

Setiap rule **mendaftar** ke tipe node yang ia minati. Engine hanya memanggil rule saat tipe-nya cocok:

```
Node saat ini           Rule yang dipanggil
─────────────────────   ──────────────────────────
VariableDeclarator  →   no-hardcoded-credential
CallExpression      →   no-console
(tipe lain)         →   (tidak ada, dilewati)
```

Isi kedua rule, dalam pseudocode:

```js
// no-hardcoded-credential, dipanggil di VariableDeclarator
if (node.id.type === "Identifier"
    && /password|secret|token|api_?key/i.test(node.id.name)
    && node.init?.type === "Literal"
    && typeof node.init.value === "string")
  report(node, `Hardcoded credential pada "${node.id.name}"`);

// no-console, dipanggil di CallExpression
if (node.callee.type === "MemberExpression"
    && node.callee.object.name === "console")
  report(node, "Hindari console.log() di production");
```

Perhatikan bahwa `console.log` dikenali dari **bentuk pohon** `CallExpression → MemberExpression(console.log)`, bukan dari pencarian teks "console". Karena itu string `"console.log"` di dalam komentar atau teks tidak ikut tertangkap. Inilah keunggulan AST dibanding `grep`.

**Catatan jujur tentang "variabel harus digunakan":** pada contoh ini `password` **dipakai** di `console.log(password)`, jadi rule itu tidak terpicu. Tapi mendeteksinya tidak bisa hanya dengan satu node. Butuh **scope analysis**: mencatat deklarasi, lalu menghitung referensi. Ini kita bangun di Bagian 8.

## Langkah 6 & 7: Diagnostic dan lokasi

`report(node, message)` mengambil `node.loc.start` sebagai lokasi, lalu menyusun diagnostic:

```
{ ruleId:"no-hardcoded-credential", severity:"error",
  message:"...", line:1, column:6 }
```

Hasil akhir yang dilihat developer:

```
app.js
  1:7  error  Hardcoded credential pada "password"  no-hardcoded-credential
  2:1  warn   Hindari console.log() di production    no-console
```

Kolom tampil **+1** (1:7 dan 2:1) karena manusia menghitung kolom mulai dari 1, sedangkan parser mulai dari 0. Satu hal yang sering membingungkan pemula.

## Langkah 8: Autofix

Fix berbentuk **instruksi perubahan teks**, bukan mengubah AST langsung:

```js
fix: { range: [start, end], text: "let" }
```

Contoh rule `no-var` pada `var x = 1;`: node `VariableDeclaration` punya `start = 0`, jadi rentang `"var"` adalah `[0, 3]`.

```
source   = "var x = 1;"
hasil    = source.slice(0, 0) + "let" + source.slice(3)
         = "let x = 1;"
```

Rule credential **tidak aman di-autofix**, karena linter tidak tahu harus diganti apa. Paling jauh ia hanya memberi *saran* (misalnya `process.env.PASSWORD`), karena perubahannya mengubah perilaku program.

## Alur Lengkap

```
Source ──► Parser ──► AST (+loc) ──► Traversal (DFS)
                                        │ tiap node
                                        ▼
                              Rule cocok dengan tipe node?
                                 ya │         │ tidak → lanjut
                                    ▼
                           Kondisi dilanggar? ──► report()
                                                      │
                                    Diagnostics + (opsional) fix
                                                      │
                                                      ▼
                                              Laporan / Source baru
```

---

## Rangkuman

1. Linter bekerja pada **AST**, bukan teks, sehingga lebih akurat dibanding pencarian string.
2. Setiap rule mendaftar ke tipe node tertentu, dan engine memanggilnya saat traversal bertemu node itu.
3. Lokasi error berasal dari `loc` milik node (baris mulai 1, kolom mulai 0 di parser).
4. Autofix = penggantian teks berdasarkan `range`, diterapkan ke source string.
5. Rule yang butuh konteks lebih luas (unused variable) memerlukan scope analysis.

## Pertanyaan Evaluasi

1. Kenapa `no-console` mengecek struktur `CallExpression → MemberExpression`, bukan sekadar mencari teks `"console"`? Beri contoh kasus yang akan salah kalau pakai pencarian teks.
2. Kalau rule `no-hardcoded-credential` hanya didaftarkan ke `VariableDeclarator`, apa yang terlewat dari kode seperti `const config = { password: "123" };`? Node apa yang perlu ditambahkan?
3. Hitung sendiri: untuk `var x = 1;`, jika autofix mengganti `var` dengan `const`, berapa `range`-nya, dan apa hasil `slice`-nya?
