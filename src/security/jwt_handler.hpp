#pragma once

#include <string>
#include <chrono>
#include <optional>
#include <stdexcept>
#include "config/config.hpp"
#include "security/crypto.hpp"

// JWT-CPP library (header-only)
// Using a simplified implementation for demonstration
// In production, use: https://github.com/Thalhammer/jwt-cpp

namespace basma {
namespace security {

/**
 * JWT token handling for secure authentication
 * 
 * Security Features:
 * - HMAC-SHA256 signing
 * - Configurable expiration
 * - Token refresh mechanism
 * - Claim validation
 */

struct JWTClaims {
    std::string userId;
    std::string email;
    std::string role;
    std::chrono::system_clock::time_point issuedAt;
    std::chrono::system_clock::time_point expiresAt;
};

class JWTHandler {
public:
    /**
     * Generate a JWT token for a user
     */
    static std::string generateToken(const std::string& userId, 
                                      const std::string& email,
                                      const std::string& role,
                                      int expirationHours = 0) {
        if (expirationHours == 0) {
            expirationHours = config::Config::getJWTExpirationHours();
        }
        
        auto now = std::chrono::system_clock::now();
        auto exp = now + std::chrono::hours(expirationHours);
        
        // Create header
        std::string header = base64UrlEncode(R"({"alg":"HS256","typ":"JWT"})");
        
        // Create payload
        auto nowTime = std::chrono::duration_cast<std::chrono::seconds>(
            now.time_since_epoch()).count();
        auto expTime = std::chrono::duration_cast<std::chrono::seconds>(
            exp.time_since_epoch()).count();
        
        std::string payload = "{";
        payload += "\"sub\":\"" + userId + "\",";
        payload += "\"email\":\"" + email + "\",";
        payload += "\"role\":\"" + role + "\",";
        payload += "\"iat\":" + std::to_string(nowTime) + ",";
        payload += "\"exp\":" + std::to_string(expTime);
        payload += "}";
        
        std::string encodedPayload = base64UrlEncode(payload);
        
        // Create signature
        std::string signingInput = header + "." + encodedPayload;
        std::string signature = sign(signingInput, config::Config::getJWTSecret());
        
        return header + "." + encodedPayload + "." + signature;
    }
    
    /**
     * Validate and decode a JWT token
     * Returns claims if valid, std::nullopt if invalid
     */
    static std::optional<JWTClaims> validateToken(const std::string& token) {
        try {
            // Split token into parts
            size_t firstDot = token.find('.');
            size_t secondDot = token.find('.', firstDot + 1);
            
            if (firstDot == std::string::npos || secondDot == std::string::npos) {
                return std::nullopt;
            }
            
            std::string header = token.substr(0, firstDot);
            std::string payload = token.substr(firstDot + 1, secondDot - firstDot - 1);
            std::string providedSignature = token.substr(secondDot + 1);
            
            // Verify signature
            std::string signingInput = header + "." + payload;
            std::string expectedSignature = sign(signingInput, config::Config::getJWTSecret());
            
            if (providedSignature != expectedSignature) {
                return std::nullopt; // Invalid signature
            }
            
            // Decode payload
            std::string decodedPayload = base64UrlDecode(payload);
            
            // Parse claims (simple JSON parsing)
            JWTClaims claims;
            claims.userId = extractJsonString(decodedPayload, "sub");
            claims.email = extractJsonString(decodedPayload, "email");
            claims.role = extractJsonString(decodedPayload, "role");
            
            long long iat = extractJsonNumber(decodedPayload, "iat");
            long long exp = extractJsonNumber(decodedPayload, "exp");
            
            claims.issuedAt = std::chrono::system_clock::from_time_t(iat);
            claims.expiresAt = std::chrono::system_clock::from_time_t(exp);
            
            // Check expiration
            auto now = std::chrono::system_clock::now();
            if (now >= claims.expiresAt) {
                return std::nullopt; // Token expired
            }
            
            return claims;
            
        } catch (...) {
            return std::nullopt;
        }
    }
    
    /**
     * Refresh an existing valid token
     */
    static std::optional<std::string> refreshToken(const std::string& oldToken) {
        auto claims = validateToken(oldToken);
        if (!claims) {
            return std::nullopt;
        }
        
        // Issue new token with fresh expiration
        return generateToken(claims->userId, claims->email, claims->role);
    }
    
    /**
     * Extract user ID from token without full validation
     * Use only for logging/debugging, not for authentication
     */
    static std::optional<std::string> extractUserId(const std::string& token) {
        try {
            size_t firstDot = token.find('.');
            size_t secondDot = token.find('.', firstDot + 1);
            
            if (firstDot == std::string::npos || secondDot == std::string::npos) {
                return std::nullopt;
            }
            
            std::string payload = token.substr(firstDot + 1, secondDot - firstDot - 1);
            std::string decoded = base64UrlDecode(payload);
            
            return extractJsonString(decoded, "sub");
        } catch (...) {
            return std::nullopt;
        }
    }

private:
    /**
     * HMAC-SHA256 signing
     */
    static std::string sign(const std::string& data, const std::string& secret) {
        unsigned char hash[32];
        unsigned int hashLen;
        
        HMAC(EVP_sha256(),
             secret.c_str(), static_cast<int>(secret.length()),
             reinterpret_cast<const unsigned char*>(data.c_str()), data.length(),
             hash, &hashLen);
        
        return base64UrlEncode(std::string(reinterpret_cast<char*>(hash), hashLen));
    }
    
    /**
     * Base64 URL-safe encoding
     */
    static std::string base64UrlEncode(const std::string& input) {
        static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
        
        const unsigned char* data = reinterpret_cast<const unsigned char*>(input.c_str());
        size_t length = input.length();
        
        std::string result;
        result.reserve(((length + 2) / 3) * 4);
        
        for (size_t i = 0; i < length; i += 3) {
            unsigned int n = static_cast<unsigned int>(data[i]) << 16;
            if (i + 1 < length) n |= static_cast<unsigned int>(data[i + 1]) << 8;
            if (i + 2 < length) n |= static_cast<unsigned int>(data[i + 2]);
            
            result += chars[(n >> 18) & 0x3F];
            result += chars[(n >> 12) & 0x3F];
            if (i + 1 < length) result += chars[(n >> 6) & 0x3F];
            if (i + 2 < length) result += chars[n & 0x3F];
        }
        
        return result;
    }
    
    /**
     * Base64 URL-safe decoding
     */
    static std::string base64UrlDecode(const std::string& input) {
        static const int decode[] = {
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,
            52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
            -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
            15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,63,
            -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
            41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1
        };
        
        std::string result;
        unsigned int buffer = 0;
        int bits = 0;
        
        for (char c : input) {
            int val = (c >= 0 && c < 128) ? decode[static_cast<unsigned char>(c)] : -1;
            if (val == -1) continue;
            
            buffer = (buffer << 6) | val;
            bits += 6;
            
            if (bits >= 8) {
                bits -= 8;
                result += static_cast<char>((buffer >> bits) & 0xFF);
            }
        }
        
        return result;
    }
    
    /**
     * Simple JSON string extraction
     */
    static std::string extractJsonString(const std::string& json, const std::string& key) {
        std::string searchKey = "\"" + key + "\":\"";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) return "";
        
        pos += searchKey.length();
        size_t endPos = json.find('"', pos);
        if (endPos == std::string::npos) return "";
        
        return json.substr(pos, endPos - pos);
    }
    
    /**
     * Simple JSON number extraction
     */
    static long long extractJsonNumber(const std::string& json, const std::string& key) {
        std::string searchKey = "\"" + key + "\":";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) return 0;
        
        pos += searchKey.length();
        size_t endPos = pos;
        while (endPos < json.length() && (std::isdigit(json[endPos]) || json[endPos] == '-')) {
            ++endPos;
        }
        
        return std::stoll(json.substr(pos, endPos - pos));
    }
};

} // namespace security
} // namespace basma
