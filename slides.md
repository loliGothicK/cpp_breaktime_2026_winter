---
marp: true
theme: default
paginate: true
size: 16:9
header: "C++20で作れるようになった static_string"
footer: "C++ breaktime 2026/Winter"
style: |
  section {
    font-family: "Segoe UI", "Hiragino Kaku Gothic ProN", "Yu Gothic UI", "Meiryo", sans-serif;
    font-size: 26px;
    line-height: 1.5;
    color: #1f2937;
    background-color: #ffffff;
    padding: 48px 60px;
  }
  section.lead {
    display: flex;
    flex-direction: column;
    justify-content: center;
    background: linear-gradient(135deg, #0f172a 0%, #1e3a8a 100%);
    color: #f8fafc;
  }
  section.lead h1 {
    color: #ffffff;
    font-size: 52px;
    border-bottom: none;
    margin-bottom: 16px;
  }
  section.lead h2 {
    color: #93c5fd;
    font-size: 28px;
    font-weight: 500;
  }
  section.lead p {
    color: #cbd5e1;
  }
  section.section-title {
    display: flex;
    flex-direction: column;
    justify-content: center;
    background: #f1f5f9;
    border-left: 16px solid #2563eb;
  }
  section.section-title h1 {
    font-size: 46px;
    color: #1e3a8a;
    border-bottom: none;
  }
  h1 {
    font-size: 36px;
    color: #1e3a8a;
    border-bottom: 3px solid #3b82f6;
    padding-bottom: 8px;
    margin-bottom: 24px;
  }
  h2 {
    font-size: 28px;
    color: #1d4ed8;
    margin-top: 16px;
    margin-bottom: 12px;
  }
  code {
    font-family: "Cascadia Code", "Fira Code", "Consolas", monospace;
    background: #f1f5f9;
    color: #0f172a;
    padding: 2px 6px;
    border-radius: 4px;
    font-size: 0.9em;
  }
  pre {
    background: #0f172a;
    color: #e2e8f0;
    border-radius: 10px;
    padding: 18px 22px;
    font-size: 20px;
    line-height: 1.45;
    box-shadow: 0 4px 12px rgba(15, 23, 42, 0.12);
  }
  pre code {
    background: transparent;
    color: inherit;
    padding: 0;
    font-size: inherit;
  }
  .columns {
    display: grid;
    grid-template-columns: 1fr 1fr;
    gap: 28px;
    align-items: start;
  }
  .box {
    background: #eff6ff;
    border-left: 6px solid #2563eb;
    padding: 16px 20px;
    border-radius: 6px;
    margin-top: 16px;
  }
  .warn {
    background: #fef2f2;
    border-left: 6px solid #dc2626;
    padding: 16px 20px;
    border-radius: 6px;
    margin-top: 16px;
  }
  .small {
    font-size: 21px;
    color: #475569;
  }
  table {
    width: 100%;
    border-collapse: collapse;
    font-size: 22px;
    margin-top: 12px;
  }
  th, td {
    border: 1px solid #cbd5e1;
    padding: 10px 14px;
    text-align: left;
  }
  th {
    background: #e2e8f0;
    color: #0f172a;
  }
---

<!-- _class: lead -->
<!-- _paginate: false -->
<!-- _header: "" -->
<!-- _footer: "" -->

# C++20で作れるようになった `static_string`

## 言語機能だけで「文字列リテラルをテンプレート引数に渡す」、そうC++20ならね

発表者: いなむのみたまのかみ

<!--
スピーカーノート:
こんにちは！今日は「C++20で作る static_string」というテーマでお話しします。
最初に大事な前提ですが、ここで言う static_string は C++20 の標準ライブラリに追加された機能ではありません。
「C++20 の新しい言語機能を組み合わせることで、誰でもたった十数行で作れるようになったよ！」というお話です。
-->

---

# 自己紹介

- **名前**: いなむのみたまのかみ
- **GitHub**: `LoliGothick`
- **好きな C++**: テンプレートメタプログラミング
- **作っているもの**: `mitama::unindent`（後半で少し紹介します）
- **最近のひとこと**: フランス料理にハマってます（作る方）

---

# 今日のアジェンダ

1. **動機**: なぜ文字列リテラルをテンプレート引数に渡したいのか？
2. **C++17までの壁**: なぜ以前はそのまま書けなかったのか？
3. **C++20の3つの鍵**: クラス型NTTP・CTAD・`constexpr`
4. **最小実装とその仕組み**: 構造型（Structural Type）と推論のカラクリ
5. **応用・実作事例**: 型レベル文字列の活用例・自作ライブラリ `unindent` の紹介

<!--
スピーカーノート:
本日の流れです。まず何が嬉しいのかを見て、C++17までのつらさを振り返ります。
そのあと C++20 の最小実装を見て、なぜ動くのかを言語仕様レベルで分解し、最後に NTTP を活かした応用例や自作ライブラリの事例を紹介します。
-->

---

# まず、何がしたいのか？

たとえば、こんなC++コードを書きたい！

```cpp
// エンドポイントのパスをテンプレート引数で直接指定したい
endpoint<"/api/users"> users_endpoint;
endpoint<"/api/orders"> orders_endpoint;
```

<div class="box">
<strong>ポイント</strong>
C++20の言語機能だけ</strong>でこれを実現する型を数十行で自作できるようになった
</div>

<!--
スピーカーノート:
やりたいことはシンプルです。山括弧の中に直接文字列リテラルを書きたい。
型の一部として文字列を持てると、コンパイル時の検証や、パスごとに異なる型を生成してゼロコストでルーティングする、といったことが可能になります。
-->

---

# なぜ C++17 まではできなかったのか？

素直に `const char*` で受けようとすると **コンパイルエラー** になる。

```cpp
template <const char* Route>
struct endpoint {};

endpoint<"/api/users"> users_endpoint; // ❌ コンパイルエラー！
```

### C++17 までの2つの制約
1. **文字列リテラルは非型テンプレート引数（NTTP）に直接渡せない**
   - 文字列リテラルは翻訳単位ごとにアドレスが異なりうるため、ポインタの同一性を保証できない
2. **NTTPに使える型が厳しく制限されていた**
   - 整数型・列挙型・ポインタ・参照・`std::nullptr_t` などに限定
   - **クラス型（構造体）はNG！**

<!--
スピーカーノート:
C++17以前でこれをやろうとすると、まずは const char* を試して怒られます。
文字列リテラルを直接渡せないし、じゃあ配列を包んだ構造体を渡そうと思っても、C++17まではクラス型をテンプレート値引数にできませんでした。
-->

---

# C++17 までの回避策（つらかった時代）

<div class="columns">
<div>

### 回避策①: 外部変数に切り出す
```cpp
static constexpr char users_route[] = "/api/users";
endpoint<users_route> users_endpoint;
```
- 使うたびに別行で `constexpr` 配列を定義する必要がある
- 呼び出し側がとにかく冗長

</div>
<div>

### 回避策②: `char...` パック展開
```cpp
template <char... Chars>
struct char_sequence {};

// 呼び出し側がつらい…
char_sequence<'/', 'a', 'p', 'i'> route;
```
- マクロ芸や非標準のGNU拡張（`operator""` テンプレート）に頼る必要があった

</div>
</div>

<!--
スピーカーノート:
C++17以前は、変数に一旦逃がすか、1文字ずつ char パックに分解するか、GCC/Clang の非標準拡張を使うしかありませんでした。
これが C++20 で劇的に変わります。
-->

---

<!-- _class: section-title -->

# C++20 がもたらした「3つの機能」

---

# 3つの言語機能のデザイナーズコンボ

1. **クラス型の非型テンプレートパラメータ（P0732R2 / P1907R1）**
   - 一定の条件（**構造型**）を満たすクラス型をテンプレートの値引数に渡せるようになった！
2. **NTTP におけるクラステンプレート引数推論（CTAD）**
   - `template <static_string Route>` と書くだけで、文字列の長さ `N` を自動推論できる！
3. **`constexpr` の大幅強化**
   - 可変サイズをもつコンテナのconstexpr化が大きい
   - `<algorithm>`/`<ranges>` がほとんど全部コンパイル時に動く！

<div class="box">
上2つで、<strong>「文字配列を持つ構造体」を直接テンプレート引数に渡せる</strong>ようになった。<br>
3つ目のダメ押しで、文字列を検査する標準ライブラリのアルゴリズムも普通にコンパイル時に使える。
</div>

<!--
スピーカーノート:
C++20 で入った「クラス型NTTP」「NTTPでのCTAD」「constexpr標準アルゴリズム」の3つが揃ったことで、一気に話がシンプルになりました。
では実際に最小実装を見てみましょう。
-->

---

# 最小実装はたったこれだけ！

```cpp
template <std::size_t N>
struct static_string {
    char data[N]{};
    constexpr static_string(const char (&str)[N]) {
        // #3 constexpr の大幅強化
        std::copy_n(str, N, data);
    }
};
```

### 呼び出し側
```cpp
// #1 クラス型の非型テンプレートパラメータ
template <static_string Route>
struct endpoint {
    static constexpr const char* path() { return Route.data; }
};
// #2 NTTP におけるクラステンプレート引数推論（CTAD）
endpoint<"/api/users"> users_endpoint; // ✅ そう、C++20ならね
```

<!--
スピーカーノート:
驚かれるかもしれませんが、最小実装は本当にこれだけです。空行を含めても10行程度。
これだけで endpoint<"/api/users"> が標準C++20の範囲でそのままコンパイルできます。
ここから、この10行の裏側で何が起きているのかを1つずつ分解して解説します。
-->

---

# 詳細①: どんなクラス型でも渡せるわけではない

C++20 で NTTP に使えるクラス型は **構造型（Structural Type）** に限られる。

### 構造型の主な要件
- すべての基底クラスと非静的データメンバが **`public`** かつ非 `mutable`
- すべての非静的データメンバ自身も構造型（配列・スカラー型・構造型クラスなど）
- リテラル型（`constexpr` コンストラクタを持つなど）

<!--
スピーカーノート:
最初の重要ポイントが「構造型（Structural Type）」です。
基底クラス・非静的データメンバがすべて public かつ非 mutable で、再帰的に構造型であり、リテラル型であることが求められます。
-->

---

# 詳細②: なぜサイズ `N` を書かなくていいのか？

```cpp
template <static_string Route> // ← クラステンプレート名だけ（プレースホルダ）
struct endpoint {};

endpoint<"/api/users"> users_endpoint;
```

### コンパイラ内部で行われているステップ
1. `"/api/users"` の型は `const char (&)[11]`（終端 `'\0'` 込みで11バイト）
2. `static_string(const char (&str)[N])` により **CTAD** が働き、`N = 11` と推論
3. コンパイル時に `static_string<11>{"/api/users"}` を構築
4. その値オブジェクトをテンプレート実引数 `Route` として渡す

<!--
スピーカーノート:
2つ目のポイントは CTAD です。
template <static_string Route> と書くと、C++20ではプレースホルダ型のNTTPとして扱われ、渡された文字列リテラルの配列長から N が自動推論されます。
終端のヌル文字も含まれるので、"/api/users" なら N = 11 です。
-->

---

# 詳細③: 型の同一性はどう判定される？

```cpp
static_assert(std::is_same_v<endpoint<"/api/users">, endpoint<"/api/users">>); // ✅ true
static_assert(!std::is_same_v<endpoint<"/api/users">, endpoint<"/api/orders">>); // ✅ true
```

### テンプレート引数等価性（Template-Argument-Equivalence）
- クラス型NTTPの同一性は **全データメンバの値が等しいか** で判定される
- `data[0]` 〜 `data[N-1]` が1文字ずつ一致すれば **同じ型**、1文字でも違えば **別の型**


<!--
スピーカーノート:
3つ目のポイントは同一性です。
const char* のときはアドレス比較が問題でしたが、構造体として文字配列を値コピーしているため、中身が同じなら翻訳単位をまたいでも確実に同じ型になります。
また、C++20の途中までは宇宙船演算子が必要だったという記事もネットにありますが、最終的なC++20標準では不要になっています。
-->

---

<!-- _class: section-title -->

# C++20 ならではの応用テクニック

---

# 応用①: NTTP の価値 ―― 文字列を「型」の世界に持ち込む

<div class="box">
単なる「コンパイル時計算」なら <code>constexpr</code> / <code>consteval</code> 関数で十分。<br>
<strong>NTTP の真価</strong>は、<strong>文字列の値を「型」の世界に持ち込み</strong>、内容に応じた型・コードを生成できること！
</div>

| 用途 | 書き方のイメージ | 「型」に持ち込むメリット |
| --- | --- | --- |
| **CTRE** | `ctre::match<"user_([0-9]+)">(s)` | キャプチャ数に応じた戻り値型と専用の状態機械を生成 |
| **ルーティング定義** | `router.get<"/users/{id}">(handler)` | パス変数からハンドラ引数の個数・型をコンパイル時照合 |
| **名前付きレコード** | `record<field<"id", int>, ...>` | フィールド名に応じて `get<"name">()` の戻り値型を決定 |

<!--
スピーカーノート:
ここが一番伝えたいポイントです。
単にコンパイル時に文字列の長さを数えたり連結・加工したりするだけなら、constexpr や consteval 関数で十分できます。
static_string を非型テンプレート引数（NTTP）として使う本当の強みは、「文字列の中身を『型』の世界に持ち込めること」にあります。
文字列が型の一部になると、その内容に応じて戻り値の型や引数の型そのものを変えられます。
代表的な例が、正規表現の CTRE、Web ルーティング定義、そして名前付きレコードです。
-->

---

# 応用②: 「型としての文字列」コードイメージ

<div class="columns">
<div>

### CTRE & ルーティング
```cpp
// パターンに応じて戻り値のキャプチャ型と状態機械を生成
if (auto [all, id] = ctre::match<"user_([0-9]+)">(s)) {
    handle_id(id.to_view());
}

// パスの {id} とハンドラ引数の型を照合
router.get<"/users/{id}">(
    [](int user_id) { /* ... */ }
);
```

</div>
<div>

### 名前付きレコード
```cpp
// フィールド名を型に埋め込んだゼロコストレコード
record<
    field<"id", int>,
    field<"name", std::string>
> user;

// 渡した文字列によって戻り値の型そのものが変わる！
int&         id   = user.get<"id">();
std::string& name = user.get<"name">();
```

</div>

<!--
スピーカーノート:
具体的なコードイメージを見てみましょう。
左上の CTRE では、正規表現パターンのキャプチャ数に応じて戻り値の型そのものが変わり、構造化束縛で安全に取り出せます。左下のルーティングでは、パス文字列からハンドラ引数の個数や型をコンパイル時に照合できます。
右側の名前付きレコードでは、get<"id">() なら int&、get<"name">() なら std::string& というように、渡した文字列リテラルに応じて戻り値の型そのものが変わります。これは constexpr 関数だけでは絶対にできない、NTTP ならではの表現力です。
-->

---

# 応用③: 自作ライブラリ事例 `mitama::unindent`

複数行生文字列リテラル `R"(...)"` の**インデント除去をコンパイル時に完結**させるライブラリ（`LoliGothick/unindent`）。

```cpp
using namespace mitama::unindent::literals;

constexpr auto python_snippet = R"(
    def greet():
      print("Hello")
      print("World")
)"_iv;

// コンパイル時に共通インデントが除去された std::string_view になる！
static_assert(python_snippet == "def greet():\n  print(\"Hello\")\n  print(\"World\")");
```

<div class="box small">
<code>_iv</code>（インデント除去）・<code>_i1v</code>（YAML風の段落折り返し）などを C++20 の文字列リテラル演算子テンプレートで実装！
</div>

<!--
スピーカーノート:
実際に私がこの仕組みを使って作った C++20 ライブラリ「unindent」を事例として紹介します。
C++ の生文字列リテラル R"(...)" は便利ですが、ソースコード上のインデントがそのまま文字列に入ってしまいます。
unindent では "_iv" や "_i1v" を付けるだけで、コンパイル時にインデントを綺麗に剥がしてくれます。
-->

---

# まとめ

- **`static_string` は言語機能ではない**が、C++20の言語機能で簡単に自作できる
- 支えている3つの仕組み：
  1. **クラス型 NTTP**（データメンバは `public` ＝ **構造型**にする）
  2. **CTAD**（`const char (&)[N]` からサイズを自動推論）
  3. **`constexpr` 強化**（コンパイル時のコピー・解析・検証）
- 単なるコンパイル時計算を超え、**文字列を「型」の世界に持ち込める**のが NTTP の真価

<div class="box">
<strong>まずは20行書いて、<code>template &lt;static_string Name&gt;</code> を試してみよう！</strong>
</div>

<!--
スピーカーノート:
まとめです。C++20のクラス型NTTP・CTAD・constexprの組み合わせで、文字列リテラルをテンプレート引数に渡す static_string が驚くほど簡単に作れるようになりました。
ぜひ自分のコードでもコンパイル時チェックやゼロコスト抽象化に活かしてみてください。ご清聴ありがとうございました！
-->

---

# 心の叫び

<div class="box">
<strong>C++26のリフレクションでやりたい放題したい！！</strong>
</div>

<!--
スピーカーノート:
まとめです。C++20のクラス型NTTP・CTAD・constexprの組み合わせで、文字列リテラルをテンプレート引数に渡す static_string が驚くほど簡単に作れるようになりました。
ぜひ自分のコードでもコンパイル時チェックやゼロコスト抽象化に活かしてみてください。ご清聴ありがとうございました！
-->
