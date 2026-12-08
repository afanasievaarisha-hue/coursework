# Курсовая работа: алгоритм поиска экстремальных значений в числовых массивах

Реализация индивидуального задания № 42 по дисциплине «Программирование» для группы УИБО-02-25. Решение встроено в учебный проект mal-corp/rest-c, а не запускается как отдельный демонстрационный калькулятор.

## Реализованный функционал
- разбор JSON: массив_чисел и необязательный тип_поиска;
- режимы оба (по умолчанию), только_минимум, только_максимум;
- проверка длины массива (1–10000) и значений (-10^9 … 10^9);
- линейный поиск минимума/максимума и индексов первых вхождений;
- вычисление размаха max - min в режиме «оба»;
- сохранение расчётов в SQLite works и личная история по варианту;
- 23 модульных автотеста и endpoint административного запуска;
- пресеты в frontend/index.html;
- сохранение JSON-тела ошибки в middleware HTTP-сервера.

## Структура
- src/modules/individual/variant_mine.hpp — Input/Output, parse, validate, calculate, to_json;
- src/modules/individual/task.hpp — REST-маршруты расчёта, истории и автотестов;
- frontend/index.html — браузерный клиент с fetch и Bearer-токеном;
- tests/test_variant.cpp — 23 модульные проверки;
- CMakeLists.txt — сборка сервера и тестов;
- docs/ — блок-схема и схема потоков данных.

## Сборка
Требуются C++17, CMake 3.16+, SQLite 3; httplib.h включён в проект.

Linux:

    sudo apt update
    sudo apt install -y build-essential cmake libsqlite3-dev
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --parallel
    ctest --test-dir build --output-on-failure
    ./build/rest_server

После запуска откройте frontend/index.html. Вход user1/user1 подходит для расчётов; admin1/admin1 — для запуска автотестов.

## HTTP-маршруты индивидуального варианта
- POST /api/v1.1/works/calc-individual — расчёт, нужен Bearer-токен;
- GET /api/v1.1/works/history-individual?limit=10 — личная история, нужен Bearer-токен;
- GET /api/v1.1/admin/run-tests-individual — 23 автотеста, только admin или owner.

Пример запроса:

    curl -X POST http://localhost:8080/api/v1.1/works/calc-individual \
      -H "Authorization: Bearer <TOKEN>" \
      -H "Content-Type: application/json" \
      -d '{"массив_чисел":[5,2,8,1,9],"тип_поиска":"оба"}'

Успешный ответ:

    ["Минимум: 1 (индекс 3)","Максимум: 9 (индекс 4)","Размах: 8"]

Ошибка валидации возвращает HTTP 400 и JSON {"error":"..."}. Middleware не заменяет сформированное маршрутом тело ошибки.

Алгоритм выполняет один проход: время O(n), дополнительная память O(1), не считая входного массива и структуры результата. Индексы нумеруются с нуля, как в контрольных примерах.
