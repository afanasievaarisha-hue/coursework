#include "../src/extrema.hpp"

#include <functional>
#include <iostream>
#include <string>
#include <vector>

using TaskVariant::Input;
using TaskVariant::Output;

struct TestCase { std::string name; std::function<bool()> run; };

static bool valid(const std::string& json) {
    return TaskVariant::validate(TaskVariant::parse(json)).empty();
}
static bool invalid(const std::string& json) { return !valid(json); }
static std::string result(const std::string& json) {
    const auto input = TaskVariant::parse(json);
    const auto error = TaskVariant::validate(input);
    return error.empty() ? TaskVariant::to_json(TaskVariant::calculate(input)) : "ERROR";
}

int main() {
    std::vector<TestCase> tests = {
        {"Пример 1: минимум, максимум и размах", [] {
            return result(R"({"массив_чисел":[5,2,8,1,9]})") ==
                R"json(["Минимум: 1 (индекс 3)","Максимум: 9 (индекс 4)","Размах: 8"])json";
        }},
        {"Пример 2: отрицательные значения", [] {
            return result(R"({"массив_чисел":[-3,-1,-8,-5]})") ==
                R"json(["Минимум: -8 (индекс 2)","Максимум: -1 (индекс 1)","Размах: 7"])json";
        }},
        {"Один элемент", [] {
            return result(R"({"array":[42]})") ==
                R"json(["Минимум: 42 (индекс 0)","Максимум: 42 (индекс 0)","Размах: 0"])json";
        }},
        {"Все элементы равны", [] {
            return result(R"({"array":[7,7,7,7]})") ==
                R"json(["Минимум: 7 (индекс 0)","Максимум: 7 (индекс 0)","Размах: 0"])json";
        }},
        {"Массив по возрастанию", [] {
            return result(R"({"array":[-2,0,3,8]})") ==
                R"json(["Минимум: -2 (индекс 0)","Максимум: 8 (индекс 3)","Размах: 10"])json";
        }},
        {"Массив по убыванию", [] {
            return result(R"({"array":[8,3,0,-2]})") ==
                R"json(["Минимум: -2 (индекс 3)","Максимум: 8 (индекс 0)","Размах: 10"])json";
        }},
        {"Повтор минимума: первый индекс", [] {
            return result(R"({"array":[1,5,1,9]})").find("Минимум: 1 (индекс 0)") != std::string::npos;
        }},
        {"Повтор максимума: первый индекс", [] {
            return result(R"({"array":[9,1,9,2]})").find("Максимум: 9 (индекс 0)") != std::string::npos;
        }},
        {"Режим только минимум", [] {
            return result(R"({"array":[5,2,8,1,9],"search_type":"minimum_only"})") ==
                R"json(["Минимум: 1 (индекс 3)"])json";
        }},
        {"Режим только максимум", [] {
            return result(R"({"array":[5,2,8,1,9],"search_type":"maximum_only"})") ==
                R"json(["Максимум: 9 (индекс 4)"])json";
        }},
        {"Режим оба явно задан", [] {
            return result(R"({"array":[2,4],"search_type":"both"})") ==
                R"json(["Минимум: 2 (индекс 0)","Максимум: 4 (индекс 1)","Размах: 2"])json";
        }},
        {"Границы значений и максимальный размах", [] {
            return result(R"({"array":[-1000000000,1000000000]})") ==
                R"json(["Минимум: -1000000000 (индекс 0)","Максимум: 1000000000 (индекс 1)","Размах: 2000000000"])json";
        }},
        {"Максимальный размер массива 10000", [] {
            std::string json = R"({"array":[)";
            for (int i = 0; i < 10000; ++i) { if (i) json += ','; json += '1'; }
            json += "]}";
            return valid(json);
        }},
        {"Пустой массив отклоняется", [] { return invalid(R"({"array":[]})"); }},
        {"Размер 10001 отклоняется", [] {
            std::string json = R"({"array":[)";
            for (int i = 0; i < 10001; ++i) { if (i) json += ','; json += '1'; }
            json += "]}";
            return invalid(json);
        }},
        {"Значение ниже -10^9 отклоняется", [] { return invalid(R"({"array":[-1000000001]})"); }},
        {"Значение выше 10^9 отклоняется", [] { return invalid(R"({"array":[1000000001]})"); }},
        {"Недопустимый режим поиска отклоняется", [] {
            return invalid(R"({"array":[1],"search_type":"average"})");
        }},
        {"Вещественные значения отклоняются", [] { return invalid(R"({"array":[1,2.5,3]})"); }},
        {"Отсутствующее поле массива отклоняется", [] { return invalid(R"({"search_type":"both"})"); }},
        {"Некорректный JSON отклоняется", [] { return invalid(R"({"array":[1,2]")"); }},
        {"Строка вместо массива отклоняется", [] { return invalid(R"({"array":"1,2,3"})"); }}
    };

    int passed = 0;
    for (std::size_t i = 0; i < tests.size(); ++i) {
        bool ok = false;
        try { ok = tests[i].run(); } catch (...) { ok = false; }
        std::cout << (ok ? "[PASS] " : "[FAIL] ") << (i + 1) << ". " << tests[i].name << '\n';
        if (ok) ++passed;
    }
    std::cout << "\nИТОГ: " << passed << "/" << tests.size() << " тестов пройдено\n";
    return passed == static_cast<int>(tests.size()) ? 0 : 1;
}
