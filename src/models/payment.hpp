#pragma once

#include <string>
#include <chrono>
#include <optional>
#include <vector>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <mongocxx/collection.hpp>
#include "database/db_connection.hpp"
#include "security/input_validator.hpp"

namespace basma {
namespace models {

/**
 * Payment model for Basma Center
 * 
 * Security: 
 * - No sensitive card data stored (PCI DSS compliance)
 * - Only Stripe payment intent IDs are stored
 * - Amount and status for reference
 */
struct Payment {
    std::string id;
    std::string userId;
    std::string bookingId;
    std::string stripePaymentIntentId;  // Reference to Stripe, not card data
    std::string stripeCustomerId;
    double amount;
    std::string currency;
    std::string status;  // "pending", "succeeded", "failed", "refunded"
    std::string paymentMethod;  // "card", "cash" (for in-person)
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point updatedAt;
    
    /**
     * Convert to BSON document
     */
    bsoncxx::document::value toBson() const {
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        
        auto createdMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            createdAt.time_since_epoch()).count();
        auto updatedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            updatedAt.time_since_epoch()).count();
        
        return make_document(
            kvp("userId", userId),
            kvp("bookingId", bookingId),
            kvp("stripePaymentIntentId", stripePaymentIntentId),
            kvp("stripeCustomerId", stripeCustomerId),
            kvp("amount", amount),
            kvp("currency", currency),
            kvp("status", status),
            kvp("paymentMethod", paymentMethod),
            kvp("createdAt", bsoncxx::types::b_date{std::chrono::milliseconds{createdMs}}),
            kvp("updatedAt", bsoncxx::types::b_date{std::chrono::milliseconds{updatedMs}})
        );
    }
    
    /**
     * Create from BSON document
     */
    static Payment fromBson(const bsoncxx::document::view& doc) {
        Payment payment;
        
        if (doc["_id"]) {
            payment.id = doc["_id"].get_oid().value.to_string();
        }
        
        if (doc["userId"]) {
            payment.userId = std::string(doc["userId"].get_string().value);
        }
        
        if (doc["bookingId"]) {
            payment.bookingId = std::string(doc["bookingId"].get_string().value);
        }
        
        if (doc["stripePaymentIntentId"]) {
            payment.stripePaymentIntentId = std::string(doc["stripePaymentIntentId"].get_string().value);
        }
        
        if (doc["stripeCustomerId"]) {
            payment.stripeCustomerId = std::string(doc["stripeCustomerId"].get_string().value);
        }
        
        if (doc["amount"]) {
            payment.amount = doc["amount"].get_double().value;
        }
        
        if (doc["currency"]) {
            payment.currency = std::string(doc["currency"].get_string().value);
        }
        
        if (doc["status"]) {
            payment.status = std::string(doc["status"].get_string().value);
        }
        
        if (doc["paymentMethod"]) {
            payment.paymentMethod = std::string(doc["paymentMethod"].get_string().value);
        }
        
        if (doc["createdAt"]) {
            payment.createdAt = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["createdAt"].get_date().value));
        }
        
        if (doc["updatedAt"]) {
            payment.updatedAt = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["updatedAt"].get_date().value));
        }
        
        return payment;
    }
    
    /**
     * Convert to JSON for API response
     */
    std::string toJson() const {
        auto createdTime = std::chrono::duration_cast<std::chrono::seconds>(
            createdAt.time_since_epoch()).count();
        
        std::string json = "{";
        json += "\"id\":\"" + id + "\",";
        json += "\"bookingId\":\"" + bookingId + "\",";
        json += "\"amount\":" + std::to_string(amount) + ",";
        json += "\"currency\":\"" + currency + "\",";
        json += "\"status\":\"" + status + "\",";
        json += "\"paymentMethod\":\"" + paymentMethod + "\",";
        json += "\"createdAt\":" + std::to_string(createdTime);
        json += "}";
        return json;
    }
};

/**
 * Payment repository for database operations
 */
class PaymentRepository {
public:
    static constexpr const char* COLLECTION_NAME = "payments";
    
    /**
     * Create a new payment record
     */
    static std::optional<std::string> create(const Payment& payment) {
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            auto result = collection.insert_one(payment.toBson());
            
            if (result) {
                return result->inserted_id().get_oid().value.to_string();
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Find payment by ID
     */
    static std::optional<Payment> findById(const std::string& id) {
        if (!security::InputValidator::isValidMongoId(id)) {
            return std::nullopt;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            bsoncxx::oid oid{id};
            auto result = collection.find_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                )
            );
            
            if (result) {
                return Payment::fromBson(result->view());
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Find payment by Stripe PaymentIntent ID
     */
    static std::optional<Payment> findByStripePaymentIntentId(const std::string& intentId) {
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            auto result = collection.find_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("stripePaymentIntentId", intentId)
                )
            );
            
            if (result) {
                return Payment::fromBson(result->view());
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Find payments by booking ID
     */
    static std::optional<Payment> findByBookingId(const std::string& bookingId) {
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            auto result = collection.find_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("bookingId", bookingId)
                )
            );
            
            if (result) {
                return Payment::fromBson(result->view());
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Find all payments for a user
     */
    static std::vector<Payment> findByUserId(const std::string& userId,
                                              int limit = 50,
                                              int skip = 0) {
        std::vector<Payment> payments;
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            mongocxx::options::find opts{};
            opts.limit(limit);
            opts.skip(skip);
            opts.sort(bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("createdAt", -1)
            ));
            
            auto cursor = collection.find(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("userId", userId)
                ),
                opts
            );
            
            for (auto&& doc : cursor) {
                payments.push_back(Payment::fromBson(doc));
            }
        } catch (const mongocxx::exception& e) {
            // Return empty vector on error
        }
        
        return payments;
    }
    
    /**
     * Update payment status
     */
    static bool updateStatus(const std::string& id, const std::string& status) {
        if (!security::InputValidator::isValidMongoId(id)) {
            return false;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            using bsoncxx::builder::basic::kvp;
            using bsoncxx::builder::basic::make_document;
            
            auto now = std::chrono::system_clock::now();
            auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();
            
            bsoncxx::oid oid{id};
            auto result = collection.update_one(
                make_document(kvp("_id", oid)),
                make_document(
                    kvp("$set", make_document(
                        kvp("status", status),
                        kvp("updatedAt", bsoncxx::types::b_date{std::chrono::milliseconds{nowMs}})
                    ))
                )
            );
            
            return result && result->modified_count() > 0;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
    
    /**
     * Update payment by Stripe PaymentIntent ID
     */
    static bool updateStatusByStripeId(const std::string& intentId, const std::string& status) {
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            using bsoncxx::builder::basic::kvp;
            using bsoncxx::builder::basic::make_document;
            
            auto now = std::chrono::system_clock::now();
            auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(
                now.time_since_epoch()).count();
            
            auto result = collection.update_one(
                make_document(kvp("stripePaymentIntentId", intentId)),
                make_document(
                    kvp("$set", make_document(
                        kvp("status", status),
                        kvp("updatedAt", bsoncxx::types::b_date{std::chrono::milliseconds{nowMs}})
                    ))
                )
            );
            
            return result && result->modified_count() > 0;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
};

} // namespace models
} // namespace basma
