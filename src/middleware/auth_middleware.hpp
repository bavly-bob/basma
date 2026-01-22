#pragma once

#include <string>
#include <optional>
#include "security/jwt_handler.hpp"
#include "models/user.hpp"

namespace basma {
namespace middleware {

/**
 * Authentication middleware for protecting routes
 * 
 * Security Features:
 * - JWT token validation
 * - Role-based access control
 * - Request context population
 */
class AuthMiddleware {
public:
    /**
     * Extract and validate JWT from request
     * Returns user claims if valid, nullopt otherwise
     */
    template<typename Request>
    static std::optional<security::JWTClaims> validateRequest(const Request& req) {
        // Get Authorization header
        std::string authHeader = req.get_header_value("Authorization");
        
        if (authHeader.empty()) {
            return std::nullopt;
        }
        
        // Check for Bearer token format
        const std::string prefix = "Bearer ";
        if (authHeader.length() <= prefix.length() ||
            authHeader.substr(0, prefix.length()) != prefix) {
            return std::nullopt;
        }
        
        std::string token = authHeader.substr(prefix.length());
        
        return security::JWTHandler::validateToken(token);
    }
    
    /**
     * Check if user has required role
     */
    static bool hasRole(const security::JWTClaims& claims, const std::string& requiredRole) {
        if (requiredRole == "user") {
            return true; // All authenticated users have at least "user" role
        }
        
        if (requiredRole == "receptionist") {
            return claims.role == "receptionist" || claims.role == "admin";
        }
        
        if (requiredRole == "admin") {
            return claims.role == "admin";
        }
        
        return false;
    }
    
    /**
     * Check if user has any of the required roles
     */
    static bool hasAnyRole(const security::JWTClaims& claims, 
                           const std::vector<std::string>& roles) {
        for (const auto& role : roles) {
            if (hasRole(claims, role)) {
                return true;
            }
        }
        return false;
    }
    
    /**
     * Create a standard unauthorized response
     */
    static std::string unauthorizedResponse() {
        return R"({"error": "Unauthorized", "message": "Authentication required"})";
    }
    
    /**
     * Create a forbidden response
     */
    static std::string forbiddenResponse() {
        return R"({"error": "Forbidden", "message": "Insufficient permissions"})";
    }
};

} // namespace middleware
} // namespace basma
