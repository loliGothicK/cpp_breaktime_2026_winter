#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string_view>
#include <type_traits>

// 推論ガイド版 static_string（テンプレート引数 N は終端 '\0' を除く文字数）
template <std::size_t N>
struct static_string {
    char data[N + 1]{};

    constexpr static_string() = default;

    constexpr static_string(const char (&str)[N + 1]) {
        std::copy_n(str, N + 1, data);
    }

    constexpr std::size_t size() const noexcept { return N; }
    constexpr const char* c_str() const noexcept { return data; }
    constexpr std::string_view view() const noexcept { return {data, N}; }
    constexpr operator std::string_view() const noexcept { return view(); }

    constexpr const char* begin() const noexcept { return data; }
    constexpr const char* end() const noexcept { return data + N; }

    constexpr bool operator==(const static_string&) const = default;
};

template <std::size_t N>
static_string(const char (&)[N]) -> static_string<N - 1>;

// コンパイル時文字列連結
template <std::size_t N1, std::size_t N2>
constexpr auto operator+(const static_string<N1>& lhs,
                         const static_string<N2>& rhs) {
    static_string<N1 + N2> result{};
    std::copy_n(lhs.data, N1, result.data);
    std::copy_n(rhs.data, N2, result.data + N1);
    return result;
}

// C++20 文字列リテラル演算子テンプレート
template <static_string Text>
constexpr auto operator""_s() {
    return Text;
}

// 実践例①: エンドポイントを型として表現
template <static_string Route>
struct endpoint {
    static constexpr std::string_view path() noexcept { return Route.view(); }
};

// 実践例②: コンパイル時検証付きロガー
template <static_string Tag>
void log_with_tag(std::string_view message) {
    static_assert(Tag.size() > 0, "Log tag must not be empty");
    static_assert(Tag.size() <= 8, "Log tag must be 8 chars or fewer");

    std::cout << '[' << Tag.view() << "] " << message << '\n';
}

int main() {
    // 1. テンプレート引数等価性の確認
    static_assert(std::is_same_v<endpoint<"/api/users">, endpoint<"/api/users">>);
    static_assert(!std::is_same_v<endpoint<"/api/users">, endpoint<"/api/orders">>);

    endpoint<"/api/users"> users_endpoint;
    std::cout << "Endpoint path: " << users_endpoint.path() << '\n';

    // 2. 文字列リテラル演算子 + コンパイル時連結
    constexpr auto api_prefix = "/api/v1"_s;
    constexpr auto user_path = api_prefix + "/users"_s;
    static_assert(user_path.size() == 13);
    static_assert(user_path.view() == "/api/v1/users");
    std::cout << "Concatenated path: " << user_path.view() << '\n';

    // 連結結果もそのままNTTPとして渡せる
    endpoint<user_path> v1_users_endpoint;
    std::cout << "V1 endpoint path: " << v1_users_endpoint.path() << '\n';

    // 3. コンパイル時検証付きロガー
    log_with_tag<"AUTH">("session initialized");
    log_with_tag<"DATABASE">("connection pool ready");

    return 0;
}
