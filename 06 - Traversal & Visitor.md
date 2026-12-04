# BAGIAN 6: AST Traversal dan Node Visitor

**Analogi:** AST itu seperti gedung dengan banyak ruangan. **Traversal** adalah petugas inspeksi yang mengunjungi setiap ruangan. **Visitor** adalah daftar tugasnya: "kalau masuk dapur, cek kompor; kalau masuk gudang, cek stok."

## 1. DFS vs BFS

Kita pakai pohon dari `(1 * 2) + 3`:

```
        +
       / \
      *   3
     / \
    1   2
```

```
DFS preorder  (masuk node, lalu turun) : +  *  1  2  3
DFS postorder (anak dulu, baru node)   : 1  2  *  3  +
BFS (per level, kiri ke kanan)         : +  *  3  1  2
```

- **DFS** turun sedalam mungkin dulu, memakai **rekursi** (atau stack).
- **BFS** menyapu per level, memakai **queue**.

Linter hampir selalu memakai **DFS**, karena urutan kunjungannya mengikuti urutan kode ditulis dan konteks parent tetap "hidup" selama turun (misalnya kita sedang di dalam fungsi mana).

## 2. Walker dasar dengan enter dan exit

```js
const isNode = (x) => x && typeof x.type === "string";

function walk(node, visitor, parent = null) {
  visitor.enter?.(node, parent);              // ① masuk node

  for (const key of Object.keys(node)) {      // ② kunjungi semua anak
    const child = node[key];
    if (Array.isArray(child)) {
      child.forEach((c) => isNode(c) && walk(c, visitor, node));
    } else if (isNode(child)) {
      walk(child, visitor, node);
    }
  }

  visitor.exit?.(node, parent);               // ③ keluar node
}
```

Yang terjadi di balik layar:
- `isNode` memfilter properti yang bukan node (seperti `loc`, `name`, `value`).
- Parameter `parent` diteruskan ke bawah, sehingga **setiap node tahu orang tuanya**.
- `enter` dipanggil sebelum anak, `exit` sesudah semua anak selesai (itu yang menghasilkan urutan postorder di atas).

Tool sungguhan tidak memakai `Object.keys`, melainkan daftar kunci anak per tipe node (misalnya `BinaryExpression → ["left", "right"]`). Hasilnya lebih cepat dan urutannya terjamin.

## 3. Visitor Pattern

Alih-alih satu fungsi dengan `if/else` raksasa, kita **mendaftarkan penangan per tipe node**:

```js
const visitor = {
  VariableDeclaration: { enter(node) { /* ... */ } },
  CallExpression:      { enter(node) { /* ... */ } },
};
// walker memanggil: visitor[node.type]?.enter(node, parent)
```

Keuntungannya: logika terpisah rapi per tipe node, dan walker tidak perlu tahu isi rule apa pun.

## 4. Kenapa `exit` penting?

Ada rule yang perlu **mencatat keadaan saat masuk dan membersihkannya saat keluar**. Contoh: menghitung kedalaman `if` bersarang.

```
enter IfStatement  →  depth++   (kalau depth > batas → report)
exit  IfStatement  →  depth--
```

Tanpa `exit`, `depth` tidak pernah turun dan semua `if` berikutnya salah dihitung. Pola yang sama dipakai untuk **scope tracking**: `enter` fungsi → push scope, `exit` fungsi → pop scope.

## 5. Parent-child traversal

Kadang node saja tidak cukup, kita perlu tahu **konteksnya**. Contoh: `Identifier(password)` itu sedang **dideklarasikan** atau **dipakai**?

```js
// Deklarasi: parent-nya VariableDeclarator dan node ini adalah id-nya
parent.type === "VariableDeclarator" && parent.id === node
```

Pengecekan seperti ini adalah dasar rule "variabel tidak terpakai".

## 6. Transformation dan Mutation

**Mutation** berarti mengubah node langsung:

```js
enter(node) {
  if (node.type === "VariableDeclaration" && node.kind === "var") node.kind = "let";
}
```

Setelah AST diubah, kita perlu **code generator** (misalnya `astring`) untuk mencetaknya kembali menjadi teks. Dua peringatan:

- Memutasi pohon **saat sedang ditelusuri** bisa menyebabkan node terlewat atau terulang, misalnya menghapus elemen array yang sedang diiterasi. Babel menyediakan API `path` (`replaceWith`, `remove`) untuk menanganinya dengan aman.
- Mencetak ulang AST biasanya **merusak format asli** (spasi, komentar). Karena itu linter memilih autofix berbasis **text range** (Bagian 5), sedangkan transpiler seperti Babel memang mengubah dan mencetak ulang kode.

## 7. Bagaimana Linter memakai visitor

Satu traversal DFS **dibagi untuk semua rule**:

```
            ┌─ no-console  ──── CallExpression
 DFS 1x  ───┼─ no-var      ──── VariableDeclaration
 (dispatch  ├─ no-eval     ──── CallExpression
  per tipe) └─ max-depth   ──── IfStatement (enter/exit)
```

Dengan 50 rule, pohon tetap hanya ditelusuri **sekali**, bukan 50 kali. Inilah alasan ESLint cepat. Bentuk rule-nya:

```js
create(context) {
  return {
    CallExpression(node) { /* cek console.log */ },
    VariableDeclaration(node) { /* cek var */ },
  };
}
```

Objek yang dikembalikan itu adalah **visitor**. Engine yang menjalankan walker-nya.

---

## Rangkuman

1. DFS (rekursif) dipakai linter, BFS (queue) jarang. Postorder = lewat `exit`.
2. Walker memanggil `enter` sebelum anak dan `exit` sesudahnya, sambil meneruskan `parent`.
3. Visitor Pattern memisahkan logika per tipe node dari mesin traversal.
4. `enter`/`exit` berpasangan untuk keadaan yang perlu dibersihkan (depth, scope).
5. Mutasi AST butuh kehati-hatian dan code generator. Linter lebih suka text-range fix.
6. Semua rule berbagi **satu** traversal.

## Pertanyaan Evaluasi

1. Untuk pohon `(1 * 2) + 3`, tulis urutan kunjungan DFS preorder dan postorder. Kapan rule butuh `exit` dan bukan `enter`?
2. **Rancang dulu, jangan langsung kode:** kamu ingin rule yang melaporkan `if` bersarang lebih dari 3 tingkat. Variabel apa yang kamu butuhkan, kapan ia naik, dan kapan turun?
3. Kenapa dengan 50 rule, linter tetap hanya satu kali melakukan traversal? Apa yang dikerjakan engine di setiap node?
