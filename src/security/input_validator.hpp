#pragma once

#include <string>
#include <regex>
#include <algorithm>
#include <cctype>
#include <unordered_set>

namespace basma {
namespace security {

/**
 * Input validation and sanitization utilities
 * 
 * Security Features:
 * - Email validation with RFC 5322 compliance
 * - Strong password policy enforcement
 * - MongoDB ObjectId validation
 * - HTML/JavaScript sanitization to prevent XSS
 * - NoSQL injection prevention
 */
class InputValidator {
public:
    /**
     * Validate email format
     * Uses a reasonable regex that covers most valid emails
     */
    static bool isValidEmail(const std::string& email) {
        if (email.empty() || email.length() > 254) {
            return false;
        }
        
        // RFC 5322 compliant email regex (simplified but practical)
        static const std::regex emailRegex(
            R"(^[a-zA-Z0-9.!#$%&'*+/=?^_`{|}~-]+@[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?(?:\.[a-zA-Z0-9](?:[a-zA-Z0-9-]{0,61}[a-zA-Z0-9])?)*$)"
        );
        
        return std::regex_match(email, emailRegex);
    }
    
    /**
     * Validate password strength
     * Requirements:
     * - Minimum 8 characters
     * - At least one uppercase letter
     * - At least one lowercase letter
     * - At least one digit
     * - At least one special character
     */
    static bool isValidPassword(const std::string& password) {
        if (password.length() < 8 || password.length() > 128) {
            return false;
        }
        
        bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;
        
        for (char c : password) {
            if (std::isupper(c)) hasUpper = true;
            else if (std::islower(c)) hasLower = true;
            else if (std::isdigit(c)) hasDigit = true;
            else if (std::ispunct(c) || c == ' ') hasSpecial = true;
        }
        
        return hasUpper && hasLower && hasDigit && hasSpecial;
    }
    
    /**
     * Get password strength feedback
     */
    static std::string getPasswordFeedback(const std::string& password) {
        if (password.length() < 8) {
            return "Password must be at least 8 characters long";
        }
        
        bool hasUpper = false, hasLower = false, hasDigit = false, hasSpecial = false;
        
        for (char c : password) {
            if (std::isupper(c)) hasUpper = true;
            else if (std::islower(c)) hasLower = true;
            else if (std::isdigit(c)) hasDigit = true;
            else if (std::ispunct(c) || c == ' ') hasSpecial = true;
        }
        
        if (!hasUpper) return "Password must contain at least one uppercase letter";
        if (!hasLower) return "Password must contain at least one lowercase letter";
        if (!hasDigit) return "Password must contain at least one digit";
        if (!hasSpecial) return "Password must contain at least one special character";
        
        return "";
    }
    
    /**
     * Validate MongoDB ObjectId format (24 hex characters)
     */
    static bool isValidMongoId(const std::string& id) {
        if (id.length() != 24) {
            return false;
        }
        
        return std::all_of(id.begin(), id.end(), [](char c) {
            return std::isxdigit(static_cast<unsigned char>(c));
        });
    }
    
    /**
     * Validate phone number (Egyptian format)
     * Accepts: +20XXXXXXXXXX, 01XXXXXXXXX, etc.
     */
    static bool isValidPhone(const std::string& phone) {
        if (phone.empty() || phone.length() > 20) {
            return false;
        }
        
        // Remove spaces and dashes
        std::string cleaned;
        for (char c : phone) {
            if (c != ' ' && c != '-') {
                cleaned += c;
            }
        }
        
        // Egyptian phone number patterns
        static const std::regex phoneRegex(
            R"(^(\+20|0020|20)?[0-9]{10,11}$)"
        );
        
        return std::regex_match(cleaned, phoneRegex);
    }
    
    /**
     * Sanitize string for safe display (prevent XSS)
     * Escapes HTML special characters
     */
    static std::string escapeHTML(const std::string& input) {
        std::string result;
        result.reserve(input.length() * 1.2); // Reserve some extra space
        
        for (char c : input) {
            switch (c) {
                case '&':  result += "&amp;";  break;
                case '<':  result += "&lt;";   break;
                case '>':  result += "&gt;";   break;
                case '"':  result += "&quot;"; break;
                case '\'': result += "&#39;";  break;
                default:   result += c;        break;
            }
        }
        
        return result;
    }
    
    /**
     * Sanitize string for use in JSON
     */
    static std::string escapeJSON(const std::string& input) {
        std::string result;
        result.reserve(input.length() * 1.2);
        
        for (char c : input) {
            switch (c) {
                case '\\': result += "\\\\"; break;
                case '"':  result += "\\\""; break;
                case '\n': result += "\\n";  break;
                case '\r': result += "\\r";  break;
                case '\t': result += "\\t";  break;
                case '\b': result += "\\b";  break;
                case '\f': result += "\\f";  break;
                default:
                    if (static_cast<unsigned char>(c) < 0x20) {
                        // Control characters
                        char buf[7];
                        snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                        result += buf;
                    } else {
                        result += c;
                    }
                    break;
            }
        }
        
        return result;
    }
    
    /**
     * Sanitize user input - general purpose
     * - Trims whitespace
     * - Removes control characters
     * - Limits length
     */
    static std::string sanitizeString(const std::string& input, size_t maxLength = 1000) {
        std::string result;
        result.reserve(std::min(input.length(), maxLength));
        
        // Remove leading whitespace
        size_t start = 0;
        while (start < input.length() && std::isspace(input[start])) {
            ++start;
        }
        
        // Remove trailing whitespace
        size_t end = input.length();
        while (end > start && std::isspace(input[end - 1])) {
            --end;
        }
        
        for (size_t i = start; i < end && result.length() < maxLength; ++i) {
            unsigned char c = input[i];
            // Allow printable characters and common whitespace
            if (c >= 0x20 || c == '\t' || c == '\n' || c == '\r') {
                result += static_cast<char>(c);
            }
        }
        
        return result;
    }
    
    /**
     * Validate and sanitize service type for bookings
     */
    static bool isValidServiceType(const std::string& serviceType) {
        static const std::unordered_set<std::string> validServices = {
            "physical_therapy",
            "weight_management",
            "nutrition_consultation",
            "rehabilitation",
            "diet_plan",
            "follow_up",
            "test_service"
        };
        
        return validServices.find(serviceType) != validServices.end();
    }
    
    /**
     * Validate booking status
     */
    static bool isValidBookingStatus(const std::string& status) {
        static const std::unordered_set<std::string> validStatuses = {
            "pending",
            "confirmed",
            "completed",
            "cancelled"
        };
        
        return validStatuses.find(status) != validStatuses.end();
    }
    
    /**
     * Validate date format (ISO 8601)
     */
    static bool isValidDateFormat(const std::string& date) {
        // Format: YYYY-MM-DDTHH:MM:SS or YYYY-MM-DD
        static const std::regex dateRegex(
            R"(^\d{4}-(?:0[1-9]|1[0-2])-(?:0[1-9]|[12]\d|3[01])(?:T(?:[01]\d|2[0-3]):[0-5]\d:[0-5]\d(?:\.\d+)?(?:Z|[+-](?:[01]\d|2[0-3]):[0-5]\d)?)?$)"
        );
        
        return std::regex_match(date, dateRegex);
    }
    
    /**
     * Check for potential NoSQL injection patterns
     * Returns true if the input looks safe
     */
    static bool isSafeForNoSQL(const std::string& input) {
        // Check for MongoDB operators that could be used for injection
        static const std::vector<std::string> dangerousPatterns = {
            "$where",
            "$gt",
            "$gte",
            "$lt",
            "$lte",
            "$ne",
            "$in",
            "$nin",
            "$or",
            "$and",
            "$not",
            "$nor",
            "$exists",
            "$type",
            "$expr",
            "$regex"
        };
        
        std::string lower = input;
        std::transform(lower.begin(), lower.end(), lower.begin(), ::tolower);
        
        for (const auto& pattern : dangerousPatterns) {
            if (lower.find(pattern) != std::string::npos) {
                return false;
            }
        }
        
        return true;
    }
    
    /**
     * Validate user role
     */
    static bool isValidRole(const std::string& role) {
        static const std::unordered_set<std::string> validRoles = {
            "user",
            "receptionist",
            "admin"
        };
        
        return validRoles.find(role) != validRoles.end();
    }
    
    /**
     * Validate full name
     */
    static bool isValidFullName(const std::string& name) {
        if (name.empty() || name.length() > 100) {
            return false;
        }
        
        // Allow letters, spaces, and common name characters
        // Including Arabic characters (Unicode range)
        for (unsigned char c : name) {
            // ASCII letters, spaces, hyphens, apostrophes, or high-byte (UTF-8)
            if (!std::isalpha(c) && c != ' ' && c != '-' && c != '\'' && c < 0x80) {
                return false;
            }
        }
        
        return true;
    }
};

} // namespace security
} // namespace basma
