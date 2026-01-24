#pragma once

#include <crow.h>
#include "models/user.hpp"
#include "security/input_validator.hpp"
#include "middleware/auth_middleware.hpp"
#include "middleware/security_headers.hpp"
#include "middleware/csrf_protection.hpp"

namespace basma {
namespace routes {

/**
 * User profile routes
 * 
 * Endpoints:
 * - GET /api/users/profile - Get current user profile
 * - PUT /api/users/profile - Update profile
 * - PUT /api/users/password - Change password
 */
class UserRoutes {
public:
    static void setup(crow::SimpleApp& app) {
        // Get user profile
        CROW_ROUTE(app, "/api/users/profile").methods("GET"_method)
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            auto user = models::UserRepository::findById(claims->userId);
            if (!user) {
                res.code = 404;
                res.body = R"({"error": "User not found"})";
                return res;
            }
            
            res.code = 200;
            res.body = user->toJson();
            
            return res;
        });
        
        // Update user profile
        CROW_ROUTE(app, "/api/users/profile").methods("PUT"_method)
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Verify CSRF token
            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!::basma::middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
                res.code = 403;
                res.body = R"({"error": "Invalid CSRF token"})";
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                auto user = models::UserRepository::findById(claims->userId);
                if (!user) {
                    res.code = 404;
                    res.body = R"({"error": "User not found"})";
                    return res;
                }
                
                // Update allowed fields
                if (body.has("fullName")) {
                    std::string fullName = body["fullName"].s();
                    if (!security::InputValidator::isValidFullName(fullName)) {
                        res.code = 400;
                        res.body = R"({"error": "Invalid name"})";
                        return res;
                    }
                    user->fullName = security::InputValidator::sanitizeString(fullName);
                }
                
                if (body.has("phone")) {
                    std::string phone = body["phone"].s();
                    if (!phone.empty() && !security::InputValidator::isValidPhone(phone)) {
                        res.code = 400;
                        res.body = R"({"error": "Invalid phone number"})";
                        return res;
                    }
                    user->phone = phone;
                }
                
                if (!models::UserRepository::update(claims->userId, *user)) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to update profile"})";
                    return res;
                }
                
                res.code = 200;
                res.body = R"({"message": "Profile updated", "user": )" + user->toJson() + "}";
                
            } catch (const std::exception&) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // Change password
        CROW_ROUTE(app, "/api/users/password").methods("PUT"_method)
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Verify CSRF token
            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!::basma::middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
                res.code = 403;
                res.body = R"({"error": "Invalid CSRF token"})";
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                std::string currentPassword = body["currentPassword"].s();
                std::string newPassword = body["newPassword"].s();
                
                auto user = models::UserRepository::findById(claims->userId);
                if (!user) {
                    res.code = 404;
                    res.body = R"({"error": "User not found"})";
                    return res;
                }
                
                // Verify current password
                if (!security::Crypto::verifyPassword(currentPassword, user->passwordHash)) {
                    res.code = 401;
                    res.body = R"({"error": "Current password is incorrect"})";
                    return res;
                }
                
                // Validate new password
                if (!security::InputValidator::isValidPassword(newPassword)) {
                    std::string feedback = security::InputValidator::getPasswordFeedback(newPassword);
                    res.code = 400;
                    res.body = R"({"error": ")" + feedback + R"("})";
                    return res;
                }
                
                // Update password
                using bsoncxx::builder::basic::kvp;
                using bsoncxx::builder::basic::make_document;
                
                std::string newHash = security::Crypto::hashPassword(newPassword);
                if (!models::UserRepository::updateFields(claims->userId, 
                    make_document(kvp("passwordHash", newHash)))) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to update password"})";
                    return res;
                }
                
                res.code = 200;
                res.body = R"({"message": "Password updated successfully"})";
                
            } catch (const std::exception&) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
    }
};

} // namespace routes
} // namespace basma
