#pragma once

#include <string>
#include <memory>
#include <mutex>
#include <mongocxx/client.hpp>
#include <mongocxx/pool.hpp>
#include <mongocxx/instance.hpp>
#include <mongocxx/uri.hpp>
#include <mongocxx/exception/exception.hpp>
#include "config/config.hpp"

namespace basma {
namespace database {

/**
 * MongoDB connection management with connection pooling
 * 
 * Security Features:
 * - TLS/SSL encrypted connections
 * - Connection pooling for performance
 * - Automatic reconnection
 * - Secure credential handling
 */
class DatabaseConnection {
public:
    /**
     * Initialize the database connection
     * Should be called once at application startup
     */
    static void initialize() {
        std::lock_guard<std::mutex> lock(mutex_);
        
        if (initialized_) {
            return;
        }
        
        // Initialize MongoDB driver (must be done once per process)
        static mongocxx::instance instance{};
        
        // Get connection URI from config
        std::string uri = config::Config::getMongoDBUri();
        
        // Create connection pool
        mongocxx::uri mongoUri{uri};
        pool_ = std::make_unique<mongocxx::pool>(mongoUri);
        
        initialized_ = true;
    }
    
    /**
     * Get a connection from the pool
     * Returns an entry that automatically returns to pool when destroyed
     */
    static mongocxx::pool::entry getConnection() {
        if (!initialized_) {
            throw std::runtime_error("Database not initialized. Call initialize() first.");
        }
        
        return pool_->acquire();
    }
    
    /**
     * Get the database object
     */
    static mongocxx::database getDatabase() {
        auto conn = getConnection();
        return (*conn)[config::Config::getDatabaseName()];
    }
    
    /**
     * Get a collection from the database
     */
    static mongocxx::collection getCollection(const std::string& name) {
        return getDatabase()[name];
    }
    
    /**
     * Check if connection is healthy
     */
    static bool isHealthy() {
        try {
            auto conn = getConnection();
            auto db = (*conn)[config::Config::getDatabaseName()];
            
            // Run a simple command to test connection
            bsoncxx::builder::basic::document cmd{};
            cmd.append(bsoncxx::builder::basic::kvp("ping", 1));
            
            db.run_command(cmd.view());
            return true;
        } catch (const mongocxx::exception& e) {
            return false;
        }
    }
    
    /**
     * Shutdown the database connection
     */
    static void shutdown() {
        std::lock_guard<std::mutex> lock(mutex_);
        pool_.reset();
        initialized_ = false;
    }
    
    /**
     * Create indexes for collections
     * Should be called during initialization
     */
    static void createIndexes() {
        auto db = getDatabase();
        
        // Users collection indexes
        {
            auto collection = db["users"];
            
            // Unique index on email
            bsoncxx::builder::basic::document emailIndex{};
            emailIndex.append(bsoncxx::builder::basic::kvp("email", 1));
            
            mongocxx::options::index emailIndexOpts{};
            emailIndexOpts.unique(true);
            
            collection.create_index(emailIndex.view(), emailIndexOpts);
        }
        
        // Bookings collection indexes
        {
            auto collection = db["bookings"];
            
            // Index on userId for fast lookups
            bsoncxx::builder::basic::document userIdIndex{};
            userIdIndex.append(bsoncxx::builder::basic::kvp("userId", 1));
            collection.create_index(userIdIndex.view());
            
            // Index on booking date for queries
            bsoncxx::builder::basic::document dateIndex{};
            dateIndex.append(bsoncxx::builder::basic::kvp("bookingDate", 1));
            collection.create_index(dateIndex.view());
            
            // Index on status
            bsoncxx::builder::basic::document statusIndex{};
            statusIndex.append(bsoncxx::builder::basic::kvp("status", 1));
            collection.create_index(statusIndex.view());
        }
        
        // Payments collection indexes
        {
            auto collection = db["payments"];
            
            // Index on userId
            bsoncxx::builder::basic::document userIdIndex{};
            userIdIndex.append(bsoncxx::builder::basic::kvp("userId", 1));
            collection.create_index(userIdIndex.view());
            
            // Index on stripePaymentIntentId
            bsoncxx::builder::basic::document stripeIndex{};
            stripeIndex.append(bsoncxx::builder::basic::kvp("stripePaymentIntentId", 1));
            mongocxx::options::index stripeOpts{};
            stripeOpts.unique(true);
            collection.create_index(stripeIndex.view(), stripeOpts);
        }
    }

private:
    static inline bool initialized_ = false;
    static inline std::unique_ptr<mongocxx::pool> pool_;
    static inline std::mutex mutex_;
};

} // namespace database
} // namespace basma
