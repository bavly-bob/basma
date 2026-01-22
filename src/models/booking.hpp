#pragma once

#include <string>
#include <chrono>
#include <optional>
#include <vector>
#include <unordered_map>

#include <bsoncxx/builder/basic/document.hpp>
#include <bsoncxx/builder/basic/kvp.hpp>
#include <bsoncxx/json.hpp>
#include <mongocxx/collection.hpp>
#include <mongocxx/cursor.hpp>

#include "database/db_connection.hpp"
#include "security/input_validator.hpp"

namespace basma {
namespace models {

struct Booking {
    std::string id;
    std::string userId;
    std::string serviceType;
    std::chrono::system_clock::time_point bookingDate;
    std::string status;
    std::string bookingType;
    std::string paymentId;
    std::string notes;
    double amount;
    std::string currency;
    std::chrono::system_clock::time_point createdAt;
    std::chrono::system_clock::time_point updatedAt;
    std::string serviceName;

    bsoncxx::document::value toBson() const {
        using bsoncxx::builder::basic::kvp;
        using bsoncxx::builder::basic::make_document;

        auto bookingMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            bookingDate.time_since_epoch()).count();
        auto createdMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            createdAt.time_since_epoch()).count();
        auto updatedMs = std::chrono::duration_cast<std::chrono::milliseconds>(
            updatedAt.time_since_epoch()).count();

        return make_document(
            kvp("userId", userId),
            kvp("serviceType", serviceType),
            kvp("bookingDate", bsoncxx::types::b_date{std::chrono::milliseconds{bookingMs}}),
            kvp("status", status),
            kvp("bookingType", bookingType),
            kvp("paymentId", paymentId),
            kvp("notes", notes),
            kvp("amount", amount),
            kvp("currency", currency),
            kvp("createdAt", bsoncxx::types::b_date{std::chrono::milliseconds{createdMs}}),
            kvp("updatedAt", bsoncxx::types::b_date{std::chrono::milliseconds{updatedMs}})
        );
    }

    static Booking fromBson(const bsoncxx::document::view& doc) {
        Booking booking;

        if (doc["_id"]) {
            booking.id = doc["_id"].get_oid().value.to_string();
        }
        if (doc["userId"]) booking.userId = std::string(doc["userId"].get_string().value);
        if (doc["serviceType"]) booking.serviceType = std::string(doc["serviceType"].get_string().value);
        if (doc["bookingDate"]) {
            booking.bookingDate = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["bookingDate"].get_date().value)
            );
        }
        if (doc["status"]) booking.status = std::string(doc["status"].get_string().value);
        if (doc["bookingType"]) booking.bookingType = std::string(doc["bookingType"].get_string().value);
        if (doc["paymentId"]) booking.paymentId = std::string(doc["paymentId"].get_string().value);
        if (doc["notes"]) booking.notes = std::string(doc["notes"].get_string().value);
        if (doc["amount"]) booking.amount = doc["amount"].get_double().value;
        if (doc["currency"]) booking.currency = std::string(doc["currency"].get_string().value);
        if (doc["createdAt"]) {
            booking.createdAt = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["createdAt"].get_date().value)
            );
        }
        if (doc["updatedAt"]) {
            booking.updatedAt = std::chrono::system_clock::time_point(
                std::chrono::milliseconds(doc["updatedAt"].get_date().value)
            );
        }

        booking.serviceName = getServiceDisplayName(booking.serviceType);
        return booking;
    }

    static std::string getServiceDisplayName(const std::string& serviceType) {
        static const std::unordered_map<std::string, std::string> names = {
            {"physical_therapy", "العلاج الطبيعي - Physical Therapy"},
            {"weight_management", "إدارة الوزن - Weight Management"},
            {"nutrition_consultation", "استشارة التغذية - Nutrition Consultation"},
            {"rehabilitation", "إعادة التأهيل - Rehabilitation"},
            {"diet_plan", "نظام غذائي - Diet Plan"},
            {"follow_up", "متابعة - Follow-up"}
        };

        auto it = names.find(serviceType);
        return it != names.end() ? it->second : serviceType;
    }

    std::string toJson() const {
        auto bookingTime = std::chrono::duration_cast<std::chrono::seconds>(
            bookingDate.time_since_epoch()).count();

        std::string json = "{";
        json += "\"id\":\"" + security::InputValidator::escapeJSON(id) + "\",";
        json += "\"userId\":\"" + security::InputValidator::escapeJSON(userId) + "\",";
        json += "\"serviceType\":\"" + security::InputValidator::escapeJSON(serviceType) + "\",";
        json += "\"serviceName\":\"" + security::InputValidator::escapeJSON(serviceName) + "\",";
        json += "\"bookingDate\":" + std::to_string(bookingTime) + ",";
        json += "\"status\":\"" + security::InputValidator::escapeJSON(status) + "\",";
        json += "\"bookingType\":\"" + security::InputValidator::escapeJSON(bookingType) + "\",";
        json += "\"amount\":" + std::to_string(amount) + ",";
        json += "\"currency\":\"" + security::InputValidator::escapeJSON(currency) + "\",";
        json += "\"notes\":\"" + security::InputValidator::escapeJSON(notes) + "\"";
        json += "}";
        return json;
    }
};

class BookingRepository {
public:
    static constexpr const char* COLLECTION_NAME = "bookings";

    static std::optional<std::string> create(const Booking& booking) {
        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            auto result = collection.insert_one(booking.toBson());
            if (result) return result->inserted_id().get_oid().value.to_string();
            return std::nullopt;
        } catch (...) {
            return std::nullopt;
        }
    }

    static std::optional<Booking> findById(const std::string& id) {
        if (!security::InputValidator::isValidMongoId(id)) return std::nullopt;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            bsoncxx::oid oid{id};

            auto result = collection.find_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                )
            );

            if (result) return Booking::fromBson(result->view());
            return std::nullopt;
        } catch (...) {
            return std::nullopt;
        }
    }

    static std::vector<Booking> findByUserId(const std::string& userId, int limit = 50, int skip = 0) {
        std::vector<Booking> bookings;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            mongocxx::options::find opts;
            opts.limit(limit);
            opts.skip(skip);
            opts.sort(bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("bookingDate", -1)
            ));

            auto cursor = collection.find(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("userId", userId)
                ),
                opts
            );

            for (auto&& doc : cursor) {
                bookings.push_back(Booking::fromBson(doc));
            }
        } catch (...) {}

        return bookings;
    }

    static std::vector<Booking> findAll(int limit = 50, int skip = 0, const std::string& status = "") {
        std::vector<Booking> bookings;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            mongocxx::options::find opts;
            opts.limit(limit);
            opts.skip(skip);
            opts.sort(bsoncxx::builder::basic::make_document(
                bsoncxx::builder::basic::kvp("bookingDate", -1)
            ));

            bsoncxx::builder::basic::document filter{};
            if (!status.empty() && security::InputValidator::isValidBookingStatus(status)) {
                filter.append(bsoncxx::builder::basic::kvp("status", status));
            }

            auto cursor = collection.find(filter.view(), opts);

            for (auto&& doc : cursor) {
                bookings.push_back(Booking::fromBson(doc));
            }
        } catch (...) {}

        return bookings;
    }

    static bool updateStatus(const std::string& id, const std::string& status) {
        if (!security::InputValidator::isValidMongoId(id)) return false;
        if (!security::InputValidator::isValidBookingStatus(status)) return false;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);

            auto now = std::chrono::system_clock::now();
            auto nowMs = std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count();

            bsoncxx::oid oid{id};
            auto result = collection.update_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                ),
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("$set", bsoncxx::builder::basic::make_document(
                        bsoncxx::builder::basic::kvp("status", status),
                        bsoncxx::builder::basic::kvp("updatedAt", bsoncxx::types::b_date{std::chrono::milliseconds{nowMs}})
                    ))
                )
            );

            return result && result->modified_count() > 0;
        } catch (...) {
            return false;
        }
    }

    static bool update(const std::string& id, const Booking& booking) {
        if (!security::InputValidator::isValidMongoId(id)) return false;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            bsoncxx::oid oid{id};
            auto result = collection.replace_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                ),
                booking.toBson()
            );
            return result && result->modified_count() > 0;
        } catch (...) {
            return false;
        }
    }

    static bool linkPayment(const std::string& bookingId, const std::string& paymentId) {
        if (!security::InputValidator::isValidMongoId(bookingId)) return false;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            bsoncxx::oid oid{bookingId};
            auto result = collection.update_one(
                bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("_id", oid)),
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("$set", 
                        bsoncxx::builder::basic::make_document(bsoncxx::builder::basic::kvp("paymentId", paymentId))
                    )
                )
            );
            return result && result->modified_count() > 0;
        } catch (...) {
            return false;
        }
    }

    static bool cancel(const std::string& id) {
        return updateStatus(id, "cancelled");
    }

    static bool remove(const std::string& id) {
        if (!security::InputValidator::isValidMongoId(id)) return false;

        try {
            auto collection = database::DatabaseConnection::getCollection(COLLECTION_NAME);
            bsoncxx::oid oid{id};
            auto result = collection.delete_one(
                bsoncxx::builder::basic::make_document(
                    bsoncxx::builder::basic::kvp("_id", oid)
                )
            );
            return result && result->deleted_count() > 0;
        } catch (...) {
            return false;
        }
    }

    static bool belongsToUser(const std::string& bookingId, const std::string& userId) {
        auto booking = findById(bookingId);
        return booking && booking->userId == userId;
    }
};
} // namespace models
} // namespace basma
