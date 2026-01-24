#pragma once

// Disable unsafe function warnings on Windows
#define _CRT_SECURE_NO_WARNINGS

#include <string>
#include <cstdlib>
#include <fstream>
#include <stdexcept>

namespace basma {
namespace config {

/**
 * Configuration management for Basma Center Booking System
 * 
 * Security: All sensitive values loaded from environment variables,
 * never hardcoded or stored in version control.
 */
class Config {
public:
    // Server Configuration
    static int getServerPort() {
        return getEnvInt("SERVER_PORT", 8443);
    }
    
    static std::string getTLSCertPath() {
        // Optional in development, required in production
        if (isProductionMode()) {
            return getEnvRequired("TLS_CERT_PATH");
        }
        return getEnv("TLS_CERT_PATH", "");
    }
    
    static std::string getTLSKeyPath() {
        // Optional in development, required in production
        if (isProductionMode()) {
            return getEnvRequired("TLS_KEY_PATH");
        }
        return getEnv("TLS_KEY_PATH", "");
    }
    
    static bool useHTTPS() {
        std::string certPath = getTLSCertPath();
        std::string keyPath = getTLSKeyPath();
        return !certPath.empty() && !keyPath.empty();
    }
    
    // Database Configuration
    static std::string getMongoDBUri() {
        return getEnvRequired("MONGODB_URI");
    }
    
    static std::string getDatabaseName() {
        return getEnv("DATABASE_NAME", "basma_center");
    }
    
    // JWT Configuration
    static std::string getJWTSecret() {
        auto secret = getEnvRequired("JWT_SECRET");
        if (secret.length() < 32) {
            throw std::runtime_error("JWT_SECRET must be at least 32 characters");
        }
        return secret;
    }
    
    static int getJWTExpirationHours() {
        return getEnvInt("JWT_EXPIRATION_HOURS", 24);
    }
    
    // Stripe Configuration
    static std::string getStripeSecretKey() {
        return getEnvRequired("STRIPE_SECRET_KEY");
    }
    
    static std::string getStripeWebhookSecret() {
        return getEnvRequired("STRIPE_WEBHOOK_SECRET");
    }
    
    static std::string getStripePublishableKey() {
        return getEnvRequired("STRIPE_PUBLISHABLE_KEY");
    }
    
    // Encryption
    static std::string getEncryptionKey() {
        auto key = getEnvRequired("ENCRYPTION_KEY");
        if (key.length() != 32) { // 256 bits for AES-256
            throw std::runtime_error("ENCRYPTION_KEY must be exactly 32 characters");
        }
        return key;
    }
    
    // Rate Limiting
    static int getRateLimitRequestsPerMinute() {
        return getEnvInt("RATE_LIMIT_RPM", 100);
    }
    
    static int getLoginRateLimitPerMinute() {
        return getEnvInt("LOGIN_RATE_LIMIT", 5);
    }
    
    // Security Settings
    static int getAccountLockoutThreshold() {
        return getEnvInt("ACCOUNT_LOCKOUT_THRESHOLD", 5);
    }
    
    static int getAccountLockoutDurationMinutes() {
        return getEnvInt("ACCOUNT_LOCKOUT_DURATION", 15);
    }
    
    static bool isProductionMode() {
        return getEnv("NODE_ENV", "development") == "production";
    }
    
    // Business Configuration
    static std::string getCenterName() {
        return getEnv("CENTER_NAME", "سنتر د بسمة جميل سوهاج - Basma Center Sohag");
    }
    
    static std::string getCenterPhone() {
        return getEnv("CENTER_PHONE", "+20 100 633 6148");
    }
    
    static std::string getCenterAddress() {
        return getEnv("CENTER_ADDRESS", "El Kashif Street, behind El Hilal Hospital, Sohag, Egypt");
    }

private:
    static std::string getEnv(const std::string& key, const std::string& defaultValue = "") {
        const char* value = std::getenv(key.c_str());
        return value ? std::string(value) : defaultValue;
    }
    
    static std::string getEnvRequired(const std::string& key) {
        const char* value = std::getenv(key.c_str());
        if (!value || std::string(value).empty()) {
            throw std::runtime_error("Required environment variable not set: " + key);
        }
        return std::string(value);
    }
    
    static int getEnvInt(const std::string& key, int defaultValue) {
        const char* value = std::getenv(key.c_str());
        if (!value) return defaultValue;
        try {
            return std::stoi(value);
        } catch (...) {
            return defaultValue;
        }
    }
};

} // namespace config
} // namespace basma
