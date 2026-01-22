#pragma once

#include <crow.h>
#include <chrono>
#include <sstream>
#include <iomanip>
#include "models/booking.hpp"
#include "models/user.hpp"
#include "security/input_validator.hpp"
#include "middleware/auth_middleware.hpp"
#include "middleware/security_headers.hpp"
#include "middleware/csrf_protection.hpp"

namespace basma {
namespace routes {

/**
 * Booking routes for Basma Center services
 * 
 * Endpoints:
 * - GET /api/bookings - List user's bookings
 * - POST /api/bookings - Create new booking
 * - GET /api/bookings/:id - Get booking details
 * - PUT /api/bookings/:id - Update booking
 * - DELETE /api/bookings/:id - Cancel booking
 * - GET /api/services - Get available services
 */
class BookingRoutes {
public:
    static void setup(crow::SimpleApp& app) {
        // Get available services
        CROW_ROUTE(app, "/api/services")
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            // Services offered by Basma Center
            res.code = 200;
            res.body = R"({
                "services": [
                    {
                        "id": "physical_therapy",
                        "name": "العلاج الطبيعي - Physical Therapy",
                        "description": "Professional physical therapy sessions",
                        "duration": 60,
                        "price": 300,
                        "currency": "EGP"
                    },
                    {
                        "id": "weight_management",
                        "name": "إدارة الوزن - Weight Management",
                        "description": "Comprehensive weight loss program",
                        "duration": 45,
                        "price": 400,
                        "currency": "EGP"
                    },
                    {
                        "id": "nutrition_consultation",
                        "name": "استشارة التغذية - Nutrition Consultation",
                        "description": "Personal consultation with Dr. Basma Gameel",
                        "duration": 30,
                        "price": 250,
                        "currency": "EGP"
                    },
                    {
                        "id": "rehabilitation",
                        "name": "إعادة التأهيل - Rehabilitation",
                        "description": "Recovery and rehabilitation services",
                        "duration": 60,
                        "price": 350,
                        "currency": "EGP"
                    },
                    {
                        "id": "diet_plan",
                        "name": "نظام غذائي - Diet Plan",
                        "description": "Custom diet plan creation",
                        "duration": 45,
                        "price": 500,
                        "currency": "EGP"
                    },
                    {
                        "id": "follow_up",
                        "name": "متابعة - Follow-up",
                        "description": "Follow-up appointment",
                        "duration": 20,
                        "price": 150,
                        "currency": "EGP"
                    }
                ]
            })";
            
            return res;
        });
        
        // List user's bookings
        CROW_ROUTE(app, "/api/bookings")
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Parse query parameters
            int limit = 50;
            int skip = 0;
            
            auto limitParam = req.url_params.get("limit");
            auto skipParam = req.url_params.get("skip");
            
            if (limitParam) limit = std::min(std::stoi(limitParam), 100);
            if (skipParam) skip = std::stoi(skipParam);
            
            auto bookings = models::BookingRepository::findByUserId(
                claims->userId, limit, skip);
            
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
        
        // Create new booking
        CROW_ROUTE(app, "/api/bookings").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Verify CSRF token
            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
                res.code = 403;
                res.body = R"({"error": "Invalid CSRF token"})";
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                std::string serviceType = body["serviceType"].s();
                std::string bookingDateStr = body["bookingDate"].s();
                std::string notes = body.has("notes") ? body["notes"].s() : "";
                
                // Validate service type
                if (!security::InputValidator::isValidServiceType(serviceType)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid service type"})";
                    return res;
                }
                
                // Validate date format
                if (!security::InputValidator::isValidDateFormat(bookingDateStr)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid date format. Use ISO 8601"})";
                    return res;
                }
                
                // Parse booking date
                std::tm tm = {};
                std::istringstream ss(bookingDateStr);
                ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
                auto bookingDate = std::chrono::system_clock::from_time_t(std::mktime(&tm));
                
                // Validate booking is in the future
                auto now = std::chrono::system_clock::now();
                if (bookingDate <= now) {
                    res.code = 400;
                    res.body = R"({"error": "Booking date must be in the future"})";
                    return res;
                }
                
                // Get service price
                double amount = getServicePrice(serviceType);
                
                // Create booking
                models::Booking booking;
                booking.userId = claims->userId;
                booking.serviceType = serviceType;
                booking.bookingDate = bookingDate;
                booking.status = "pending";
                booking.bookingType = "online";
                booking.notes = security::InputValidator::sanitizeString(notes);
                booking.amount = amount;
                booking.currency = "EGP";
                booking.createdAt = now;
                booking.updatedAt = now;
                
                auto bookingId = models::BookingRepository::create(booking);
                
                if (!bookingId) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to create booking"})";
                    return res;
                }
                
                booking.id = *bookingId;
                booking.serviceName = models::Booking::getServiceDisplayName(serviceType);
                
                res.code = 201;
                res.body = R"({"message": "Booking created", "booking": )" + 
                           booking.toJson() + "}";
                
            } catch (const std::exception& e) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // Get booking by ID
        CROW_ROUTE(app, "/api/bookings/<string>")
        ([](const crow::request& req, const std::string& id) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            if (!security::InputValidator::isValidMongoId(id)) {
                res.code = 400;
                res.body = R"({"error": "Invalid booking ID"})";
                return res;
            }
            
            auto booking = models::BookingRepository::findById(id);
            if (!booking) {
                res.code = 404;
                res.body = R"({"error": "Booking not found"})";
                return res;
            }
            
            // Check ownership
            if (booking->userId != claims->userId && 
                !middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = 403;
                res.body = middleware::AuthMiddleware::forbiddenResponse();
                return res;
            }
            
            res.code = 200;
            res.body = booking->toJson();
            
            return res;
        });
        
        // Update booking
        CROW_ROUTE(app, "/api/bookings/<string>").methods("PUT"_method)
        ([](const crow::request& req, const std::string& id) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Verify CSRF token
            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
                res.code = 403;
                res.body = R"({"error": "Invalid CSRF token"})";
                return res;
            }
            
            if (!security::InputValidator::isValidMongoId(id)) {
                res.code = 400;
                res.body = R"({"error": "Invalid booking ID"})";
                return res;
            }
            
            auto booking = models::BookingRepository::findById(id);
            if (!booking) {
                res.code = 404;
                res.body = R"({"error": "Booking not found"})";
                return res;
            }
            
            // Check ownership
            if (booking->userId != claims->userId && 
                !middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = 403;
                res.body = middleware::AuthMiddleware::forbiddenResponse();
                return res;
            }
            
            // Can't update completed or cancelled bookings
            if (booking->status == "completed" || booking->status == "cancelled") {
                res.code = 400;
                res.body = R"({"error": "Cannot update completed or cancelled booking"})";
                return res;
            }
            
            try {
                auto body = crow::json::load(req.body);
                if (!body) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid JSON"})";
                    return res;
                }
                
                if (body.has("bookingDate")) {
                    std::string bookingDateStr = body["bookingDate"].s();
                    if (!security::InputValidator::isValidDateFormat(bookingDateStr)) {
                        res.code = 400;
                        res.body = R"({"error": "Invalid date format"})";
                        return res;
                    }
                    
                    std::tm tm = {};
                    std::istringstream ss(bookingDateStr);
                    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
                    booking->bookingDate = std::chrono::system_clock::from_time_t(std::mktime(&tm));
                }
                
                if (body.has("notes")) {
                    booking->notes = security::InputValidator::sanitizeString(body["notes"].s());
                }
                
                booking->updatedAt = std::chrono::system_clock::now();
                
                if (!models::BookingRepository::update(id, *booking)) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to update booking"})";
                    return res;
                }
                
                res.code = 200;
                res.body = R"({"message": "Booking updated", "booking": )" + 
                           booking->toJson() + "}";
                
            } catch (const std::exception& e) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // Cancel booking
        CROW_ROUTE(app, "/api/bookings/<string>").methods("DELETE"_method)
        ([](const crow::request& req, const std::string& id) {
            crow::response res;
            middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Verify CSRF token
            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
                res.code = 403;
                res.body = R"({"error": "Invalid CSRF token"})";
                return res;
            }
            
            if (!security::InputValidator::isValidMongoId(id)) {
                res.code = 400;
                res.body = R"({"error": "Invalid booking ID"})";
                return res;
            }
            
            auto booking = models::BookingRepository::findById(id);
            if (!booking) {
                res.code = 404;
                res.body = R"({"error": "Booking not found"})";
                return res;
            }
            
            // Check ownership
            if (booking->userId != claims->userId && 
                !middleware::AuthMiddleware::hasRole(*claims, "admin")) {
                res.code = 403;
                res.body = middleware::AuthMiddleware::forbiddenResponse();
                return res;
            }
            
            if (!models::BookingRepository::cancel(id)) {
                res.code = 500;
                res.body = R"({"error": "Failed to cancel booking"})";
                return res;
            }
            
            res.code = 200;
            res.body = R"({"message": "Booking cancelled"})";
            
            return res;
        });
    }

private:
    static double getServicePrice(const std::string& serviceType) {
        static const std::unordered_map<std::string, double> prices = {
            {"physical_therapy", 300.0},
            {"weight_management", 400.0},
            {"nutrition_consultation", 250.0},
            {"rehabilitation", 350.0},
            {"diet_plan", 500.0},
            {"follow_up", 150.0}
        };
        
        auto it = prices.find(serviceType);
        return it != prices.end() ? it->second : 0.0;
    }
};

} // namespace routes
} // namespace basma
