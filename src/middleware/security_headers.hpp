#pragma once

#include <string>
#include "config/config.hpp"

namespace basma {
namespace middleware {

/**
 * Security headers for HTTP responses
 * 
 * Protects against:
 * - XSS attacks (CSP, X-XSS-Protection)
 * - Clickjacking (X-Frame-Options)
 * - MIME sniffing (X-Content-Type-Options)
 * - Information leakage (Referrer-Policy)
 * - MITM attacks (HSTS)
 */
class SecurityHeaders {
public:
    /**
     * Get Content-Security-Policy header value
     * Restrictive policy that allows only trusted sources
     */
    static std::string getCSP() {
        // Allow scripts and styles from same origin and Stripe
        return "default-src 'self'; "
               "script-src 'self' https://js.stripe.com; "
               "style-src 'self' 'unsafe-inline' https://fonts.googleapis.com; "
               "font-src 'self' https://fonts.gstatic.com; "
               "img-src 'self' data: https:; "
               "connect-src 'self' https://api.stripe.com; "
               "frame-src https://js.stripe.com; "
               "base-uri 'self'; "
               "form-action 'self'; "
               "frame-ancestors 'none'; "
               "upgrade-insecure-requests";
    }
    
    /**
     * Get Strict-Transport-Security header (HSTS)
     * Forces HTTPS for 1 year, includes subdomains
     */
    static std::string getHSTS() {
        return "max-age=31536000; includeSubDomains; preload";
    }
    
    /**
     * Get X-Frame-Options header
     * Prevents clickjacking by disallowing framing
     */
    static std::string getXFrameOptions() {
        return "DENY";
    }
    
    /**
     * Get X-Content-Type-Options header
     * Prevents MIME type sniffing
     */
    static std::string getXContentTypeOptions() {
        return "nosniff";
    }
    
    /**
     * Get X-XSS-Protection header
     * Legacy XSS protection for older browsers
     */
    static std::string getXXSSProtection() {
        return "1; mode=block";
    }
    
    /**
     * Get Referrer-Policy header
     * Controls how much referrer info is sent
     */
    static std::string getReferrerPolicy() {
        return "strict-origin-when-cross-origin";
    }
    
    /**
     * Get Permissions-Policy header
     * Restricts browser features
     */
    static std::string getPermissionsPolicy() {
        return "geolocation=(), microphone=(), camera=(), payment=(self)";
    }
    
    /**
     * Get Cache-Control header for sensitive content
     */
    static std::string getCacheControlNoStore() {
        return "no-store, no-cache, must-revalidate, proxy-revalidate";
    }
    
    /**
     * Get Cache-Control header for static assets
     */
    static std::string getCacheControlStatic() {
        return "public, max-age=31536000, immutable";
    }
    
    /**
     * Apply all security headers to a response
     * Template function to work with any response type
     */
    template<typename Response>
    static void applyAll(Response& response, bool isAPI = false) {
        response.set_header("Content-Security-Policy", getCSP());
        response.set_header("Strict-Transport-Security", getHSTS());
        response.set_header("X-Frame-Options", getXFrameOptions());
        response.set_header("X-Content-Type-Options", getXContentTypeOptions());
        response.set_header("X-XSS-Protection", getXXSSProtection());
        response.set_header("Referrer-Policy", getReferrerPolicy());
        response.set_header("Permissions-Policy", getPermissionsPolicy());
        
        if (isAPI) {
            response.set_header("Cache-Control", getCacheControlNoStore());
        }
    }
    
    /**
     * Get CORS headers for API responses
     */
    static std::string getAllowedOrigin() {
        // In production, this should be the actual frontend origin
        if (config::Config::isProductionMode()) {
            return "https://www.basma-center.com";
        }
        return "http://localhost:8443";
    }
    
    /**
     * Apply CORS headers
     */
    template<typename Response>
    static void applyCORS(Response& response) {
        response.set_header("Access-Control-Allow-Origin", getAllowedOrigin());
        response.set_header("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
        response.set_header("Access-Control-Allow-Headers", 
                           "Content-Type, Authorization, X-CSRF-Token");
        response.set_header("Access-Control-Allow-Credentials", "true");
        response.set_header("Access-Control-Max-Age", "86400");
    }
};

} // namespace middleware
} // namespace basma
