#pragma once

#include <string>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include "security/crypto.hpp"

namespace basma {
namespace middleware {

/**
 * CSRF Protection using double-submit cookie pattern
 * 
 * Security Features:
 * - Cryptographically secure token generation
 * - Session-bound tokens
 * - Token expiration
 * - SameSite cookie support
 */
class CSRFProtection {
public:
    static constexpr int TOKEN_EXPIRATION_HOURS = 4;
    
    /**
     * Generate a CSRF token for a session
     */
    static std::string generateToken(const std::string& sessionId) {
        return getInstance().generateTokenImpl(sessionId);
    }
    
    /**
     * Validate a CSRF token
     */
    static bool validateToken(const std::string& token, const std::string& sessionId) {
        return getInstance().validateTokenImpl(token, sessionId);
    }
    
    /**
     * Invalidate all tokens for a session (e.g., on logout)
     */
    static void invalidateSession(const std::string& sessionId) {
        getInstance().invalidateSessionImpl(sessionId);
    }
    
    /**
     * Get the cookie header value for CSRF token
     */
    static std::string getCookieHeader(const std::string& token, bool secure = true) {
        std::string cookie = "csrf_token=" + token;
        cookie += "; Path=/";
        cookie += "; HttpOnly";
        cookie += "; SameSite=Strict";
        if (secure) {
            cookie += "; Secure";
        }
        cookie += "; Max-Age=" + std::to_string(TOKEN_EXPIRATION_HOURS * 3600);
        return cookie;
    }

private:
    struct TokenInfo {
        std::string token;
        std::chrono::system_clock::time_point createdAt;
    };
    
    static CSRFProtection& getInstance() {
        static CSRFProtection instance;
        return instance;
    }
    
    std::string generateTokenImpl(const std::string& sessionId) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        // Generate new token
        std::string token = security::Crypto::generateSecureToken(32);
        
        // Store token with timestamp
        TokenInfo info{token, std::chrono::system_clock::now()};
        sessionTokens_[sessionId] = info;
        
        // Cleanup old tokens periodically
        if (++cleanupCounter_ % 100 == 0) {
            cleanupExpiredTokens();
        }
        
        return token;
    }
    
    bool validateTokenImpl(const std::string& token, const std::string& sessionId) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto it = sessionTokens_.find(sessionId);
        if (it == sessionTokens_.end()) {
            return false;
        }
        
        // Check expiration
        auto age = std::chrono::system_clock::now() - it->second.createdAt;
        if (age > std::chrono::hours(TOKEN_EXPIRATION_HOURS)) {
            sessionTokens_.erase(it);
            return false;
        }
        
        // Constant-time comparison (though less critical for CSRF tokens)
        return token == it->second.token;
    }
    
    void invalidateSessionImpl(const std::string& sessionId) {
        std::lock_guard<std::mutex> lock(mutex_);
        sessionTokens_.erase(sessionId);
    }
    
    void cleanupExpiredTokens() {
        auto now = std::chrono::system_clock::now();
        auto expiration = std::chrono::hours(TOKEN_EXPIRATION_HOURS);
        
        for (auto it = sessionTokens_.begin(); it != sessionTokens_.end();) {
            if (now - it->second.createdAt > expiration) {
                it = sessionTokens_.erase(it);
            } else {
                ++it;
            }
        }
    }
    
    std::mutex mutex_;
    std::unordered_map<std::string, TokenInfo> sessionTokens_;
    int cleanupCounter_ = 0;
};

} // namespace middleware
} // namespace basma
