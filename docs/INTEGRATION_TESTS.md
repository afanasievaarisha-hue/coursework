# Проверка интеграции

Интеграционные проверки выполняются workflow GitHub Actions на каждый push и pull request в ветку main.

Проверки последнего успешного запуска (run 48124317663):
- сборка C++ REST-сервера и тестовой цели CMake;
- CTest: 23 из 23 модульных тестов;
- GET /health;
- вход пользователя user1 и администратора admin1;
- отсутствие токена на закрытом маршруте: HTTP 401;
- роль user при вызове административного endpoint: HTTP 403;
- POST /works/calc-individual во всех трёх режимах с проверкой полного JSON-ответа;
- GET /works/history-individual и фильтрация истории текущего пользователя;
- GET /admin/run-tests-individual: total_tests=23, passed=23, failed=0;
- пустой массив: HTTP 400 и JSON-поле error.

Результат workflow: success.
Ссылка: https://github.com/afanasievaarisha-hue/coursework/actions/runs/48124317663
