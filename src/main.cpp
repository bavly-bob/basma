/**
 * Basma Center Sohag - Secure Booking Platform
 *
 * Main server entry point
 * سنتر د بسمة جميل سوهاج للعلاج الطبيعي والسمنة
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <map>
#include <crow.h>

#include "config/config.hpp"
#include "database/db_connection.hpp"
#include "routes/auth_routes.hpp"
#include "routes/user_routes.hpp"
#include "routes/booking_routes.hpp"
#include "routes/payment_routes.hpp"
#include "routes/admin_routes.hpp"
#include "middleware/security_headers.hpp"

namespace fs = std::filesystem;

/* ============================================================
   STATIC FILE HELPERS
   ============================================================ */

fs::path getStaticDir() {
    fs::path base = fs::path(__FILE__).parent_path();

    fs::path candidates[] = {
        base / "../build/public",
        base / "../public"
    };

    for (const auto& dir : candidates) {
        if (fs::exists(dir) && fs::exists(dir / "index.html")) {
            return fs::canonical(dir);
        }
    }

    throw std::runtime_error("Static public directory not found");
}

std::string getContentType(const std::string& path) {
    static const std::map<std::string, std::string> types = {
        {".html", "text/html; charset=utf-8"},
        {".css",  "text/css; charset=utf-8"},
        {".js",   "application/javascript; charset=utf-8"},
        {".json", "application/json; charset=utf-8"},
        {".png",  "image/png"},
        {".jpg",  "image/jpeg"},
        {".jpeg", "image/jpeg"},
        {".svg",  "image/svg+xml"},
        {".ico",  "image/x-icon"},
        {".woff", "font/woff"},
        {".woff2","font/woff2"},
        {".ttf",  "font/ttf"},
        {".eot",  "application/vnd.ms-fontobject"}
    };

    size_t dot = path.find_last_of('.');
    if (dot != std::string::npos) {
        auto it = types.find(path.substr(dot));
        if (it != types.end())
            return it->second;
    }

    return "application/octet-stream";
}

crow::response serveStaticFile(const fs::path& staticDir,
                               const std::string& relPath) {
    crow::response res;
    fs::path fullPath = staticDir / relPath;

    if (!fs::exists(fullPath) || !fs::is_regular_file(fullPath)) {
        res.code = 404;
        return res;
    }

    fs::path canon = fs::canonical(fullPath);
    if (canon.string().find(staticDir.string()) != 0) {
        res.code = 403;
        return res;
    }

    std::ifstream file(canon, std::ios::binary);
    std::ostringstream buffer;
    buffer << file.rdbuf();

    res.code = 200;
    res.body = buffer.str();
    res.set_header("Content-Type", getContentType(relPath));
    res.set_header("Cache-Control", "public, max-age=86400");

    ::basma::middleware::SecurityHeaders::applyAll(res);

    return res;
}

/* ============================================================
   MAIN
   ============================================================ */

int main() {
    try {
        std::cout << "==============================================\n";
        std::cout << "  Basma Center Sohag - Booking Platform\n";
        std::cout << "  سنتر د بسمة جميل سوهاج\n";
        std::cout << "==============================================\n\n";

        std::cout << "[*] Initializing database...\n";
        basma::database::DatabaseConnection::initialize();
        basma::database::DatabaseConnection::createIndexes();
        std::cout << "[+] Database connected\n";

        // Create Admin User if missing
        {
            std::string adminEmail = "bavlypeter84@gmail.com";
            auto existingAdmin = basma::models::UserRepository::findByEmail(adminEmail);
            if (!existingAdmin) {
                std::cout << "[*] Creating admin user...\n";
                basma::models::User admin;
                admin.email = adminEmail;
                admin.fullName = "admin";
                admin.role = "admin";
                admin.passwordHash = basma::security::Crypto::hashPassword("basma_123A@");
                admin.createdAt = std::chrono::system_clock::now();
                admin.isLocked = false;
                admin.failedLoginAttempts = 0;
                
                if (basma::models::UserRepository::create(admin)) {
                    std::cout << "[+] Admin user created successfully\n";
                } else {
                    std::cerr << "[-] Failed to create admin user\n";
                }
            } else {
                std::cout << "[+] Admin user already exists\n";
            }
        }

        crow::SimpleApp app;

        fs::path staticDir = getStaticDir();
        std::cout << "[*] Static directory: " << staticDir << "\n";

        /* ---------------- HEALTH ---------------- */

        CROW_ROUTE(app, "/health")([]{
            crow::response res;
            res.code = 200;
            res.body = R"({"status":"healthy"})";
            return res;
        });

        /* ---------------- API ---------------- */

        CROW_ROUTE(app, "/api/<path>").methods("OPTIONS"_method)
        ([](const std::string&) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyCORS(res);
            res.code = 200;
            return res;
        });

        basma::routes::AuthRoutes::setup(app);
        basma::routes::UserRoutes::setup(app);
        basma::routes::BookingRoutes::setup(app);
        basma::routes::PaymentRoutes::setup(app);
        basma::routes::AdminRoutes::setup(app);

        /* ---------------- FRONTEND ---------------- */

        CROW_ROUTE(app, "/")
        ([&staticDir] {
            return serveStaticFile(staticDir, "index.html");
        });

        CROW_ROUTE(app, "/<path>")
        ([&staticDir](const crow::request&, std::string path) {
            if (path.rfind("api", 0) == 0)
                return crow::response(404);

            return serveStaticFile(staticDir, path);
        });

        /* ---------------- SERVER ---------------- */

        int port = basma::config::Config::getServerPort();
        bool https = basma::config::Config::useHTTPS();

        std::cout << "[*] Starting server on port " << port << "\n";

        if (https) {
            std::string cert = basma::config::Config::getTLSCertPath();
            std::string key  = basma::config::Config::getTLSKeyPath();

            app.port(port)
               .ssl_file(cert, key)
               .multithreaded()
               .run();
        } else {
            app.port(port)
               .multithreaded()
               .run();
        }

    } catch (const std::exception& e) {
        std::cerr << "[FATAL] " << e.what() << "\n";
        return 1;
    }

    basma::database::DatabaseConnection::shutdown();
    return 0;
}
