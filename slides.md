---
marp: true
theme: default
paginate: true
size: 16:9
header: "C++20で作る static_string"
footer: "C++20 勉強会"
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

# C++20で作る `static_string`

## 言語機能だけで「文字列リテラルをテンプレート引数に渡す」技術

発表者: （あなたの名前）
発表時間: 約15〜20分

<!--
スピーカーノート:
こんにちは！今日は「C++20で作る static_string」というテーマでお話しします。
最初に大事な前提ですが、ここで言う static_string は C++20 の標準ライブラリに追加された機能ではありません。
「C++20 の新しい言語機能を組み合わせることで、誰でもたった十数行で作れるようになったよ！」というお話です。
-->

---

# 今日のアジェンダ

1. **動機**: なぜ文字列リテラルをテンプレート引数に渡したいのか？
2. **C++17までの壁**: なぜ以前はそのまま書けなかったのか？
3. **C++20の3つの鍵**: クラス型NTTP・CTAD・`constexpr`
4. **最小実装とその仕組み**: 構造型（Structural Type）と推論のカラクリ
5. **実用的な設計**: `string_view` 対応・推論ガイド・ハマりどころ
6. **応用例**: ユーザー定義リテラル・コンパイル時連結・エコシステム事例

<!--
スピーカーノート:
本日の流れです。まず何が嬉しいのかを見て、C++17までのつらさを振り返ります。
そのあと C++20 の最小実装を見て、なぜ動くのかを言語仕様レベルで分解し、最後に実用的な拡張や応用例を紹介します。
-->

---

# まず、何がしたいのか？

こんなC++コードを書きたい！

```cpp
// エンドポイントのパスをテンプレート引数で直接指定したい
endpoint<"/api/users"> users_endpoint;
endpoint<"/api/orders"> orders_endpoint;

// ログタグをコンパイル時定数として型レベルで渡したい
log_with_tag<"AUTH">("login succeeded");
```

<div class="box">
<strong>ポイント</strong>：C++20標準ライブラリに <code>std::static_string</code> は<strong>存在しない</strong>。<br>
しかし、<strong>C++20の言語機能だけ</strong>でこれを実現する型を数十行で自作できる！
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

# C++20 がもたらした「3つの鍵」

---

# 3つの言語機能がパズルのように噛み合う

1. **クラス型の非型テンプレートパラメータ（P0732R2 / P1907R1）**
   - 一定の条件（**構造型**）を満たすクラス型をテンプレートの値引数に渡せるようになった！
2. **NTTP におけるクラステンプレート引数推論（CTAD）**
   - `template <static_string Route>` と書くだけで、文字列の長さ `N` を自動推論できる！
3. **`constexpr` の大幅強化**
   - `constexpr` コンストラクタや `<algorithm>`（`std::copy_n` など）がコンパイル時に動く！

<div class="box">
これら3つを組み合わせることで、<strong>「文字配列を持つ構造体」を直接テンプレート引数に渡せる</strong>ようになった。
</div>

<!--
スピーカーノート:
C++20 で入った「クラス型NTTP」「NTTPでのCTAD」「constexpr標準アルゴリズム」の3つが揃ったことで、一気に話がシンプルになりました。
では実際に最小実装を見てみましょう。
-->

---

# 最小実装はたったこれだけ！

```cpp
#include <algorithm>
#include <cstddef>

template <std::size_t N>
struct static_string {
    char data[N]{};

    constexpr static_string(const char (&str)[N]) {
        std::copy_n(str, N, data);
    }
};
```

### 呼び出し側
```cpp
template <static_string Route>
struct endpoint {
    static constexpr const char* path() { return Route.data; }
};

endpoint<"/api/users"> users_endpoint; // ✅ C++20でそのまま動く！
```

<!--
スピーカーノート:
驚かれるかもしれませんが、最小実装は本当にこれだけです。空行を含めても10行程度。
これだけで endpoint<"/api/users"> が標準C++20の範囲でそのままコンパイルできます。
ここから、この10行の裏側で何が起きているのかを1つずつ分解して解説します。
-->

---

# 深掘り①: どんなクラス型でも渡せるわけではない

C++20 で NTTP に使えるクラス型は **構造型（Structural Type）** に限られる。

### 構造型の主な要件
- すべての基底クラスと非静的データメンバが **`public`** かつ非 `mutable`
- すべての非静的データメンバ自身も構造型（配列・スカラー型・構造型クラスなど）
- リテラル型（`constexpr` コンストラクタを持つなど）

<div class="warn">
<strong>よくあるエラー</strong>：<code>data</code> を <code>private:</code> にすると構造型ではなくなり、NTTP として使えなくなる！
</div>

<!--
スピーカーノート:
最初の重要ポイントが「構造型（Structural Type）」です。
普段の設計感覚で char data[N] を private に隠蔽したくなりますが、それをやると構造型の条件から外れてコンパイルエラーになります。
メンバは必ず public にする必要があります。
-->

---

# 深掘り②: なぜサイズ `N` を書かなくていいのか？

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

# 深掘り③: 型の同一性はどう判定される？

```cpp
static_assert(std::is_same_v<endpoint<"/api/users">, endpoint<"/api/users">>); // ✅ true
static_assert(!std::is_same_v<endpoint<"/api/users">, endpoint<"/api/orders">>); // ✅ true
```

### テンプレート引数等価性（Template-Argument-Equivalence）
- クラス型NTTPの同一性は **全データメンバの値が等しいか** で判定される
- `data[0]` 〜 `data[N-1]` が1文字ずつ一致すれば **同じ型**、1文字でも違えば **別の型**

<div class="box small">
<strong>豆知識</strong>：当初の提案（P0732R2）では <code>auto operator<=>(const static_string&) const = default;</code> が必須だったが、C++20最終仕様（P1907R1）で構造型ベースに変更され、<strong>比較演算子の定義なし</strong>でNTTPに使えるようになった！
</div>

<!--
スピーカーノート:
3つ目のポイントは同一性です。
const char* のときはアドレス比較が問題でしたが、構造体として文字配列を値コピーしているため、中身が同じなら翻訳単位をまたいでも確実に同じ型になります。
また、C++20の途中までは宇宙船演算子が必要だったという記事もネットにありますが、最終的なC++20標準では不要になっています。
-->

---

<!-- _class: section-title -->

# 実用的に育ててみよう

---

# `std::string_view` 対応と便利メンバの追加

最小実装に `view()`・`size()`・イテレータ・比較演算子を追加する。

```cpp
template <std::size_t N>
struct static_string {
    char data[N]{};

    constexpr static_string(const char (&str)[N]) {
        std::copy_n(str, N, data);
    }

    constexpr std::size_t size() const noexcept { return N - 1; }
    constexpr const char* c_str() const noexcept { return data; }
    constexpr std::string_view view() const noexcept { return {data, N - 1}; }
    constexpr operator std::string_view() const noexcept { return view(); }

    constexpr const char* begin() const noexcept { return data; }
    constexpr const char* end() const noexcept { return data + N - 1; }

    constexpr bool operator==(const static_string&) const = default;
};
```

<!--
スピーカーノート:
実際のコードで使うなら、string_view への変換や size()、イテレータがあると非常に便利です。
ここで注意したいのは、N がヌル終端文字を含んでいるため、size() や view() の長さは N - 1 にしている点です。
-->

---

# 設計の分かれ道: `N` は「配列サイズ」か「文字数」か？

<div class="columns">
<div>

### パターンA: `N` = 配列サイズ（`\0`込み）
```cpp
template <std::size_t N>
struct static_string {
    char data[N]{};
    constexpr std::size_t size() const {
        return N - 1;
    }
};
// "hello" -> static_string<6>
```
- 実装が最もシンプル
- `static_string<6>` が5文字なのが少し直感に反する

</div>
<div>

### パターンB: `N` = 文字数（推論ガイド）
```cpp
template <std::size_t N>
struct static_string {
    char data[N + 1]{};
    constexpr static_string() = default;
    constexpr static_string(const char (&str)[N + 1]) {
        std::copy_n(str, N + 1, data);
    }
    constexpr std::size_t size() const { return N; }
};
template <std::size_t N>
static_string(const char (&)[N]) -> static_string<N - 1>;
// "hello" -> static_string<5>
```
- `static_string<5>` = 5文字で直感的！
- 連結時の型が `static_string<N1 + N2>` と綺麗

</div>
</div>

<!--
スピーカーノート:
ライブラリとして綺麗に設計したいときは、推論ガイドを使ってテンプレート引数 N を「終端文字を除いた文字数」にするパターンBが人気です。
"hello" が static_string<5> になりますし、あとで見る文字列連結の計算も N1 + N2 になってスッキリします。
-->

---

# ハマりどころ＆設計チェックリスト

| ポイント | 内容 | 対策 |
| :--- | :--- | :--- |
| **アクセス指定子** | `private` メンバがあると構造型にならない | データ配列は `public` にする |
| **終端 `'\0'` の扱い** | `size()` が1文字多くなりがち | `N - 1` または推論ガイドで `data[N + 1]` |
| **多言語・文字型対応** | `char8_t` や `wchar_t` も使いたい | `basic_static_string<CharT, N>` に一般化 |
| **テンプレート膨張** | 文字列ごとに別の型・関数が実体化される | 共通処理は `std::string_view` 引数の非テンプレート関数へ委譲 |

<!--
スピーカーノート:
実務で使うときの注意点をまとめました。
特に最後の「テンプレート膨張」は意識しておくと良いです。文字列ごとに別コードが生成されるので、重い処理は string_view を受け取る通常関数に逃がすとバイナリサイズを抑えられます。
-->

---

<!-- _class: section-title -->

# C++20 ならではの応用テクニック

---

# 応用①: 文字列リテラル演算子テンプレート & コンパイル時連結

C++20 では **ユーザー定義リテラルでもクラス型NTTPが使える**！

```cpp
// 推論ガイド版 static_string<N>（N = 文字数）を前提とする
template <std::size_t N1, std::size_t N2>
constexpr auto operator+(const static_string<N1>& lhs,
                         const static_string<N2>& rhs) {
    static_string<N1 + N2> result{};
    std::copy_n(lhs.data, N1, result.data);
    std::copy_n(rhs.data, N2, result.data + N1);
    return result;
}

template <static_string Text>
constexpr auto operator""_s() {
    return Text;
}
```

```cpp
constexpr auto full_path = "/api/v1"_s + "/users"_s; // コンパイル時に "/api/v1/users" を生成！
```

<!--
スピーカーノート:
C++20 のもう一つの嬉しい強化が、ユーザー定義リテラルでのクラス型NTTP対応です。
"_s" リテラルと constexpr な operator+ を定義すれば、実行時コストゼロでコンパイル時に文字列連結ができます。
-->

---

# 応用②: 実践コード例（コンパイル時検証付きロガー）

```cpp
#include <iostream>
#include <string_view>

template <static_string Tag>
void log_with_tag(std::string_view message) {
    static_assert(Tag.size() > 0, "Log tag must not be empty");
    static_assert(Tag.size() <= 8, "Log tag must be 8 chars or fewer");

    std::cout << '[' << Tag.view() << "] " << message << '\n';
}

int main() {
    log_with_tag<"AUTH">("session initialized");
    log_with_tag<"DATABASE">("connection pool ready");
    // log_with_tag<"">("error");            // ❌ コンパイル時に即エラー！
    // log_with_tag<"VERY_LONG_TAG">("..."); // ❌ コンパイル時に即エラー！
}
```

<!--
スピーカーノート:
実用的な例です。ログタグをテンプレート引数で受け取ることで、空タグや長すぎるタグを「実行前＝コンパイル時」に static_assert で弾くことができます。
-->

---

# 応用③: エコシステムでの活用と今後の標準化

### すでに使われている有名ライブラリ
- **CTRE (Compile Time Regular Expressions)**
  - `ctre::match<"[a-z]+([0-9]+)">(text)`
  - C++20の `ctll::fixed_string` がまさに今日紹介した仕組みそのもの！
- **コンパイル時パーサ / 名前付きタプル / 構造化ログ / ルータ**
  - 文字列を型情報に載せることで、ゼロオーバーヘッドな内部DSLを構築

### 標準ライブラリに入る予定は？
- `std::basic_fixed_string`（P3094）など、標準化に向けた提案が進行中
- C++26 静的リフレクション（P2996）などでもコンパイル時文字列の役割は拡大中
- **でも、C++20 なら今日から20行で自作してすぐ使える！**

<!--
スピーカーノート:
CTRE は最も有名な応用例です。正規表現パターンをテンプレート引数で渡して、コンパイル時に状態機械へ変換してしまいます。
標準ライブラリへの導入も議論されていますが、自作コストがとても低いので、C++20環境なら今すぐ手元で活用できます。
-->

---

# まとめ

- **`static_string` は言語機能ではない**が、C++20の言語機能で簡単に自作できる
- 支えている3つの仕組み：
  1. **クラス型 NTTP**（データメンバは `public` ＝ **構造型**にする）
  2. **CTAD**（`const char (&)[N]` からサイズを自動推論）
  3. **`constexpr` 強化**（コンパイル時のコピー・連結・検証）
- `std::string_view` 変換や推論ガイド・`operator""_s` を足すと一気に実用的になる

<div class="box">
<strong>まずは20行書いて、<code>template &lt;static_string Name&gt;</code> を試してみよう！</strong>
</div>

<!--
スピーカーノート:
まとめです。C++20のクラス型NTTP・CTAD・constexprの組み合わせで、文字列リテラルをテンプレート引数に渡す static_string が驚くほど簡単に作れるようになりました。
ぜひ自分のコードでもコンパイル時チェックやゼロコスト抽象化に活かしてみてください。ご清聴ありがとうございました！
-->
