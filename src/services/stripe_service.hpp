#pragma once

#include <string>
#include <optional>
#include <curl/curl.h>
#include "config/config.hpp"
#include "security/crypto.hpp"

namespace basma {
namespace services {

/**
 * Stripe payment service integration
 * 
 * Security Features:
 * - Server-side API calls only
 * - Webhook signature verification
 * - No card data handling (PCI DSS compliant)
 * - HTTPS-only communication
 */

struct PaymentIntentResult {
    std::string id;
    std::string clientSecret;
    std::string status;
    bool success;
    std::string error;
};

struct WebhookEvent {
    std::string type;
    std::string paymentIntentId;
    std::string status;
    double amount;
    bool valid;
};

class StripeService {
public:
    /**
     * Create a PaymentIntent
     * Amount in smallest currency unit (e.g., cents for USD, piasters for EGP)
     */
    static PaymentIntentResult createPaymentIntent(double amount, 
                                                    const std::string& currency = "egp",
                                                    const std::string& customerId = "",
                                                    const std::string& description = "") {
        PaymentIntentResult result;
        result.success = false;
        
        try {
            CURL* curl = curl_easy_init();
            if (!curl) {
                result.error = "Failed to initialize CURL";
                return result;
            }
            
            // Convert amount to smallest unit (EGP -> piasters)
            int amountInSmallest = static_cast<int>(amount * 100);
            
            // Build POST data
            std::string postData = "amount=" + std::to_string(amountInSmallest);
            postData += "&currency=" + currency;
            postData += "&automatic_payment_methods[enabled]=true";
            
            if (!customerId.empty()) {
                postData += "&customer=" + urlEncode(customerId);
            }
            
            if (!description.empty()) {
                postData += "&description=" + urlEncode(description);
            }
            
            // Metadata for tracking
            postData += "&metadata[center]=basma_center_sohag";
            
            std::string response;
            
            struct curl_slist* headers = nullptr;
            headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");
            
            std::string secretKey = config::Config::getStripeSecretKey();
            
            curl_easy_setopt(curl, CURLOPT_URL, "https://api.stripe.com/v1/payment_intents");
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_USERPWD, (secretKey + ":").c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYHOST, 2L);
            
            CURLcode res = curl_easy_perform(curl);
            
            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
            
            if (res != CURLE_OK) {
                result.error = "CURL error: " + std::string(curl_easy_strerror(res));
                return result;
            }
            
            // Parse response
            result.id = extractJsonString(response, "id");
            result.clientSecret = extractJsonString(response, "client_secret");
            result.status = extractJsonString(response, "status");
            
            if (!result.id.empty() && !result.clientSecret.empty()) {
                result.success = true;
            } else {
                result.error = extractJsonString(response, "message");
                if (result.error.empty()) {
                    result.error = "Unknown error from Stripe";
                }
            }
            
        } catch (const std::exception& e) {
            result.error = e.what();
        }
        
        return result;
    }
    
    /**
     * Retrieve PaymentIntent status
     */
    static std::string getPaymentIntentStatus(const std::string& paymentIntentId) {
        try {
            CURL* curl = curl_easy_init();
            if (!curl) return "";
            
            std::string url = "https://api.stripe.com/v1/payment_intents/" + paymentIntentId;
            std::string response;
            std::string secretKey = config::Config::getStripeSecretKey();
            
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_USERPWD, (secretKey + ":").c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
            
            CURLcode res = curl_easy_perform(curl);
            curl_easy_cleanup(curl);
            
            if (res != CURLE_OK) return "";
            
            return extractJsonString(response, "status");
            
        } catch (...) {
            return "";
        }
    }
    
    /**
     * Verify webhook signature and parse event
     * This is CRITICAL for security - prevents payment fraud
     */
    static WebhookEvent verifyAndParseWebhook(const std::string& payload,
                                               const std::string& signatureHeader) {
        WebhookEvent event;
        event.valid = false;
        
        try {
            // Parse signature header
            // Format: t=timestamp,v1=signature
            std::string timestamp;
            std::string signature;
            
            size_t tPos = signatureHeader.find("t=");
            size_t v1Pos = signatureHeader.find("v1=");
            
            if (tPos == std::string::npos || v1Pos == std::string::npos) {
                return event;
            }
            
            size_t tEnd = signatureHeader.find(',', tPos);
            timestamp = signatureHeader.substr(tPos + 2, tEnd - tPos - 2);
            
            size_t v1End = signatureHeader.find(',', v1Pos);
            if (v1End == std::string::npos) {
                signature = signatureHeader.substr(v1Pos + 3);
            } else {
                signature = signatureHeader.substr(v1Pos + 3, v1End - v1Pos - 3);
            }
            
            // Verify signature
            std::string signedPayload = timestamp + "." + payload;
            std::string webhookSecret = config::Config::getStripeWebhookSecret();
            
            // Compute expected signature using HMAC-SHA256
            unsigned char hash[32];
            unsigned int hashLen;
            HMAC(EVP_sha256(),
                 webhookSecret.c_str(), webhookSecret.length(),
                 reinterpret_cast<const unsigned char*>(signedPayload.c_str()),
                 signedPayload.length(),
                 hash, &hashLen);
            
            std::string expectedSignature = bytesToHex(hash, hashLen);
            
            // Constant-time comparison
            if (!constantTimeCompare(signature, expectedSignature)) {
                return event; // Invalid signature
            }
            
            // Verify timestamp (prevent replay attacks)
            // Reject if older than 5 minutes
            long long ts = std::stoll(timestamp);
            auto now = std::chrono::system_clock::now();
            auto eventTime = std::chrono::system_clock::from_time_t(ts);
            
            if (now - eventTime > std::chrono::minutes(5)) {
                return event; // Too old
            }
            
            // Parse event
            event.type = extractJsonString(payload, "type");
            
            // Extract payment intent from data.object
            size_t dataPos = payload.find("\"data\"");
            if (dataPos != std::string::npos) {
                std::string dataSection = payload.substr(dataPos);
                event.paymentIntentId = extractJsonString(dataSection, "id");
                event.status = extractJsonString(dataSection, "status");
                
                // Extract amount
                size_t amountPos = dataSection.find("\"amount\":");
                if (amountPos != std::string::npos) {
                    size_t start = amountPos + 9;
                    size_t end = start;
                    while (end < dataSection.length() && std::isdigit(dataSection[end])) {
                        ++end;
                    }
                    event.amount = std::stod(dataSection.substr(start, end - start)) / 100.0;
                }
            }
            
            event.valid = true;
            
        } catch (...) {
            event.valid = false;
        }
        
        return event;
    }
    
    /**
     * Create a refund
     */
    static bool createRefund(const std::string& paymentIntentId, 
                             double amount = 0) {
        try {
            CURL* curl = curl_easy_init();
            if (!curl) return false;
            
            std::string postData = "payment_intent=" + paymentIntentId;
            if (amount > 0) {
                int amountInSmallest = static_cast<int>(amount * 100);
                postData += "&amount=" + std::to_string(amountInSmallest);
            }
            
            std::string response;
            std::string secretKey = config::Config::getStripeSecretKey();
            
            struct curl_slist* headers = nullptr;
            headers = curl_slist_append(headers, "Content-Type: application/x-www-form-urlencoded");
            
            curl_easy_setopt(curl, CURLOPT_URL, "https://api.stripe.com/v1/refunds");
            curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
            curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
            curl_easy_setopt(curl, CURLOPT_USERPWD, (secretKey + ":").c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, writeCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
            curl_easy_setopt(curl, CURLOPT_SSL_VERIFYPEER, 1L);
            
            CURLcode res = curl_easy_perform(curl);
            
            curl_slist_free_all(headers);
            curl_easy_cleanup(curl);
            
            if (res != CURLE_OK) return false;
            
            std::string status = extractJsonString(response, "status");
            return status == "succeeded" || status == "pending";
            
        } catch (...) {
            return false;
        }
    }

private:
    static size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
        ((std::string*)userp)->append((char*)contents, size * nmemb);
        return size * nmemb;
    }
    
    static std::string urlEncode(const std::string& value) {
        CURL* curl = curl_easy_init();
        if (!curl) return value;
        
        char* encoded = curl_easy_escape(curl, value.c_str(), value.length());
        std::string result(encoded);
        curl_free(encoded);
        curl_easy_cleanup(curl);
        
        return result;
    }
    
    static std::string extractJsonString(const std::string& json, const std::string& key) {
        std::string searchKey = "\"" + key + "\"";
        size_t pos = json.find(searchKey);
        if (pos == std::string::npos) return "";
        
        pos += searchKey.length();
        
        // Skip whitespace and colon
        while (pos < json.length() && (json[pos] == ' ' || json[pos] == ':')) {
            ++pos;
        }
        
        if (pos >= json.length()) return "";
        
        if (json[pos] == '"') {
            // String value
            ++pos;
            size_t endPos = json.find('"', pos);
            if (endPos == std::string::npos) return "";
            return json.substr(pos, endPos - pos);
        }
        
        return "";
    }
    
    static std::string bytesToHex(const unsigned char* data, size_t length) {
        static const char hex[] = "0123456789abcdef";
        std::string result;
        result.reserve(length * 2);
        for (size_t i = 0; i < length; ++i) {
            result += hex[(data[i] >> 4) & 0x0F];
            result += hex[data[i] & 0x0F];
        }
        return result;
    }
    
    static bool constantTimeCompare(const std::string& a, const std::string& b) {
        if (a.length() != b.length()) return false;
        
        unsigned char result = 0;
        for (size_t i = 0; i < a.length(); ++i) {
            result |= a[i] ^ b[i];
        }
        return result == 0;
    }
};

} // namespace services
} // namespace basma
