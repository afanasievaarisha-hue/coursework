#include "../src/modules/individual/variant_mine.hpp"
#include <functional>
#include <iostream>
#include <string>
#include <vector>

struct Test { std::string name; std::function<bool()> run; };

static bool valid(const std::string& s) {
    return TaskVariant::validate(TaskVariant::parse(s)).empty();
}
static bool invalid(const std::string& s) { return !valid(s); }
static std::string output(const std::string& s) {
    auto in = TaskVariant::parse(s);
    auto error = TaskVariant::validate(in);
    return error.empty() ? TaskVariant::to_json(TaskVariant::calculate(in)) : "ERROR";
}
static bool check_mode(const std::string& json, TaskVariant::SearchMode expected,
                       bool expect_min, bool expect_max, bool expect_range,
                       const std::string& expected_json) {
    auto in = TaskVariant::parse(json);
    const auto error = TaskVariant::validate(in);
    if (!error.empty()) {
        std::cerr << "Mode test validation error: " << error << '\n';
        return false;
    }
    const auto out = TaskVariant::calculate(in);
    const auto actual_json = TaskVariant::to_json(out);
    const bool fields =
        static_cast<bool>(out.minimum) == expect_min &&
        static_cast<bool>(out.maximum) == expect_max &&
        static_cast<bool>(out.range) == expect_range;
    if (in.mode != expected || !fields ||
        (expect_min && (*out.minimum != 1 || *out.minimum_index != 3)) ||
        (expect_max && (*out.maximum != 9 || *out.maximum_index != 4)) ||
        actual_json != expected_json) {
        std::cerr << "Mode test diagnostic: actual_mode=" << static_cast<int>(in.mode)
                  << ", expected_mode=" << static_cast<int>(expected)
                  << ", actual_len=" << actual_json.size()
                  << ", expected_len=" << expected_json.size()
                  << ", actual_json=" << actual_json
                  << ", expected_json=" << expected_json << '\n';
        for (std::size_t i = 0; i < actual_json.size() || i < expected_json.size(); ++i) {
            const int a = i < actual_json.size() ? static_cast<unsigned char>(actual_json[i]) : -1;
            const int e = i < expected_json.size() ? static_cast<unsigned char>(expected_json[i]) : -1;
            if (a != e) { std::cerr << "first_difference_at=" << i << " actual_byte=" << a << " expected_byte=" << e << '\n'; break; }
        }
        return false;
    }
    return true;
}

int main() {
    using namespace TaskVariant;
    std::vector<Test> tests = {
        {"Example 1", [] { return output(R"({"массив_чисел":[5,2,8,1,9]})") == R"json(["Минимум: 1 (индекс 3)","Максимум: 9 (индекс 4)","Размах: 8"])json"; }},
        {"Example 2", [] { return output(R"({"массив_чисел":[-3,-1,-8,-5]})") == R"json(["Минимум: -8 (индекс 2)","Максимум: -1 (индекс 1)","Размах: 7"])json"; }},
        {"Single element", [] { return output(R"({"массив_чисел":[42]})") == R"json(["Минимум: 42 (индекс 0)","Максимум: 42 (индекс 0)","Размах: 0"])json"; }},
        {"Ascending", [] { return output(R"({"массив_чисел":[-2,0,3,7]})") == R"json(["Минимум: -2 (индекс 0)","Максимум: 7 (индекс 3)","Размах: 9"])json"; }},
        {"Descending", [] { return output(R"({"массив_чисел":[7,3,0,-2]})") == R"json(["Минимум: -2 (индекс 3)","Максимум: 7 (индекс 0)","Размах: 9"])json"; }},
        {"All equal", [] { return output(R"({"массив_чисел":[6,6,6]})") == R"json(["Минимум: 6 (индекс 0)","Максимум: 6 (индекс 0)","Размах: 0"])json"; }},
        {"Repeated minimum preserves first index", [] { return output(R"({"массив_чисел":[1,4,1,8]})").find("Минимум: 1 (индекс 0)") != std::string::npos; }},
        {"Repeated maximum preserves first index", [] { return output(R"({"массив_чисел":[9,1,9,2]})").find("Максимум: 9 (индекс 0)") != std::string::npos; }},
        {"Minimum-only mode", [] { return check_mode(R"({"массив_чисел":[5,2,8,1,9],"тип_поиска":"только_минимум"})", SearchMode::MinimumOnly, true, false, false, R"json(["Минимум: 1 (индекс 3)"])json"); }},
        {"Maximum-only mode", [] { return check_mode(R"({"массив_чисел":[5,2,8,1,9],"тип_поиска":"только_максимум"})", SearchMode::MaximumOnly, false, true, false, R"json(["Максимум: 9 (индекс 4)"])json"); }},
        {"Both mode explicitly", [] { return check_mode(R"({"массив_чисел":[5,2,8,1,9],"тип_поиска":"оба"})", SearchMode::Both, true, true, true, R"json(["Минимум: 1 (индекс 3)","Максимум: 9 (индекс 4)","Размах: 8"])json"); }},
        {"Full range", [] { return output(R"({"массив_чисел":[-1000000000,1000000000]})").find("Размах: 2000000000") != std::string::npos; }},
        {"Array size 10000", [] { std::string j=R"({"массив_чисел":[)"; for(int i=0;i<10000;++i){if(i)j+=',';j+='1';} j+="]}"; return valid(j); }},
        {"Minimum boundary", [] { return valid(R"({"массив_чисел":[-1000000000]})"); }},
        {"Maximum boundary", [] { return valid(R"({"массив_чисел":[1000000000]})"); }},
        {"Empty array", [] { return invalid(R"({"массив_чисел":[]})"); }},
        {"Array size 10001", [] { std::string j=R"({"массив_чисел":[)"; for(int i=0;i<10001;++i){if(i)j+=',';j+='1';} j+="]}"; return invalid(j); }},
        {"Below minimum", [] { return invalid(R"({"массив_чисел":[-1000000001]})"); }},
        {"Above maximum", [] { return invalid(R"({"массив_чисел":[1000000001]})"); }},
        {"Unknown mode", [] { return invalid(R"({"массив_чисел":[1,2],"тип_поиска":"среднее"})"); }},
        {"Floating-point value", [] { return invalid(R"({"массив_чисел":[1,2.5,3]})"); }},
        {"Missing array", [] { return invalid(R"({"тип_поиска":"оба"})"); }},
        {"Malformed JSON", [] { return invalid("{массив_чисел:[1,2]"); }}
    };
    std::size_t passed = 0;
    for (std::size_t i = 0; i < tests.size(); ++i) {
        bool ok = false;
        try { ok = tests[i].run(); } catch (...) { ok = false; }
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << (i + 1) << ". " << tests[i].name << '\n';
        if (ok) ++passed;
    }
    std::cout << "\nИТОГ: " << passed << "/" << tests.size() << " тестов пройдено\n";
    return passed == tests.size() ? 0 : 1;
}
