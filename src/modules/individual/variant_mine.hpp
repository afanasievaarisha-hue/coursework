#pragma once
// Individual assignment 42: search extrema in a numeric array.
#include <charconv>
#include <cctype>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>
#include "../../json.hpp"

namespace TaskVariant {
inline constexpr std::size_t MIN_ARRAY_SIZE = 1;
inline constexpr std::size_t MAX_ARRAY_SIZE = 10000;
inline constexpr std::int64_t MIN_VALUE = -1000000000LL;
inline constexpr std::int64_t MAX_VALUE =  1000000000LL;

enum class SearchMode { Both, MinimumOnly, MaximumOnly };

struct Input {
    std::vector<std::int64_t> array;
    SearchMode mode = SearchMode::Both;
    std::string parse_error;
};

struct Output {
    std::optional<std::int64_t> minimum;
    std::optional<std::size_t> minimum_index;
    std::optional<std::int64_t> maximum;
    std::optional<std::size_t> maximum_index;
    std::optional<std::int64_t> range;
};

namespace detail {
class JsonReader {
public:
    explicit JsonReader(std::string_view text) : text_(text) {}
    bool parse(Input& out, std::string& error) {
        skip();
        if (!take('{')) return fail(error, "Тело запроса должно быть JSON-объектом");
        bool has_array = false, has_mode = false;
        skip();
        if (take('}')) return fail(error, "Отсутствует поле 'массив_чисел'");
        while (true) {
            std::string key;
            if (!read_string(key)) return fail(error, "Ожидалось строковое имя поля JSON-объекта");
            skip();
            if (!take(':')) return fail(error, "После имени поля ожидалось двоеточие");
            skip();
            if (key == "массив_чисел") {
                if (has_array) return fail(error, "Поле 'массив_чисел' указано повторно");
                if (!read_array(out.array, error)) return false;
                has_array = true;
            } else if (key == "тип_поиска") {
                if (has_mode) return fail(error, "Поле 'тип_поиска' указано повторно");
                std::string mode;
                if (!read_string(mode)) return fail(error, "Поле 'тип_поиска' должно быть строкой");
                if (mode == "оба") out.mode = SearchMode::Both;
                else if (mode == "только_минимум") out.mode = SearchMode::MinimumOnly;
                else if (mode == "только_максимум") out.mode = SearchMode::MaximumOnly;
                else return fail(error, "Недопустимый тип поиска: " + mode);
                has_mode = true;
            } else return fail(error, "Неизвестное поле: " + key);
            skip();
            if (take('}')) break;
            if (!take(',')) return fail(error, "Ожидалась запятая или закрывающая скобка объекта");
            skip();
        }
        skip();
        if (pos_ != text_.size()) return fail(error, "После JSON-объекта обнаружены лишние символы");
        if (!has_array) return fail(error, "Отсутствует поле 'массив_чисел'");
        return true;
    }
private:
    std::string_view text_;
    std::size_t pos_ = 0;
    static bool fail(std::string& e, const std::string& m) { e = m; return false; }
    void skip() { while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) ++pos_; }
    bool take(char c) {
        if (pos_ < text_.size() && text_[pos_] == c) { ++pos_; return true; }
        return false;
    }
    bool read_string(std::string& out) {
        if (!take('"')) return false;
        out.clear();
        while (pos_ < text_.size()) {
            unsigned char c = static_cast<unsigned char>(text_[pos_++]);
            if (c == '"') return true;
            if (c < 0x20) return false;
            if (c != '\\') { out.push_back(static_cast<char>(c)); continue; }
            if (pos_ >= text_.size()) return false;
            char e = text_[pos_++];
            switch (e) {
                case '"': out.push_back('"'); break;
                case '\\': out.push_back('\\'); break;
                case '/': out.push_back('/'); break;
                case 'b': out.push_back('\b'); break;
                case 'f': out.push_back('\f'); break;
                case 'n': out.push_back('\n'); break;
                case 'r': out.push_back('\r'); break;
                case 't': out.push_back('\t'); break;
                default: return false;
            }
        }
        return false;
    }
    bool read_integer(std::int64_t& value) {
        std::size_t begin = pos_;
        if (pos_ < text_.size() && text_[pos_] == '-') ++pos_;
        std::size_t digits = pos_;
        while (pos_ < text_.size() && text_[pos_] >= '0' && text_[pos_] <= '9') ++pos_;
        if (digits == pos_) { pos_ = begin; return false; }
        auto token = text_.substr(begin, pos_ - begin);
        std::size_t first_digit = token.front() == '-' ? 1 : 0;
        if (token.size() > first_digit + 1 && token[first_digit] == '0') return false;
        auto parsed = std::from_chars(token.data(), token.data() + token.size(), value);
        return parsed.ec == std::errc{} && parsed.ptr == token.data() + token.size();
    }
    bool read_array(std::vector<std::int64_t>& values, std::string& error) {
        if (!take('[')) return fail(error, "Поле 'массив_чисел' должно быть массивом целых чисел");
        values.clear();
        skip();
        if (take(']')) return true;
        while (true) {
            skip();
            std::int64_t value = 0;
            if (!read_integer(value)) return fail(error, "Элементы массива должны быть целыми числами");
            values.push_back(value);
            if (values.size() > MAX_ARRAY_SIZE) return fail(error, "Количество элементов массива не должно превышать 10000");
            skip();
            if (take(']')) return true;
            if (!take(',')) return fail(error, "Ожидалась запятая или закрывающая скобка массива");
        }
    }
};
inline std::string quoted(const std::string& s) { return "\"" + jesc(s) + "\""; }
} // namespace detail

inline Input parse(const std::string& body) {
    Input input;
    std::string error;
    detail::JsonReader reader(body);
    if (!reader.parse(input, error)) input.parse_error = error;
    return input;
}

inline std::string validate(const Input& input) {
    if (!input.parse_error.empty()) return input.parse_error;
    if (input.array.size() < MIN_ARRAY_SIZE || input.array.size() > MAX_ARRAY_SIZE)
        return "Размер массива должен находиться в диапазоне от 1 до 10000";
    for (std::size_t i = 0; i < input.array.size(); ++i) {
        if (input.array[i] < MIN_VALUE || input.array[i] > MAX_VALUE)
            return "Элемент с индексом " + std::to_string(i) + " выходит за диапазон [-1000000000, 1000000000]";
    }
    return {};
}

// One pass, O(n). Strict comparisons keep the first index for repeated extrema.
inline Output calculate(const Input& input) {
    Output out;
    if (input.array.empty()) return out;
    std::int64_t minimum = input.array.front(), maximum = input.array.front();
    std::size_t minimum_index = 0, maximum_index = 0;
    for (std::size_t i = 1; i < input.array.size(); ++i) {
        if (input.mode != SearchMode::MaximumOnly && input.array[i] < minimum) {
            minimum = input.array[i]; minimum_index = i;
        }
        if (input.mode != SearchMode::MinimumOnly && input.array[i] > maximum) {
            maximum = input.array[i]; maximum_index = i;
        }
    }
    if (input.mode != SearchMode::MaximumOnly) {
        out.minimum = minimum; out.minimum_index = minimum_index;
    }
    if (input.mode != SearchMode::MinimumOnly) {
        out.maximum = maximum; out.maximum_index = maximum_index;
    }
    if (input.mode == SearchMode::Both) out.range = maximum - minimum;
    return out;
}

inline std::string to_json(const Output& out) {
    JArr result;
    if (out.minimum && out.minimum_index)
        result.add(detail::quoted("Минимум: " + std::to_string(*out.minimum) +
                                  " (индекс " + std::to_string(*out.minimum_index) + ")"));
    if (out.maximum && out.maximum_index)
        result.add(detail::quoted("Максимум: " + std::to_string(*out.maximum) +
                                  " (индекс " + std::to_string(*out.maximum_index) + ")"));
    if (out.range) result.add(detail::quoted("Размах: " + std::to_string(*out.range)));
    return result.str();
}
} // namespace TaskVariant
