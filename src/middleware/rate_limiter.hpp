#pragma once

#include <string>
#include <unordered_map>
#include <chrono>
#include <mutex>
#include <deque>
#include "config/config.hpp"

namespace basma {
namespace middleware {

/**
 * Rate limiter to prevent brute-force attacks and DoS
 * 
 * Security Features:
 * - Sliding window rate limiting
 * - Per-endpoint rate limits
 * - IP-based tracking
 * - Configurable thresholds
 */
class RateLimiter {
public:
    struct RateLimitConfig {
        int maxRequests;
        std::chrono::seconds windowSize;
    };
    
    /**
     * Check if a request should be allowed
     * Returns true if within rate limits
     */
    static bool checkLimit(const std::string& clientIP, 
                           const std::string& endpoint = "default") {
        return getInstance().checkLimitImpl(clientIP, endpoint);
    }
    
    /**
     * Record a request
     */
    static void recordRequest(const std::string& clientIP,
                              const std::string& endpoint = "default") {
        getInstance().recordRequestImpl(clientIP, endpoint);
    }
    
    /**
     * Get remaining requests for a client
     */
    static int getRemainingRequests(const std::string& clientIP,
                                     const std::string& endpoint = "default") {
        return getInstance().getRemainingRequestsImpl(clientIP, endpoint);
    }
    
    /**
     * Get time until limit resets
     */
    static std::chrono::seconds getTimeUntilReset(const std::string& clientIP,
                                                   const std::string& endpoint = "default") {
        return getInstance().getTimeUntilResetImpl(clientIP, endpoint);
    }
    
    /**
     * Configure rate limit for an endpoint
     */
    static void configureEndpoint(const std::string& endpoint,
                                   int maxRequests,
                                   std::chrono::seconds windowSize) {
        getInstance().configureEndpointImpl(endpoint, maxRequests, windowSize);
    }
    
    /**
     * Clear all rate limit data (for testing)
     */
    static void reset() {
        getInstance().resetImpl();
    }

private:
    // Singleton pattern
    static RateLimiter& getInstance() {
        static RateLimiter instance;
        return instance;
    }
    
    RateLimiter() {
        // Default configurations
        endpointConfigs_["default"] = {
            config::Config::getRateLimitRequestsPerMinute(),
            std::chrono::seconds(60)
        };
        
        endpointConfigs_["login"] = {
            config::Config::getLoginRateLimitPerMinute(),
            std::chrono::seconds(60)
        };
        
        endpointConfigs_["register"] = {5, std::chrono::seconds(60)};
        endpointConfigs_["forgot-password"] = {3, std::chrono::seconds(300)};
        endpointConfigs_["payment"] = {10, std::chrono::seconds(60)};
    }
    
    bool checkLimitImpl(const std::string& clientIP, const std::string& endpoint) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto config = getConfig(endpoint);
        std::string key = clientIP + ":" + endpoint;
        
        cleanOldRequests(key, config.windowSize);
        
        auto it = requestHistory_.find(key);
        if (it == requestHistory_.end()) {
            return true;
        }
        
        return static_cast<int>(it->second.size()) < config.maxRequests;
    }
    
    void recordRequestImpl(const std::string& clientIP, const std::string& endpoint) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        std::string key = clientIP + ":" + endpoint;
        requestHistory_[key].push_back(std::chrono::steady_clock::now());
    }
    
    int getRemainingRequestsImpl(const std::string& clientIP, const std::string& endpoint) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto config = getConfig(endpoint);
        std::string key = clientIP + ":" + endpoint;
        
        cleanOldRequests(key, config.windowSize);
        
        auto it = requestHistory_.find(key);
        if (it == requestHistory_.end()) {
            return config.maxRequests;
        }
        
        int used = static_cast<int>(it->second.size());
        return std::max(0, config.maxRequests - used);
    }
    
    std::chrono::seconds getTimeUntilResetImpl(const std::string& clientIP, 
                                                const std::string& endpoint) {
        std::lock_guard<std::mutex> lock(mutex_);
        
        auto config = getConfig(endpoint);
        std::string key = clientIP + ":" + endpoint;
        
        auto it = requestHistory_.find(key);
        if (it == requestHistory_.end() || it->second.empty()) {
            return std::chrono::seconds(0);
        }
        
        auto oldestRequest = it->second.front();
        auto windowEnd = oldestRequest + config.windowSize;
        auto now = std::chrono::steady_clock::now();
        
        if (now >= windowEnd) {
            return std::chrono::seconds(0);
        }
        
        return std::chrono::duration_cast<std::chrono::seconds>(windowEnd - now);
    }
    
    void configureEndpointImpl(const std::string& endpoint,
                                int maxRequests,
                                std::chrono::seconds windowSize) {
        std::lock_guard<std::mutex> lock(mutex_);
        endpointConfigs_[endpoint] = {maxRequests, windowSize};
    }
    
    void resetImpl() {
        std::lock_guard<std::mutex> lock(mutex_);
        requestHistory_.clear();
    }
    
    RateLimitConfig getConfig(const std::string& endpoint) {
        auto it = endpointConfigs_.find(endpoint);
        if (it != endpointConfigs_.end()) {
            return it->second;
        }
        return endpointConfigs_["default"];
    }
    
    void cleanOldRequests(const std::string& key, std::chrono::seconds windowSize) {
        auto it = requestHistory_.find(key);
        if (it == requestHistory_.end()) return;
        
        auto cutoff = std::chrono::steady_clock::now() - windowSize;
        
        while (!it->second.empty() && it->second.front() < cutoff) {
            it->second.pop_front();
        }
        
        if (it->second.empty()) {
            requestHistory_.erase(it);
        }
    }
    
    std::mutex mutex_;
    std::unordered_map<std::string, std::deque<std::chrono::steady_clock::time_point>> requestHistory_;
    std::unordered_map<std::string, RateLimitConfig> endpointConfigs_;
};

} // namespace middleware
} // namespace basma
