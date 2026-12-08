#include "src/lib/httplib.h"
#include "src/json.hpp"
#include "src/crypto.hpp"
#include "src/database.hpp"
#include "src/routes/auth.hpp"
#include "src/routes/public.hpp"
#include "src/modules/example/stats.hpp"
#include "src/modules/individual/task.hpp"
#include <exception>
#include <iostream>

int main() {
    if (!load_sqlite_dll()) { std::cerr << "[FATAL] SQLite loader failed\n"; return 1; }
    if (!init_database()) { std::cerr << "[FATAL] Database init failed\n"; return 1; }
    sqlite3_exec(db, "DELETE FROM sessions;", nullptr, nullptr, nullptr);

    httplib::Server svr;
    svr.set_payload_max_length(1024 * 1024);
    svr.set_logger([](const httplib::Request& req, const httplib::Response& res) {
        std::cout << "[" << req.method << "] " << req.path << " -> " << res.status << std::endl;
    });

    // Preserve route-specific JSON error bodies (e.g. validation errors with HTTP 400).
    svr.set_error_handler([](const httplib::Request& req, httplib::Response& res) {
        if (!res.body.empty()) return;
        JObj o; o.int_("status", res.status); o.str("error", "Request failed"); o.str("path", req.path);
        res.set_content(o.str(), "application/json; charset=utf-8");
    });
    svr.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr ep) {
        std::string detail = "unknown";
        try { std::rethrow_exception(ep); }
        catch (const std::exception& e) { detail = e.what(); }
        catch (...) {}
        JObj o; o.str("error", "Internal error"); o.str("detail", detail);
        res.status = 500; res.set_content(o.str(), "application/json; charset=utf-8");
    });
    svr.set_pre_routing_handler([](const httplib::Request&, httplib::Response& res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Methods", "GET,POST,PUT,DELETE,OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Authorization,Content-Type");
        return httplib::Server::HandlerResponse::Unhandled;
    });
    svr.Options(R"(.*)", [](const httplib::Request&, httplib::Response& res) { res.status = 204; });
    svr.Get("/health", [](const httplib::Request&, httplib::Response& res) {
        JObj o; o.str("status", "ok"); res.set_content(o.str(), "application/json");
    });

    Auth::init_routes(svr);
    Public::init_routes(svr);
    Example::init_routes(svr);
    Individual::init_routes(svr);

    std::cout << "REST server running on http://localhost:8080\n";
    svr.listen("0.0.0.0", 8080);
    sqlite3_close(db);
    return 0;
}
