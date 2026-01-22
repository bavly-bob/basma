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
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? middleware::AuthMiddleware::forbiddenResponse() 
                                   : middleware::AuthMiddleware::unauthorizedResponse();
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
        
        // Create in-person booking
        CROW_ROUTE(app, "/api/admin/bookings").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? middleware::AuthMiddleware::forbiddenResponse() 
                                   : middleware::AuthMiddleware::unauthorizedResponse();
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
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims || !middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = claims ? 403 : 401;
                res.body = claims ? middleware::AuthMiddleware::forbiddenResponse() 
                                   : middleware::AuthMiddleware::unauthorizedResponse();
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
