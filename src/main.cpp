/**
 * Basma Center Sohag - Secure Booking Platform
 * 
 * Main server entry point
 * سنتر د بسمة جميل سوهاج للعلاج الطبيعي والسمنة
 */

#include <iostream>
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
        
        // Health check endpoint
        CROW_ROUTE(app, "/health")([]{
            crow::response res;
            res.code = 200;
            res.body = R"({"status": "healthy", "service": "basma-center"})";
            return res;
        });
        
        // Root endpoint
        CROW_ROUTE(app, "/")([]{
            crow::response res;
            res.code = 200;
            res.set_header("Content-Type", "text/html");
            res.body = R"(
                <html>
                <head><title>Basma Center Server</title></head>
                <body style="font-family: sans-serif; text-align: center; padding: 50px;">
                    <h1>Basma Center Booking Platform</h1>
                    <p>Server is running successfully.</p>
                    <p><a href="/api">View API Info</a> | <a href="/health">Health Check</a></p>
                </body>
                </html>
            )";
            return res;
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
        
        // Setup all routes
        std::cout << "[*] Setting up API routes...\n";
        basma::routes::AuthRoutes::setup(app);
        basma::routes::UserRoutes::setup(app);
        basma::routes::BookingRoutes::setup(app);
        basma::routes::PaymentRoutes::setup(app);
        basma::routes::AdminRoutes::setup(app);
        std::cout << "[+] Routes configured\n";
        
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
