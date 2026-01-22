#pragma once

#include <crow.h>
#include <chrono>
#include "models/user.hpp"
#include "security/crypto.hpp"
#include "security/jwt_handler.hpp"
#include "security/input_validator.hpp"
#include "middleware/rate_limiter.hpp"
#include "middleware/csrf_protection.hpp"
#include "middleware/security_headers.hpp"
#include "config/config.hpp"

namespace basma {
namespace routes {

/**
 * Authentication routes for Basma Center
 * 
 * Endpoints:
 * - POST /api/auth/register - User registration
 * - POST /api/auth/login - User login
 * - POST /api/auth/logout - Logout
 * - POST /api/auth/refresh - Refresh token
 */
class AuthRoutes {
public:
    static void setup(crow::SimpleApp& app) {
        // User Registration
        CROW_ROUTE(app, "/api/auth/register").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            std::string clientIP = req.get_header_value("X-Forwarded-For");
            if (clientIP.empty()) clientIP = "unknown";
            
            // Rate limiting
            if (!middleware::RateLimiter::checkLimit(clientIP, "register")) {
                res.code = 429;
                res.body = R"({"error": "Too many requests", "message": "Please try again later"})";
                return res;
            }
            middleware::RateLimiter::recordRequest(clientIP, "register");
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                // Extract and validate fields
                std::string email = body["email"].s();
                std::string password = body["password"].s();
                std::string fullName = body["fullName"].s();
                std::string phone = body["phone"].s();
                
                // Validate email
                if (!security::InputValidator::isValidEmail(email)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid email format"})";
                    return res;
                }
                
                // Validate password
                if (!security::InputValidator::isValidPassword(password)) {
                    std::string feedback = security::InputValidator::getPasswordFeedback(password);
                    res.code = 400;
                    res.body = R"({"error": ")" + feedback + R"("})";
                    return res;
                }
                
                // Validate full name
                if (!security::InputValidator::isValidFullName(fullName)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid name"})";
                    return res;
                }
                
                // Validate phone (optional but must be valid if provided)
                if (!phone.empty() && !security::InputValidator::isValidPhone(phone)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid phone number"})";
                    return res;
                }
                
                // Check if NoSQL injection attempt
                if (!security::InputValidator::isSafeForNoSQL(email) ||
                    !security::InputValidator::isSafeForNoSQL(fullName)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid characters in input"})";
                    return res;
                }
                
                // Check if email already exists
                if (models::UserRepository::emailExists(email)) {
                    res.code = 409;
                    res.body = R"({"error": "Email already registered"})";
                    return res;
                }
                
                // Create user
                models::User user;
                user.email = email;
                user.passwordHash = security::Crypto::hashPassword(password);
                user.fullName = security::InputValidator::sanitizeString(fullName);
                user.phone = phone;
                user.role = "user";
                user.createdAt = std::chrono::system_clock::now();
                user.lastLogin = std::chrono::system_clock::time_point{};
                user.failedLoginAttempts = 0;
                user.isLocked = false;
                
                auto userId = models::UserRepository::create(user);
                
                if (!userId) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to create user"})";
                    return res;
                }
                
                // Generate JWT token
                std::string token = security::JWTHandler::generateToken(
                    *userId, email, "user");
                
                // Generate CSRF token
                std::string csrfToken = middleware::CSRFProtection::generateToken(*userId);
                
                res.code = 201;
                res.set_header("Set-Cookie", middleware::CSRFProtection::getCookieHeader(
                    csrfToken, config::Config::isProductionMode()));
                
                res.body = R"({"message": "Registration successful", "token": ")" + token + 
                           R"(", "userId": ")" + *userId + R"("})";
                
            } catch (const std::exception& e) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // User Login
        CROW_ROUTE(app, "/api/auth/login").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            std::string clientIP = req.get_header_value("X-Forwarded-For");
            if (clientIP.empty()) clientIP = "unknown";
            
            // Strict rate limiting for login
            if (!middleware::RateLimiter::checkLimit(clientIP, "login")) {
                auto retryAfter = middleware::RateLimiter::getTimeUntilReset(clientIP, "login");
                res.code = 429;
                res.set_header("Retry-After", std::to_string(retryAfter.count()));
                res.body = R"({"error": "Too many login attempts", "retryAfter": )" + 
                           std::to_string(retryAfter.count()) + "}";
                return res;
            }
            middleware::RateLimiter::recordRequest(clientIP, "login");
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                std::string email = body["email"].s();
                std::string password = body["password"].s();
                
                // Validate email format first
                if (!security::InputValidator::isValidEmail(email)) {
                    res.code = 401;
                    res.body = R"({"error": "Invalid credentials"})";
                    return res;
                }
                
                // Find user
                auto userOpt = models::UserRepository::findByEmail(email);
                
                if (!userOpt) {
                    // Don't reveal that email doesn't exist
                    res.code = 401;
                    res.body = R"({"error": "Invalid credentials"})";
                    return res;
                }
                
                auto& user = *userOpt;
                
                // Check if account is locked
                if (user.isLocked) {
                    auto now = std::chrono::system_clock::now();
                    if (now < user.lockedUntil) {
                        auto remaining = std::chrono::duration_cast<std::chrono::minutes>(
                            user.lockedUntil - now).count();
                        res.code = 423;
                        res.body = R"({"error": "Account locked", "unlockIn": )" + 
                                   std::to_string(remaining) + R"( })";
                        return res;
                    } else {
                        // Unlock account
                        models::UserRepository::unlockAccount(user.id);
                    }
                }
                
                // Verify password
                if (!security::Crypto::verifyPassword(password, user.passwordHash)) {
                    // Increment failed attempts
                    models::UserRepository::incrementFailedAttempts(user.id);
                    
                    // Check if should lock
                    int threshold = config::Config::getAccountLockoutThreshold();
                    if (user.failedLoginAttempts + 1 >= threshold) {
                        int lockDuration = config::Config::getAccountLockoutDurationMinutes();
                        models::UserRepository::lockAccount(user.id, lockDuration);
                    }
                    
                    res.code = 401;
                    res.body = R"({"error": "Invalid credentials"})";
                    return res;
                }
                
                // Successful login - reset failed attempts
                models::UserRepository::resetFailedAttempts(user.id);
                
                // Update last login
                using bsoncxx::builder::basic::kvp;
                using bsoncxx::builder::basic::make_document;
                auto now = std::chrono::system_clock::now();
                auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                    now.time_since_epoch()).count();
                models::UserRepository::updateFields(user.id, make_document(
                    kvp("lastLogin", bsoncxx::types::b_date{std::chrono::milliseconds{nowMs}})
                ));
                
                // Generate tokens
                std::string token = security::JWTHandler::generateToken(
                    user.id, user.email, user.role);
                std::string csrfToken = middleware::CSRFProtection::generateToken(user.id);
                
                res.code = 200;
                res.set_header("Set-Cookie", middleware::CSRFProtection::getCookieHeader(
                    csrfToken, config::Config::isProductionMode()));
                
                res.body = R"({"message": "Login successful", "token": ")" + token + 
                           R"(", "user": )" + user.toJson() + "}";
                
            } catch (const std::exception& e) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // Logout
        CROW_ROUTE(app, "/api/auth/logout").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            // Invalidate CSRF token
            auto authHeader = req.get_header_value("Authorization");
            if (!authHeader.empty() && authHeader.length() > 7) {
                auto claims = security::JWTHandler::validateToken(authHeader.substr(7));
                if (claims) {
                    middleware::CSRFProtection::invalidateSession(claims->userId);
                }
            }
            
            // Clear cookie
            res.set_header("Set-Cookie", 
                "csrf_token=; Path=/; HttpOnly; SameSite=Strict; Max-Age=0");
            
            res.code = 200;
            res.body = R"({"message": "Logout successful"})";
            
            return res;
        });
        
        // Refresh Token
        CROW_ROUTE(app, "/api/auth/refresh").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto authHeader = req.get_header_value("Authorization");
            if (authHeader.empty() || authHeader.length() <= 7) {
                res.code = 401;
                res.body = R"({"error": "No token provided"})";
                return res;
            }
            
            std::string oldToken = authHeader.substr(7);
            auto newToken = security::JWTHandler::refreshToken(oldToken);
            
            if (!newToken) {
                res.code = 401;
                res.body = R"({"error": "Invalid or expired token"})";
                return res;
            }
            
            res.code = 200;
            res.body = R"({"token": ")" + *newToken + R"("})";
            
            return res;
        });
    }
};

} // namespace routes
} // namespace basma
