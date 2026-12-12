#include <algorithm>
#include <array>
#include <charconv>
#include <concepts>
#include <cstddef>
#include <functional>
#include <iostream>
#include <optional>
#include <string>
#include <string_view>
#include <tuple>
#include <type_traits>
#include <utility>

// ============================================================================
// 1. C++20 最小限の static_string（構造型 + CTAD）
// ============================================================================
template <std::size_t N>
struct static_string {
    char data[N]{};

    constexpr static_string(const char (&str)[N]) {
        std::copy_n(str, N, data);
    }

    constexpr std::size_t size() const noexcept { return N - 1; }
    constexpr std::string_view view() const noexcept { return {data, N - 1}; }
    constexpr operator std::string_view() const noexcept { return view(); }
    template <std::size_t M>
    constexpr bool operator==(const static_string<M>& rhs) const noexcept {
        return view() == rhs.view();
    }
};

// ============================================================================
// 2. 名前付きレコード（渡した文字列リテラルに応じて戻り値の型そのものが変わる）
// ============================================================================
template <static_string Name, typename T>
struct field {
    static constexpr auto name = Name;
    using value_type = T;
    T value{};
};

template <typename... Fields>
struct record : Fields... {
    template <static_string Key>
    static consteval bool has_field() noexcept {
        return ((Fields::name == Key) || ...);
    }

    // Key に対応する field<Key, T> を見つけ、T& を返す
    template <static_string Key>
        requires (has_field<Key>())
    constexpr auto& get() noexcept {
        return get_impl<Key>(*this);
    }

    template <static_string Key>
        requires (has_field<Key>())
    constexpr const auto& get() const noexcept {
        return get_impl<Key>(*this);
    }

    // 全フィールドを（フィールド名, 値）のペアで走査（シリアライズ等に応用可能）
    template <typename Fn>
    constexpr void for_each(Fn&& fn) const {
        (std::invoke(std::forward<Fn>(fn), Fields::name.view(), static_cast<const Fields&>(*this).value), ...);
    }

private:
    template <static_string Key, typename T>
    static constexpr T& get_impl(field<Key, T>& f) noexcept {
        return f.value;
    }

    template <static_string Key, typename T>
    static constexpr const T& get_impl(const field<Key, T>& f) noexcept {
        return f.value;
    }
};

// ============================================================================
// 3. 型安全なルーティング定義（パス文字列からハンドラ引数の個数・型を静的決定）
//    例: "/users/{id:int}/posts/{slug:str}" -> (int, std::string_view)
// ============================================================================
namespace routing {

enum class param_kind { integer, text };

consteval std::size_t count_params(std::string_view pattern) {
    std::size_t count = 0;
    for (char c : pattern) {
        if (c == '{') ++count;
    }
    return count;
}

consteval param_kind nth_param_kind(std::string_view pattern, std::size_t index) {
    std::size_t seen = 0;
    std::size_t pos = 0;
    while ((pos = pattern.find('{', pos)) != std::string_view::npos) {
        std::size_t end = pattern.find('}', pos);
        if (seen == index) {
            auto spec = pattern.substr(pos + 1, end - pos - 1);
            auto colon = spec.find(':');
            auto type_name = (colon == std::string_view::npos) ? "str" : spec.substr(colon + 1);
            return (type_name == "int") ? param_kind::integer : param_kind::text;
        }
        ++seen;
        pos = end + 1;
    }
    return param_kind::text;
}

template <param_kind Kind>
using kind_to_type_t = std::conditional_t<Kind == param_kind::integer, int, std::string_view>;

template <typename T>
std::optional<T> parse_segment(std::string_view seg) {
    if constexpr (std::same_as<T, std::string_view>) {
        return seg;
    } else if constexpr (std::same_as<T, int>) {
        int value = 0;
        auto [ptr, ec] = std::from_chars(seg.data(), seg.data() + seg.size(), value);
        if (ec == std::errc{} && ptr == seg.data() + seg.size()) {
            return value;
        }
        return std::nullopt;
    }
}

template <static_string Pattern>
class route {
    static constexpr std::string_view pattern_v = Pattern.view();
    static constexpr std::size_t param_count = count_params(pattern_v);

    template <std::size_t I>
    using param_t = kind_to_type_t<nth_param_kind(pattern_v, I)>;

    template <typename Fn, std::size_t... Is>
    static consteval bool matches_signature(std::index_sequence<Is...>) {
        return std::invocable<Fn, param_t<Is>...>;
    }

    static bool extract_raw(std::string_view path,
                            std::array<std::string_view, param_count>& out) {
        std::size_t p_pos = 0;
        std::size_t i_pos = 0;
        std::size_t param_idx = 0;

        while (p_pos < pattern_v.size()) {
            if (pattern_v[p_pos] == '{') {
                std::size_t close = pattern_v.find('}', p_pos);
                std::size_t next_slash = path.find('/', i_pos);
                if (next_slash == std::string_view::npos) next_slash = path.size();
                if (next_slash == i_pos) return false;
                out[param_idx++] = path.substr(i_pos, next_slash - i_pos);
                p_pos = close + 1;
                i_pos = next_slash;
            } else {
                if (i_pos >= path.size() || path[i_pos] != pattern_v[p_pos]) return false;
                ++p_pos;
                ++i_pos;
            }
        }
        return i_pos == path.size();
    }

    template <typename Fn, std::size_t... Is>
    static bool invoke_typed(const std::array<std::string_view, param_count>& raw,
                             Fn&& handler,
                             std::index_sequence<Is...>) {
        auto parsed = std::tuple{parse_segment<param_t<Is>>(raw[Is])...};
        if (!(std::get<Is>(parsed).has_value() && ...)) {
            return false;
        }
        std::invoke(std::forward<Fn>(handler), *std::get<Is>(parsed)...);
        return true;
    }

public:
    template <typename Fn>
        requires (matches_signature<Fn>(std::make_index_sequence<param_count>{}))
    static bool dispatch(std::string_view path, Fn&& handler) {
        std::array<std::string_view, param_count> raw{};
        if (!extract_raw(path, raw)) return false;
        return invoke_typed(raw, std::forward<Fn>(handler),
                            std::make_index_sequence<param_count>{});
    }
};

} // namespace routing

// ============================================================================
// 4. メイン（実行デモ）
// ============================================================================
int main() {
    // --- Demo 1: テンプレート引数等価性 ---
    static_assert(std::same_as<
        routing::route<"/users/{id:int}">,
        routing::route<"/users/{id:int}">
    >);
    static_assert(!std::same_as<
        routing::route<"/users/{id:int}">,
        routing::route<"/orders/{id:int}">
    >);

    // --- Demo 2: 名前付きレコード ---
    record<
        field<"id", int>,
        field<"name", std::string>,
        field<"active", bool>
    > user{{42}, {"Alice"}, {true}};

    // 渡した文字列リテラルに応じて戻り値の型そのものが変わる！
    int&         id     = user.get<"id">();
    std::string& name   = user.get<"name">();
    bool&        active = user.get<"active">();

    static_assert(std::same_as<decltype(user.get<"id">()), int&>);
    static_assert(std::same_as<decltype(user.get<"name">()), std::string&>);
    static_assert(std::same_as<decltype(user.get<"active">()), bool&>);
    // user.get<"unknown">(); // ❌ コンパイルエラー（存在しないフィールド）

    name = "Alice (Admin)";
    std::cout << "=== Named Record ===\n";
    std::cout << "direct access: id=" << id << ", active=" << std::boolalpha << active << "\n";
    std::cout << "JSON-like dump: { ";
    bool first = true;
    user.for_each([&](std::string_view key, const auto& value) {
        if (!first) std::cout << ", ";
        first = false;
        std::cout << '"' << key << "\": ";
        if constexpr (std::convertible_to<decltype(value), std::string_view>) {
            std::cout << '"' << value << '"';
        } else {
            std::cout << value;
        }
    });
    std::cout << " }\n\n";

    // --- Demo 3: 型安全なルーティング定義 ---
    std::cout << "=== Type-Safe Routing ===\n";
    using post_route = routing::route<"/users/{id:int}/posts/{slug:str}">;

    auto post_handler = [](int user_id, std::string_view slug) {
        std::cout << "Matched! user_id=" << user_id << ", slug=\"" << slug << "\"\n";
    };

    // 引数型や個数が合わないハンドラはコンパイルエラーになる：
    // post_route::dispatch("/users/42/posts/hello", [](int only_one) {});            // ❌
    // post_route::dispatch("/users/42/posts/hello", [](std::string_view, int) {});   // ❌

    for (std::string_view req : {
        "/users/42/posts/cpp20-static-string",
        "/users/not-an-int/posts/hello",
        "/orders/42"
    }) {
        std::cout << "GET " << req << " -> ";
        if (!post_route::dispatch(req, post_handler)) {
            std::cout << "404 Not Found\n";
        }
    }

    return 0;
}
