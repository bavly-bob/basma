#pragma once

#include <crow.h>
#include "models/booking.hpp"
#include "models/user.hpp"
#include "security/input_validator.hpp"
#include "middleware/auth_middleware.hpp"
#include "middleware/security_headers.hpp"

namespace basma {
namespace routes {

/**
 * Admin/Receptionist routes for in-person booking management
 */
class AdminRoutes {
public:
    static void setup(crow::SimpleApp& app) {
        // Get all bookings (admin/receptionist)
        CROW_ROUTE(app, "/api/admin/bookings")
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !::basma::middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? ::basma::middleware::AuthMiddleware::forbiddenResponse() 
                                   : ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            int limit = 50, skip = 0;
            std::string status = "";
            
            auto limitParam = req.url_params.get("limit");
            auto skipParam = req.url_params.get("skip");
            auto statusParam = req.url_params.get("status");
            
            if (limitParam) limit = std::min(std::stoi(limitParam), 100);
            if (skipParam) skip = std::stoi(skipParam);
            if (statusParam) status = statusParam;
            
            auto bookings = models::BookingRepository::findAll(limit, skip, status);
            
            std::string json = R"({"bookings": [)";
            for (size_t i = 0; i < bookings.size(); ++i) {
                json += bookings[i].toJson();
                if (i < bookings.size() - 1) json += ",";
            }
            json += "]}";
            
            res.code = 200;
            res.body = json;
            return res;
        });
        
        // Update user medical information (admin only)
        CROW_ROUTE(app, "/api/admin/users/<string>/medical").methods("PUT"_method)
        ([](const crow::request& req, const std::string& userId) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !::basma::middleware::AuthMiddleware::hasRole(*claims, "admin")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? ::basma::middleware::AuthMiddleware::forbiddenResponse() 
                                   : ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                auto user = models::UserRepository::findById(userId);
                if (!user) {
                    res.code = 404;
                    res.body = R"({"error": "User not found"})";
                    return res;
                }
                
                using bsoncxx::builder::basic::kvp;
                using bsoncxx::builder::basic::make_document;
                bsoncxx::builder::basic::document updateDoc;
                
                if (body.has("medicalHistory")) {
                    user->medicalHistory = security::InputValidator::sanitizeString(body["medicalHistory"].s());
                    updateDoc.append(kvp("medicalHistory", user->medicalHistory));
                }
                
                if (body.has("allergies")) {
                    user->allergies = security::InputValidator::sanitizeString(body["allergies"].s());
                    updateDoc.append(kvp("allergies", user->allergies));
                }
                
                if (body.has("emergencyContact")) {
                    user->emergencyContact = security::InputValidator::sanitizeString(body["emergencyContact"].s());
                    updateDoc.append(kvp("emergencyContact", user->emergencyContact));
                }
                
                if (!models::UserRepository::updateFields(userId, updateDoc.view())) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to update medical information"})";
                    return res;
                }
                
                res.code = 200;
                res.body = R"({"message": "Medical information updated", "user": )" + user->toJson() + "}";
                
            } catch (const std::exception&) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // Create in-person booking
        CROW_ROUTE(app, "/api/admin/bookings").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !::basma::middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? ::basma::middleware::AuthMiddleware::forbiddenResponse() 
                                   : ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                models::Booking booking;
                booking.userId = body["userId"].s();
                booking.serviceType = body["serviceType"].s();
                booking.status = "confirmed";  // In-person bookings confirmed immediately
                booking.bookingType = "in-person";
                booking.notes = security::InputValidator::sanitizeString(body["notes"].s());
                booking.amount = body["amount"].d();
                booking.currency = "EGP";
                booking.createdAt = std::chrono::system_clock::now();
                booking.updatedAt = booking.createdAt;
                
                auto bookingId = models::BookingRepository::create(booking);
                if (!bookingId) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to create booking"})";
                    return res;
                }
                
                booking.id = *bookingId;
                res.code = 201;
                res.body = R"({"message": "In-person booking created", "booking": )" + 
                           booking.toJson() + "}";
                
            } catch (...) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            return res;
        });
        
        // Update booking status
        CROW_ROUTE(app, "/api/admin/bookings/<string>/status").methods("PUT"_method)
        ([](const crow::request& req, const std::string& id) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !::basma::middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? ::basma::middleware::AuthMiddleware::forbiddenResponse() 
                                   : ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                std::string status = body["status"].s();
                
                if (!security::InputValidator::isValidBookingStatus(status)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid status"})";
                    return res;
                }
                
                if (!models::BookingRepository::updateStatus(id, status)) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to update status"})";
                    return res;
                }
                
                res.code = 200;
                res.body = R"({"message": "Status updated"})";
                
            } catch (...) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            return res;
        });
    }
};

} // namespace routes
} // namespace basma
