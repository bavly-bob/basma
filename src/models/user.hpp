#pragma once

#include <string>
#include <chrono>
#include <optional>
#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/json.hpp>
#include <bsoncxx/types.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/exception/exception.hpp>
#include "database/db_connection.hpp"
#include "security/crypto.hpp"
#include "security/input_validator.hpp"

namespace basma {
namespace models {

/**
 * User model for Basma Center
 * 
 * Security:
 * - Passwords stored as bcrypt hashes
 * - Phone numbers can be encrypted
 * - Account lockout after failed attempts
 */
struct User {
    std::string id;
    std::string email;
    std::string passwordHash;
    std::string fullName;
    std::string phone;
    std::string role;  // "user", "receptionist", "admin"
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point lastLogin;
    int failedLoginAttempts;
    bool isLocked;
    std::chrono::system_clock::time_point lockedUntil;
    bool emailVerified;
    bool phoneVerified;
    std::string emailVerificationToken;
    std::string phoneVerificationCode;
    std::chrono::system_clock::time_point phoneVerificationExpiry;
    std::string medicalHistory;
    std::string allergies;
    std::string emergencyContact;
    
    /**
     * Convert to BSON document for MongoDB storage
     */
    bsoncxx::document::value toBson() const {
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        
        auto createdMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            createdAt.time_since_epoch()).count();
        auto lastLoginMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            lastLogin.time_since_epoch()).count();
        auto lockedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            lockedUntil.time_since_epoch()).count();
        
        auto phoneVerificationMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            phoneVerificationExpiry.time_since_epoch()).count();
        
        auto doc = make_document(
            kvp("email", email),
            kvp("passwordHash", passwordHash),
            kvp("fullName", fullName),
            kvp("phone", phone),
            kvp("role", role),
            kvp("createdAt", bsoncxx::types::b_date{std::chrono::milliseconds{createdMs}}),
            kvp("lastLogin", bsoncxx::types::b_date{std::chrono::milliseconds{lastLoginMs}}),
            kvp("failedLoginAttempts", failedLoginAttempts),
            kvp("isLocked", isLocked),
            kvp("lockedUntil", bsoncxx::types::b_date{std::chrono::milliseconds{lockedMs}}),
            kvp("emailVerified", emailVerified),
            kvp("phoneVerified", phoneVerified),
            kvp("emailVerificationToken", emailVerificationToken),
            kvp("phoneVerificationCode", phoneVerificationCode),
            kvp("phoneVerificationExpiry", bsoncxx::types::b_date{std::chrono::milliseconds{phoneVerificationMs}}),
            kvp("medicalHistory", medicalHistory),
            kvp("allergies", allergies),
            kvp("emergencyContact", emergencyContact)
        );
        
        return doc;
    }
    
    /**
     * Create User from BSON document
     */
    static User fromBson(const bsoncxx::document::view& doc) {
        User user;
        
        if (doc["_id"]) {
            user.id = doc["_id"].get_oid().value.to_string();
        }
        
        if (doc["email"]) {
            user.email = std::string(doc["email"].get_string().value);
        }
        
        if (doc["passwordHash"]) {
            user.passwordHash = std::string(doc["passwordHash"].get_string().value);
        }
        
        if (doc["fullName"]) {
            user.fullName = std::string(doc["fullName"].get_string().value);
        }
        
        if (doc["phone"]) {
            user.phone = std::string(doc["phone"].get_string().value);
        }
        
        if (doc["role"]) {
            user.role = std::string(doc["role"].get_string().value);
        }
        
        if (doc["createdAt"]) {
            user.createdAt = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["createdAt"].get_date().value));
        }
        
        if (doc["lastLogin"]) {
            user.lastLogin = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["lastLogin"].get_date().value));
        }
        
        if (doc["failedLoginAttempts"]) {
            user.failedLoginAttempts = doc["failedLoginAttempts"].get_int32().value;
        }
        
        if (doc["isLocked"]) {
            user.isLocked = doc["isLocked"].get_bool().value;
        }
        
        if (doc["lockedUntil"]) {
            user.lockedUntil = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["lockedUntil"].get_date().value));
        }
        
        if (doc["emailVerified"]) {
            user.emailVerified = doc["emailVerified"].get_bool().value;
        }
        
        if (doc["phoneVerified"]) {
            user.phoneVerified = doc["phoneVerified"].get_bool().value;
        }
        
        if (doc["emailVerificationToken"]) {
            user.emailVerificationToken = std::string(doc["emailVerificationToken"].get_string().value);
        }
        
        if (doc["phoneVerificationCode"]) {
            user.phoneVerificationCode = std::string(doc["phoneVerificationCode"].get_string().value);
        }
        
        if (doc["phoneVerificationExpiry"]) {
            user.phoneVerificationExpiry = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["phoneVerificationExpiry"].get_date().value));
        }
        
        if (doc["medicalHistory"]) {
            user.medicalHistory = std::string(doc["medicalHistory"].get_string().value);
        }
        
        if (doc["allergies"]) {
            user.allergies = std::string(doc["allergies"].get_string().value);
        }
        
        if (doc["emergencyContact"]) {
            user.emergencyContact = std::string(doc["emergencyContact"].get_string().value);
        }
        
        return user;
    }
    
    /**
     * Convert to JSON for API response (excludes sensitive data)
     */
    std::string toJson() const {
        std::string json = "{";
        json += "\"id\":\"" + security::InputValidator::escapeJSON(id) + "\",";
        json += "\"email\":\"" + security::InputValidator::escapeJSON(email) + "\",";
        json += "\"fullName\":\"" + security::InputValidator::escapeJSON(fullName) + "\",";
        json += "\"phone\":\"" + security::InputValidator::escapeJSON(phone) + "\",";
        json += "\"role\":\"" + role + "\",";
        json += "\"emailVerified\":" + (emailVerified ? "true" : "false") + ",";
        json += "\"phoneVerified\":" + (phoneVerified ? "true" : "false") + ",";
        json += "\"medicalHistory\":\"" + security::InputValidator::escapeJSON(medicalHistory) + "\",";
        json += "\"allergies\":\"" + security::InputValidator::escapeJSON(allergies) + "\",";
        json += "\"emergencyContact\":\"" + security::InputValidator::escapeJSON(emergencyContact) + "\"";
        json += "}";
        return json;
    }
};

/**
 * User repository for database operations
 */
class UserRepository {
public:
    static constexpr const char* COLLECTION_NAME = "users";
    
    /**
     * Create a new user
     */
    static std::optional<std::string> create(const User& user) {
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            auto result = collection.insert_one(user.toBson());
            
            if (result) {
                return result->inserted_id().get_oid().value.to_string();
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Find user by ID
     */
    static std::optional<User> findById(const std::string& id) {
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
                return User::fromBson(result->view());
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Find user by email
     */
    static std::optional<User> findByEmail(const std::string& email) {
        if (!security::InputValidator::isValidEmail(email)) {
            return std::nullopt;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            auto result = collection.find_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("email", email)
                )
            );
            
            if (result) {
                return User::fromBson(result->view());
            }
            return std::nullopt;
        } catch (const mongocxx::exception& e) {
            return std::nullopt;
        }
    }
    
    /**
     * Update user
     */
    static bool update(const std::string& id, const User& user) {
        if (!security::InputValidator::isValidMongoId(id)) {
            return false;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            bsoncxx::oid oid{id};
            auto result = collection.replace_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                ),
                user.toBson()
            );
            
            return result && result->modified_count() > 0;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
    
    /**
     * Update specific fields (for partial updates like failed login count)
     */
    static bool updateFields(const std::string& id, 
                             const bsoncxx::document::view_or_value& fields) {
        if (!security::InputValidator::isValidMongoId(id)) {
            return false;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            bsoncxx::oid oid{id};
            auto result = collection.update_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                ),
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("$set", fields)
                )
            );
            
            return result && result->modified_count() > 0;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
    
    /**
     * Increment failed login attempts
     */
    static bool incrementFailedAttempts(const std::string& id) {
        if (!security::InputValidator::isValidMongoId(id)) {
            return false;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            bsoncxx::oid oid{id};
            auto result = collection.update_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                ),
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("$inc", 
                        bsoncxx::builder::basic::make_document(
                            bsoncxx::builder::basic::kvp("failedLoginAttempts", 1)
                        )
                    )
                )
            );
            
            return result && result->modified_count() > 0;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
    
    /**
     * Reset failed login attempts
     */
    static bool resetFailedAttempts(const std::string& id) {
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        
        return updateFields(id, make_document(kvp("failedLoginAttempts", 0)));
    }
    
    /**
     * Lock user account
     */
    static bool lockAccount(const std::string& id, int durationMinutes) {
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        
        auto lockUntil = std::chrono::system_clock::now() + 
                         std::chrono::minutes(durationMinutes);
        auto lockMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            lockUntil.time_since_epoch()).count();
        
        return updateFields(id, make_document(
            kvp("isLocked", true),
            kvp("lockedUntil", bsoncxx::types::b_date{std::chrono::milliseconds{lockMs}})
        ));
    }
    
    /**
     * Unlock user account
     */
    static bool unlockAccount(const std::string& id) {
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;
        
        return updateFields(id, make_document(
            kvp("isLocked", false),
            kvp("failedLoginAttempts", 0)
        ));
    }
    
    /**
     * Delete user (soft delete is recommended in production)
     */
    static bool remove(const std::string& id) {
        if (!security::InputValidator::isValidMongoId(id)) {
            return false;
        }
        
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            
            bsoncxx::oid oid{id};
            auto result = collection.delete_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                )
            );
            
            return result && result->deleted_count() > 0;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
    
    /**
     * Check if email already exists
     */
    static bool emailExists(const std::string& email) {
        return findByEmail(email).has_value();
    }
};

} // namespace models
} // namespace basma
