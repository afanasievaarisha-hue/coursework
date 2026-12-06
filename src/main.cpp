#include "extrema.hpp"

#include <iostream>
#include <iterator>
#include <string>

int main() {
    const std::string request((std::istreambuf_iterator<char>(std::cin)),
                              std::istreambuf_iterator<char>());
    if (request.empty()) {
        std::cerr << "Передайте JSON-объект во входной поток. Пример: "
                     "{\"массив_чисел\":[5,2,8,1,9],\"тип_поиска\":\"оба\"}\n";
        return 2;
    }

    const TaskVariant::Input input = TaskVariant::parse(request);
    const std::string error = TaskVariant::validate(input);
    if (!error.empty()) {
        std::cout << "{\"error\":\"" << TaskVariant::detail::escape_json(error) << "\"}\n";
        return 1;
    }

    const TaskVariant::Output output = TaskVariant::calculate(input);
    std::cout << TaskVariant::to_json(output) << '\n';
    return 0;
}
