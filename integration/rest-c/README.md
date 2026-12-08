# Интеграция с учебным REST-сервером

Индивидуальный вариант встроен в предоставленный учебный проект mal-corp/rest-c.

- variant_mine.hpp реализует Input/Output и parse, validate, calculate, to_json в namespace TaskVariant.
- task.hpp подключает предметный модуль и регистрирует HTTP-маршруты.
- Успешные расчёты сохраняются в SQLite works.
- История фильтруется по текущему user_id и JSON-маркеру поля массива, поэтому не смешивается с демо-модулем.
- Ошибки валидации возвращаются с HTTP 400 и JSON-телом; общий обработчик не заменяет сформированный ответ.
- frontend/index.html отправляет JSON через fetch, добавляет Bearer-токен и отображает ответ.
- Автотесты варианта доступны по /api/v1.1/admin/run-tests-individual для admin/owner.

Сборка и проверки описаны в корневом README.md и workflow .github/workflows/ci.yml.
