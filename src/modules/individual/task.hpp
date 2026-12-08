#pragma once
// HTTP-обвязка варианта 42; предметная логика находится в variant_mine.hpp.
#include <algorithm>
#include <string>
#include <vector>
#include "../../lib/httplib.h"
#include "../../database.hpp"
#include "../../json.hpp"
#include "../../routes/auth.hpp"
#include "variant_mine.hpp"

namespace Individual {
using namespace std;
using namespace httplib;

struct TestCase { string group; string name; bool ok; };

inline vector<TestCase> run_variant_tests() {
    using namespace TaskVariant;
    auto valid_body = [](const string& b) { return validate(parse(b)).empty(); };
    auto invalid_body = [&](const string& b) { return !valid_body(b); };
    auto result = [](const string& b) {
        Input in = parse(b);
        string error = validate(in);
        return error.empty() ? to_json(calculate(in)) : string("ERROR");
    };
    auto exact = [&](const string& b, const string& expected) { return result(b) == expected; };
    auto make_array = [](size_t count) {
        string b = "{\"массив_чисел\":[";
        for (size_t i=0;i<count;++i) { if(i) b+=','; b+='1'; }
        return b + "]}";
    };
    return {
        {"correct","Example 1",exact(R"({"массив_чисел":[5,2,8,1,9]})",R"json(["Минимум: 1 (индекс 3)","Максимум: 9 (индекс 4)","Размах: 8"])json")},
        {"correct","Example 2",exact(R"({"массив_чисел":[-3,-1,-8,-5]})",R"json(["Минимум: -8 (индекс 2)","Максимум: -1 (индекс 1)","Размах: 7"])json")},
        {"correct","Single element",exact(R"({"массив_чисел":[42]})",R"json(["Минимум: 42 (индекс 0)","Максимум: 42 (индекс 0)","Размах: 0"])json")},
        {"correct","Ascending array",exact(R"({"массив_чисел":[-2,0,3,7]})",R"json(["Минимум: -2 (индекс 0)","Максимум: 7 (индекс 3)","Размах: 9"])json")},
        {"correct","Descending array",exact(R"({"массив_чисел":[7,3,0,-2]})",R"json(["Минимум: -2 (индекс 3)","Максимум: 7 (индекс 0)","Размах: 9"])json")},
        {"correct","Equal values first indices",exact(R"({"массив_чисел":[6,6,6,6]})",R"json(["Минимум: 6 (индекс 0)","Максимум: 6 (индекс 0)","Размах: 0"])json")},
        {"correct","Repeated minimum first index",result(R"({"массив_чисел":[1,4,1,8]})").find("Минимум: 1 (индекс 0)")!=string::npos},
        {"correct","Repeated maximum first index",result(R"({"массив_чисел":[9,1,9,2]})").find("Максимум: 9 (индекс 0)")!=string::npos},
        {"correct","Minimum-only",exact(R"({"массив_чисел":[5,2,8,1,9],"тип_поиска":"только_минимум"})",R"json(["Минимум: 1 (индекс 3)"])json")},
        {"correct","Maximum-only",exact(R"({"массив_чисел":[5,2,8,1,9],"тип_поиска":"только_максимум"})",R"json(["Максимум: 9 (индекс 4)"])json")},
        {"correct","Both mode explicitly",valid_body(R"({"массив_чисел":[1,2],"тип_поиска":"оба"})") && result(R"({"массив_чисел":[1,2],"тип_поиска":"оба"})").find("Размах: 1")!=string::npos},
        {"boundary","Full numeric limits",result(R"({"массив_чисел":[-1000000000,1000000000]})").find("Размах: 2000000000")!=string::npos},
        {"boundary","Array size 10000",valid_body(make_array(10000))},
        {"boundary","Minimum value accepted",valid_body(R"({"массив_чисел":[-1000000000]})")},
        {"boundary","Maximum value accepted",valid_body(R"({"массив_чисел":[1000000000]})")},
        {"invalid","Empty array",invalid_body(R"({"массив_чисел":[]})")},
        {"invalid","Array size 10001",invalid_body(make_array(10001))},
        {"invalid","Below minimum value",invalid_body(R"({"массив_чисел":[-1000000001]})")},
        {"invalid","Above maximum value",invalid_body(R"({"массив_чисел":[1000000001]})")},
        {"invalid","Unknown mode",invalid_body(R"({"массив_чисел":[1,2],"тип_поиска":"среднее"})")},
        {"invalid","Floating-point element",invalid_body(R"({"массив_чисел":[1,2.5,3]})")},
        {"incomplete","Missing array field",invalid_body(R"({"тип_поиска":"оба"})")},
        {"incomplete","Malformed JSON",invalid_body("{массив_чисел:[1,2]")}
    };
}

inline void init_routes(Server& svr) {
    svr.Post("/api/v1.1/works/calc-individual", [](const Request& req, Response& res) {
        string role, name;
        const int uid = Auth::auth(req, role, name);
        if (!uid) { res.status = 401; return; }
        const auto input = TaskVariant::parse(req.body);
        const string error = TaskVariant::validate(input);
        if (!error.empty()) {
            write_log("VALIDATION", "calc-individual by " + name + ": " + error);
            JObj response; response.str("error", error);
            res.status = 400;
            res.set_content(response.str(), "application/json; charset=utf-8");
            return;
        }
        const auto output = TaskVariant::calculate(input);
        const string result = TaskVariant::to_json(output);
        if (!db_run("INSERT INTO works (user_id,datetime,input_json,result_json) VALUES (?,?,?,?);",
                    {to_string(uid), now_iso(), req.body, result})) {
            JObj response; response.str("error", "Не удалось сохранить результат расчёта");
            res.status = 500;
            res.set_content(response.str(), "application/json; charset=utf-8");
            return;
        }
        res.set_content(result, "application/json; charset=utf-8");
    });

    svr.Get("/api/v1.1/works/history-individual", [](const Request& req, Response& res) {
        string role, name;
        const int uid = Auth::auth(req, role, name);
        if (!uid) { res.status = 401; return; }
        int limit = MAX_HISTORY_LIMIT;
        if (req.has_param("limit")) {
            try { limit = max(1, min(stoi(req.get_param_value("limit")), MAX_HISTORY_LIMIT)); }
            catch (...) { limit = MAX_HISTORY_LIMIT; }
        }
        const string marker = "%\"массив_чисел\"%";
        JArr history;
        for (const auto& row : db_all(
            "SELECT id,datetime,input_json,result_json FROM works WHERE user_id=? AND input_json LIKE ? ORDER BY id DESC LIMIT ?;",
            {to_string(uid), marker, to_string(limit)})) {
            JObj item;
            item.int_("id", stoll(row[0])); item.str("datetime", row[1]);
            item.raw("input", row[2]); item.raw("result", row[3]);
            history.add(item.str());
        }
        res.set_content(history.str(), "application/json; charset=utf-8");
    });

    svr.Get("/api/v1.1/admin/run-tests-individual", [](const Request& req, Response& res) {
        string role, name;
        if (!Auth::auth(req, role, name)) { res.status = 401; return; }
        if (!Auth::admin(role)) { res.status = 403; return; }
        const auto tests = run_variant_tests();
        int passed = 0;
        JArr cases;
        for (size_t i=0;i<tests.size();++i) {
            if (tests[i].ok) ++passed;
            JObj item;
            item.int_("tc_id", static_cast<long long>(i+1));
            item.str("group", tests[i].group);
            item.str("name", tests[i].name);
            item.str("status", tests[i].ok ? "PASSED" : "FAILED");
            cases.add(item.str());
        }
        JObj report;
        report.str("module", "Вариант 42: поиск экстремальных значений в числовых массивах");
        report.str("status", passed == static_cast<int>(tests.size()) ? "success" : "failed");
        report.int_("total_tests", static_cast<long long>(tests.size()));
        report.int_("passed", passed);
        report.int_("failed", static_cast<long long>(tests.size())-passed);
        report.raw("test_cases", cases.str());
        res.set_content(report.str(), "application/json; charset=utf-8");
    });
}
}
