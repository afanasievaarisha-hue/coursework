#pragma once

#include <algorithm>
#include <charconv>
#include <cctype>
#include <cstdint>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

namespace TaskVariant {

inline constexpr std::size_t MIN_ARRAY_SIZE = 1;
inline constexpr std::size_t MAX_ARRAY_SIZE = 10'000;
inline constexpr std::int64_t MIN_VALUE = -1'000'000'000LL;
inline constexpr std::int64_t MAX_VALUE =  1'000'000'000LL;

// The three modes correspond to the individual assignment specification.
enum class SearchMode { Both, MinimumOnly, MaximumOnly };

struct Input {
    std::vector<std::int64_t> array;
    SearchMode mode = SearchMode::Both;
    std::string parse_error; // Empty string means that parsing succeeded.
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
    explicit JsonReader(std::string_view source) : source_(source) {}

    bool parse_object(Input& result, std::string& error) {
        skip_ws();
        if (!consume('{')) {
            error = "Тело запроса должно быть JSON-объектом";
            return false;
        }

        bool has_array = false;
        skip_ws();
        if (consume('}')) {
            error = "Отсутствует поле 'массив_чисел'";
            return false;
        }

        while (true) {
            std::string key;
            if (!parse_string(key)) {
                error = "Ожидалось строковое имя поля JSON-объекта";
                return false;
            }
            skip_ws();
            if (!consume(':')) {
                error = "После имени поля ожидалось двоеточие";
                return false;
            }
            skip_ws();

            if (key == "массив_чисел" || key == "array") {
                if (has_array) {
                    error = "Поле массива указано повторно";
                    return false;
                }
                if (!parse_array(result.array, error)) return false;
                has_array = true;
            } else if (key == "тип_поиска" || key == "search_type") {
                std::string mode;
                if (!parse_string(mode)) {
                    error = "Поле 'тип_поиска' должно быть строкой";
                    return false;
                }
                if (mode == "оба" || mode == "both") result.mode = SearchMode::Both;
                else if (mode == "только_минимум" || mode == "minimum_only")
                    result.mode = SearchMode::MinimumOnly;
                else if (mode == "только_максимум" || mode == "maximum_only")
                    result.mode = SearchMode::MaximumOnly;
                else {
                    error = "Недопустимый тип поиска: " + mode;
                    return false;
                }
            } else {
                error = "Неизвестное поле: " + key;
                return false;
            }

            skip_ws();
            if (consume('}')) break;
            if (!consume(',')) {
                error = "Ожидалась запятая или закрывающая скобка объекта";
                return false;
            }
            skip_ws();
        }

        skip_ws();
        if (position_ != source_.size()) {
            error = "После JSON-объекта обнаружены лишние символы";
            return false;
        }
        if (!has_array) {
            error = "Отсутствует поле 'массив_чисел'";
            return false;
        }
        return true;
    }

private:
    std::string_view source_;
    std::size_t position_ = 0;

    void skip_ws() {
        while (position_ < source_.size() &&
               std::isspace(static_cast<unsigned char>(source_[position_]))) {
            ++position_;
        }
    }

    bool consume(char expected) {
        if (position_ < source_.size() && source_[position_] == expected) {
            ++position_;
            return true;
        }
        return false;
    }

    bool parse_string(std::string& out) {
        if (!consume('"')) return false;
        out.clear();
        while (position_ < source_.size()) {
            const char ch = source_[position_++];
            if (ch == '"') return true;
            if (ch == '\\') {
                if (position_ >= source_.size()) return false;
                const char escaped = source_[position_++];
                switch (escaped) {
                    case '"': out.push_back('"'); break;
                    case '\\': out.push_back('\\'); break;
                    case '/': out.push_back('/'); break;
                    case 'b': out.push_back('\b'); break;
                    case 'f': out.push_back('\f'); break;
                    case 'n': out.push_back('\n'); break;
                    case 'r': out.push_back('\r'); break;
                    case 't': out.push_back('\t'); break;
                    default: return false; // Unicode escapes are not needed for the ASCII keys.
                }
            } else {
                out.push_back(ch);
            }
        }
        return false;
    }

    bool parse_integer(std::int64_t& value) {
        const std::size_t start = position_;
        if (position_ < source_.size() && source_[position_] == '-') ++position_;
        const std::size_t digits_start = position_;
        while (position_ < source_.size() && source_[position_] >= '0' && source_[position_] <= '9')
            ++position_;
        if (digits_start == position_) {
            position_ = start;
            return false;
        }
        const auto token = source_.substr(start, position_ - start);
        const auto parsed = std::from_chars(token.data(), token.data() + token.size(), value);
        if (parsed.ec != std::errc{} || parsed.ptr != token.data() + token.size()) return false;
        // JSON integers cannot have leading zeroes except for the value zero.
        if (token.size() > 1 && token.front() == '0') return false;
        if (token.size() > 2 && token.front() == '-' && token[1] == '0') return false;
        return true;
    }

    bool parse_array(std::vector<std::int64_t>& values, std::string& error) {
        if (!consume('[')) {
            error = "Поле 'массив_чисел' должно быть массивом целых чисел";
            return false;
        }
        values.clear();
        skip_ws();
        if (consume(']')) return true; // validate() reports the empty-array constraint.

        while (true) {
            skip_ws();
            std::int64_t value = 0;
            if (!parse_integer(value)) {
                error = "Элементы массива должны быть целыми числами";
                return false;
            }
            values.push_back(value);
            if (values.size() > MAX_ARRAY_SIZE) {
                error = "Количество элементов массива не должно превышать 10000";
                return false;
            }
            skip_ws();
            if (consume(']')) return true;
            if (!consume(',')) {
                error = "Ожидалась запятая или закрывающая скобка массива";
                return false;
            }
        }
    }
};

inline std::string escape_json(const std::string& text) {
    std::string result;
    result.reserve(text.size() + 8);
    for (const unsigned char ch : text) {
        switch (ch) {
            case '"': result += "\\\""; break;
            case '\\': result += "\\\\"; break;
            case '\b': result += "\\b"; break;
            case '\f': result += "\\f"; break;
            case '\n': result += "\\n"; break;
            case '\r': result += "\\r"; break;
            case '\t': result += "\\t"; break;
            default: result.push_back(static_cast<char>(ch)); break;
        }
    }
    return result;
}

} // namespace detail

// parse(): converts a JSON request into a typed Input structure.
inline Input parse(const std::string& body) {
    Input input;
    std::string error;
    detail::JsonReader reader(body);
    if (!reader.parse_object(input, error)) input.parse_error = error;
    return input;
}

// validate(): checks all business constraints before the calculation starts.
inline std::string validate(const Input& input) {
    if (!input.parse_error.empty()) return input.parse_error;
    if (input.array.size() < MIN_ARRAY_SIZE || input.array.size() > MAX_ARRAY_SIZE)
        return "Размер массива должен находиться в диапазоне от 1 до 10000";
    for (std::size_t i = 0; i < input.array.size(); ++i) {
        if (input.array[i] < MIN_VALUE || input.array[i] > MAX_VALUE) {
            return "Элемент с индексом " + std::to_string(i) +
                   " выходит за диапазон [-1000000000, 1000000000]";
        }
    }
    return {};
}

// calculate(): one-pass linear scan. Equal values do not replace the first index.
inline Output calculate(const Input& input) {
    Output output;
    if (input.array.empty()) return output; // Defensive guard; callers validate first.

    std::int64_t minimum = input.array.front();
    std::int64_t maximum = input.array.front();
    std::size_t minimum_index = 0;
    std::size_t maximum_index = 0;

    // Each item is inspected exactly once. The mode decides which comparisons
    // are active, so unused extrema are not calculated.
    for (std::size_t i = 1; i < input.array.size(); ++i) {
        if (input.mode != SearchMode::MaximumOnly && input.array[i] < minimum) {
            minimum = input.array[i];
            minimum_index = i;
        }
        if (input.mode != SearchMode::MinimumOnly && input.array[i] > maximum) {
            maximum = input.array[i];
            maximum_index = i;
        }
    }

    if (input.mode != SearchMode::MaximumOnly) {
        output.minimum = minimum;
        output.minimum_index = minimum_index;
    }
    if (input.mode != SearchMode::MinimumOnly) {
        output.maximum = maximum;
        output.maximum_index = maximum_index;
    }
    if (input.mode == SearchMode::Both) {
        // Bounds guarantee that the difference fits into int64_t.
        output.range = maximum - minimum;
    }
    return output;
}

// to_json(): serializes the result in the exact textual form specified by the task.
inline std::string to_json(const Output& output) {
    std::vector<std::string> values;
    if (output.minimum && output.minimum_index) {
        values.push_back("Минимум: " + std::to_string(*output.minimum) +
                         " (индекс " + std::to_string(*output.minimum_index) + ")");
    }
    if (output.maximum && output.maximum_index) {
        values.push_back("Максимум: " + std::to_string(*output.maximum) +
                         " (индекс " + std::to_string(*output.maximum_index) + ")");
    }
    if (output.range) values.push_back("Размах: " + std::to_string(*output.range));

    std::ostringstream json;
    json << '[';;
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i != 0) json << ",";
        json << '\"' << detail::escape_json(values[i]) << "\"";
    }
    json << "]";
    return json.str();
}

} // namespace TaskVariant
