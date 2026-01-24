#pragma once

#include <crow.h>
#include <chrono>
#include <sstream>
#include <iomanip>
#include <unordered_map>          // <<-- ADD THIS
#include "models/booking.hpp"
#include "models/user.hpp"
#include "security/input_validator.hpp"
#include "middleware/auth_middleware.hpp"
#include "middleware/security_headers.hpp"
#include "middleware/csrf_protection.hpp"

namespace basma {
namespace routes {

class BookingRoutes {
public:
    static void setup(crow::SimpleApp& app) {

        // Get available services
        CROW_ROUTE(app, "/api/services")
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);

            res.code = 200;

            crow::json::wvalue json;
            std::vector<crow::json::wvalue> services;
            services.push_back(crow::json::wvalue{
                {"id", "physical_therapy"},
                {"name", "Physical Therapy"},
                {"description", "Professional physical therapy sessions"},
                {"duration", 60},
                {"price", 300},
                {"currency", "EGP"}
            });
            services.push_back(crow::json::wvalue{
                {"id", "weight_management"},
                {"name", "Weight Management"},
                {"description", "Comprehensive weight loss program"},
                {"duration", 45},
                {"price", 400},
                {"currency", "EGP"}
            });
            services.push_back(crow::json::wvalue{
                {"id", "nutrition_consultation"},
                {"name", "Nutrition Consultation"},
                {"description", "Personal consultation with Dr. Basma Gameel"},
                {"duration", 30},
                {"price", 250},
                {"currency", "EGP"}
            });
            services.push_back(crow::json::wvalue{
                {"id", "rehabilitation"},
                {"name", "Rehabilitation"},
                {"description", "Recovery and rehabilitation services"},
                {"duration", 60},
                {"price", 350},
                {"currency", "EGP"}
            });
            services.push_back(crow::json::wvalue{
                {"id", "diet_plan"},
                {"name", "Diet Plan"},
                {"description", "Custom diet plan creation"},
                {"duration", 45},
                {"price", 500},
                {"currency", "EGP"}
            });
            services.push_back(crow::json::wvalue{
                {"id", "follow_up"},
                {"name", "Follow-up"},
                {"description", "Follow-up appointment"},
                {"duration", 20},
                {"price", 150},
                {"currency", "EGP"}
            });
            services.push_back(crow::json::wvalue{
                {"id", "test_service"},
                {"name", "Test Service"},
                {"description", "A special service for testing and verification"},
                {"duration", 15},
                {"price", 100},
                {"currency", "EGP"}
            });
            
            json["services"] = std::move(services);
            res.body = json.dump();
            return res;
        });

        // List user's bookings
        CROW_ROUTE(app, "/api/bookings")
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);

            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }

            int limit = 50;
            int skip = 0;

            auto limitParam = req.url_params.get("limit");
            auto skipParam = req.url_params.get("skip");

            if (limitParam) limit = std::min(std::stoi(limitParam), 100);
            if (skipParam) skip = std::stoi(skipParam);

            auto bookings = models::BookingRepository::findByUserId(
                claims->userId, limit, skip);

            crow::json::wvalue json;
            std::vector<crow::json::wvalue> bookingList;

            for (const auto& b : bookings) {
                bookingList.push_back(crow::json::load(b.toJson()));
            }
            json["bookings"] = std::move(bookingList);

            res.code = 200;
            res.body = json.dump();
            return res;
        });

        // Create new booking
        CROW_ROUTE(app, "/api/bookings").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);

            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }

            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!::basma::middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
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
                std::string notes = body.has("notes") ? std::string(body["notes"].s()) : "";

                if (!security::InputValidator::isValidServiceType(serviceType)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid service type"})";
                    return res;
                }

                if (!security::InputValidator::isValidDateFormat(bookingDateStr)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid date format. Use ISO 8601"})";
                    return res;
                }

                std::tm tm = {};
                std::istringstream ss(bookingDateStr);
                ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
                auto bookingDate = std::chrono::system_clock::from_time_t(std::mktime(&tm));

                auto now = std::chrono::system_clock::now();
                if (bookingDate <= now) {
                    res.code = 400;
                    res.body = R"({"error": "Booking date must be in the future"})";
                    return res;
                }

                double amount = getServicePrice(serviceType);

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

                crow::json::wvalue json;
                json["message"] = "Booking created";
                json["booking"] = crow::json::load(booking.toJson());

                res.code = 201;
                res.body = json.dump();
            } catch (...) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }

            return res;
        });

        // Get booking by ID
        CROW_ROUTE(app, "/api/bookings/<string>")
        ([](const crow::request& req, const std::string& id) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);

            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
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

            if (booking->userId != claims->userId &&
                !::basma::middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = 403;
                res.body = ::basma::middleware::AuthMiddleware::forbiddenResponse();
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
            ::basma::middleware::SecurityHeaders::applyAll(res, true);

            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }

            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!::basma::middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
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

            if (booking->userId != claims->userId &&
                !::basma::middleware::AuthMiddleware::hasRole(*claims, "receptionist")) {
                res.code = 403;
                res.body = ::basma::middleware::AuthMiddleware::forbiddenResponse();
                return res;
            }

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

                crow::json::wvalue json;
                json["message"] = "Booking updated";
                json["booking"] = crow::json::load(booking->toJson());

                res.code = 200;
                res.body = json.dump();

            } catch (...) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }

            return res;
        });

        // Cancel booking
        CROW_ROUTE(app, "/api/bookings/<string>").methods("DELETE"_method)
        ([](const crow::request& req, const std::string& id) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);

            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }

            std::string csrfToken = req.get_header_value("X-CSRF-Token");
            if (!::basma::middleware::CSRFProtection::validateToken(csrfToken, claims->userId)) {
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

            if (booking->userId != claims->userId &&
                !::basma::middleware::AuthMiddleware::hasRole(*claims, "admin")) {
                res.code = 403;
                res.body = ::basma::middleware::AuthMiddleware::forbiddenResponse();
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
            {"follow_up", 150.0},
            {"test_service", 100.0}
        };

        auto it = prices.find(serviceType);
        return it != prices.end() ? it->second : 0.0;
    }
};

} // namespace routes
} // namespace basma
