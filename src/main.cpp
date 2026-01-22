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
#include <vector>
#include <algorithm>
#include <crow.h>
#include "config/config.hpp"
#include "database/db_connection.hpp"
#include "routes/auth_routes.hpp"
#include "routes/user_routes.hpp"
#include "routes/booking_routes.hpp"
#include "routes/payment_routes.hpp"
#include "routes/admin_routes.hpp"
#include "middleware/security_headers.hpp"

int main() {
    try {
        std::cout << "==============================================\n";
        std::cout << "  Basma Center Sohag - Booking Platform\n";
        std::cout << "  سنتر د بسمة جميل سوهاج\n";
        std::cout << "==============================================\n\n";
        
        // Initialize database
        std::cout << "[*] Initializing database connection...\n";
        basma::database::DatabaseConnection::initialize();
        basma::database::DatabaseConnection::createIndexes();
        std::cout << "[+] Database connected successfully\n";
        
        // Create Crow app
        crow::SimpleApp app;
        
        // Helper function to get static file path
        auto getStaticPath = []() -> std::string {
            // Try multiple possible paths for the public directory
            // run.ps1 sets working directory to project root, so check relative to that
            std::vector<std::string> possiblePaths = {
                "public",                    // Project root (when run via run.ps1)
                "build/public",               // CMake copies public to build/public
                "../public",                 // If running from build/Release directly
                "../../public",               // If running from build/Release subdir
                "../build/public"            // Alternative build location
            };
            
            for (const auto& path : possiblePaths) {
                if (std::filesystem::exists(path) && std::filesystem::is_directory(path)) {
                    // Verify it has index.html
                    std::string indexPath = path + "/index.html";
                    if (std::filesystem::exists(indexPath)) {
                        return path;
                    }
                }
            }
            return "public"; // Default fallback
        };
        
        std::string staticDir = getStaticPath();
        std::cout << "[*] Static files directory: " << staticDir << "\n";
        
        // Helper function to serve static files
        auto serveStaticFile = [&staticDir](const std::string& filePath, const std::string& contentType) -> crow::response {
            crow::response res;
            std::string fullPath = staticDir + filePath;
            
            // Check if file exists first
            if (!std::filesystem::exists(fullPath) || !std::filesystem::is_regular_file(fullPath)) {
                res.code = 404;
                res.body = "Not Found";
                return res;
            }
            
            // Security: prevent directory traversal
            try {
                std::filesystem::path requestedPath = std::filesystem::canonical(fullPath);
                std::filesystem::path basePath = std::filesystem::canonical(staticDir);
                
                std::string requestedStr = requestedPath.string();
                std::string baseStr = basePath.string();
                
                // Normalize paths for comparison (handle Windows vs Unix)
                std::replace(requestedStr.begin(), requestedStr.end(), '\\', '/');
                std::replace(baseStr.begin(), baseStr.end(), '\\', '/');
                
                if (requestedStr.find(baseStr) != 0) {
                    res.code = 403;
                    res.body = "Forbidden";
                    return res;
                }
            } catch (const std::exception& e) {
                res.code = 500;
                res.body = "Internal Server Error";
                return res;
            }
            
            std::ifstream file(fullPath, std::ios::binary);
            if (!file.is_open()) {
                res.code = 500;
                res.body = "Internal Server Error";
                return res;
            }
            
            std::stringstream buffer;
            buffer << file.rdbuf();
            res.code = 200;
            res.set_header("Content-Type", contentType);
            res.body = buffer.str();
            return res;
        };
        
        // Health check endpoint
        CROW_ROUTE(app, "/health")([]{
            crow::response res;
            res.code = 200;
            res.body = R"({"status": "healthy", "service": "basma-center"})";
            return res;
        });
        
        // Root endpoint - serve index.html
        CROW_ROUTE(app, "/")([&serveStaticFile]{
            return serveStaticFile("/index.html", "text/html; charset=utf-8");
        });
        
        // API info endpoint
        CROW_ROUTE(app, "/api")([]{
            crow::response res;
            basma::middleware::SecurityHeaders::applyAll(res, true);
            res.code = 200;
            res.body = R"({
                "name": "Basma Center Sohag API",
                "version": "1.0.0",
                "description": "Health & Wellness Booking Platform",
                "contact": {
                    "name": "Dr. Basma Gameel",
                    "phone": "+20 100 633 6148",
                    "address": "El Kashif Street, Sohag, Egypt"
                }
            })";
            return res;
        });
        
        // Setup all API routes first (so they take precedence)
        std::cout << "[*] Setting up API routes...\n";
        basma::routes::AuthRoutes::setup(app);
        basma::routes::UserRoutes::setup(app);
        basma::routes::BookingRoutes::setup(app);
        basma::routes::PaymentRoutes::setup(app);
        basma::routes::AdminRoutes::setup(app);
        std::cout << "[+] Routes configured\n";
        
        // Static file routes (after API routes to avoid conflicts)
        // Helper to determine content type
        auto getContentType = [](const std::string& path) -> std::string {
            std::map<std::string, std::string> contentTypes = {
                {".html", "text/html; charset=utf-8"},
                {".css", "text/css; charset=utf-8"},
                {".js", "application/javascript; charset=utf-8"},
                {".json", "application/json; charset=utf-8"},
                {".png", "image/png"},
                {".jpg", "image/jpeg"},
                {".jpeg", "image/jpeg"},
                {".gif", "image/gif"},
                {".svg", "image/svg+xml"},
                {".ico", "image/x-icon"},
                {".woff", "font/woff"},
                {".woff2", "font/woff2"},
                {".ttf", "font/ttf"},
                {".eot", "application/vnd.ms-fontobject"}
            };
            
            size_t dotPos = path.find_last_of('.');
            if (dotPos != std::string::npos) {
                std::string ext = path.substr(dotPos);
                auto it = contentTypes.find(ext);
                if (it != contentTypes.end()) {
                    return it->second;
                }
            }
            return "text/plain";
        };
        
        // Single segment (e.g., /login.html, /dashboard.html)
        CROW_ROUTE(app, "/<string>")([&serveStaticFile, &getContentType](const std::string& path){
            // Skip API paths
            if (path == "api") {
                crow::response res;
                res.code = 404;
                res.body = "Not Found";
                return res;
            }
            
            std::string contentType = getContentType(path);
            if (contentType == "text/plain" && path.find('.') == std::string::npos) {
                contentType = "text/html; charset=utf-8";
            }
            
            return serveStaticFile("/" + path, contentType);
        });
        
        // Two segments (e.g., /css/styles.css, /js/api.js, /admin/index.html)
        // Note: /admin/index.html will be handled as path="admin", file="index.html"
        CROW_ROUTE(app, "/<path>/<string>")([&serveStaticFile, &getContentType](const std::string& dir, const std::string& file){
            // Skip API paths
            if (dir == "api") {
                crow::response res;
                res.code = 404;
                res.body = "Not Found";
                return res;
            }
            
            std::string fullPath = "/" + dir + "/" + file;
            std::string contentType = getContentType(file);
            
            return serveStaticFile(fullPath, contentType);
        });
        
        // Configure server
        int port = basma::config::Config::getServerPort();
        
        std::cout << "\n[*] Starting server on port " << port << "...\n";
        std::cout << "[+] Server running at http://localhost:" << port << "\n\n";
        
        // Run server
        // Note: For HTTPS, configure SSL in production
        app.port(port)
           .multithreaded()
           .run();
        
    } catch (const std::exception& e) {
        std::cerr << "[!] Fatal error: " << e.what() << std::endl;
        return 1;
    }
    
    // Cleanup
    basma::database::DatabaseConnection::shutdown();
    
    return 0;
}
