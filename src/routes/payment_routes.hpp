#pragma once

#include <crow.h>
#include "models/payment.hpp"
#include "models/booking.hpp"
#include "services/stripe_service.hpp"
#include "security/input_validator.hpp"
#include "middleware/auth_middleware.hpp"
#include "middleware/security_headers.hpp"
#include "middleware/csrf_protection.hpp"
#include "middleware/rate_limiter.hpp"
#include "config/config.hpp"

namespace basma {
namespace routes {

/**
 * Payment routes for Basma Center
 * 
 * Endpoints:
 * - POST /api/payments/create-intent - Create Stripe PaymentIntent
 * - POST /api/payments/webhook - Stripe webhook handler
 * - GET /api/payments/history - Payment history
 * - GET /api/payments/config - Get Stripe publishable key
 */
class PaymentRoutes {
public:
    static void setup(crow::SimpleApp& app) {
        // Get Stripe publishable key (for frontend)
        CROW_ROUTE(app, "/api/payments/config")
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            res.code = 200;
            res.body = R"({"publishableKey": ")" + 
                       config::Config::getStripePublishableKey() + R"("})";
            
            return res;
        });
        
        // Create PaymentIntent
        CROW_ROUTE(app, "/api/payments/create-intent").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            std::string clientIP = req.get_header_value("X-Forwarded-For");
            if (clientIP.empty()) clientIP = "unknown";
            
            // Rate limiting for payment creation
            if (!::basma::middleware::RateLimiter::checkLimit(clientIP, "payment")) {
                res.code = 429;
                res.body = R"({"error": "Too many requests"})";
                return res;
            }
            ::basma::middleware::RateLimiter::recordRequest(clientIP, "payment");
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Verify CSRF token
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
                
                std::string bookingId = body["bookingId"].s();
                
                if (!security::InputValidator::isValidMongoId(bookingId)) {
                    res.code = 400;
                    res.body = R"({"error": "Invalid booking ID"})";
                    return res;
                }
                
                // Verify booking exists and belongs to user
                auto booking = models::BookingRepository::findById(bookingId);
                if (!booking) {
                    res.code = 404;
                    res.body = R"({"error": "Booking not found"})";
                    return res;
                }
                
                if (booking->userId != claims->userId) {
                    res.code = 403;
                    res.body = ::basma::middleware::AuthMiddleware::forbiddenResponse();
                    return res;
                }
                
                // Check if booking is pending payment
                if (booking->status != "pending") {
                    res.code = 400;
                    res.body = R"({"error": "Booking is not pending payment"})";
                    return res;
                }
                
                // Check if payment already exists
                auto existingPayment = models::PaymentRepository::findByBookingId(bookingId);
                if (existingPayment && existingPayment->status == "succeeded") {
                    res.code = 400;
                    res.body = R"({"error": "Payment already completed"})";
                    return res;
                }
                
                // Create PaymentIntent with Stripe
                std::string description = "Basma Center - " + 
                    models::Booking::getServiceDisplayName(booking->serviceType);
                
                auto result = services::StripeService::createPaymentIntent(
                    booking->amount,
                    "egp",
                    "",  // No Stripe customer ID (could be added)
                    description
                );
                
                if (!result.success) {
                    res.code = 500;
                    res.body = R"({"error": ")" + result.error + R"("})";
                    return res;
                }
                
                // Save payment record
                models::Payment payment;
                payment.userId = claims->userId;
                payment.bookingId = bookingId;
                payment.stripePaymentIntentId = result.id;
                payment.amount = booking->amount;
                payment.currency = "EGP";
                payment.status = "pending";
                payment.paymentMethod = "card";
                payment.createdAt = std::chrono::system_clock::now();
                payment.updatedAt = payment.createdAt;
                
                auto paymentId = models::PaymentRepository::create(payment);
                if (!paymentId) {
                    res.code = 500;
                    res.body = R"({"error": "Failed to save payment record"})";
                    return res;
                }
                
                // Link payment to booking
                models::BookingRepository::linkPayment(bookingId, *paymentId);
                
                res.code = 200;
                res.body = R"({
                    "clientSecret": ")" + result.clientSecret + R"(",
                    "paymentId": ")" + *paymentId + R"(",
                    "amount": )" + std::to_string(booking->amount) + R"(,
                    "currency": "EGP"
                })";
                
            } catch (const std::exception&) {
                res.code = 500;
                res.body = R"({"error": "Internal server error"})";
            }
            
            return res;
        });
        
        // Stripe Webhook handler
        CROW_ROUTE(app, "/api/payments/webhook").methods("POST"_method)
        ([](const crow::request& req) {
            crow::response res;
            // Note: Don't apply CSRF check to webhooks - Stripe uses signature verification
            
            std::string signatureHeader = req.get_header_value("Stripe-Signature");
            
            if (signatureHeader.empty()) {
                res.code = 400;
                res.body = R"({"error": "Missing signature"})";
                return res;
            }
            
            // Verify and parse webhook
            auto event = services::StripeService::verifyAndParseWebhook(
                req.body, signatureHeader);
            
            if (!event.valid) {
                res.code = 400;
                res.body = R"({"error": "Invalid webhook signature"})";
                return res;
            }
            
            // Handle different event types
            if (event.type == "payment_intent.succeeded") {
                // Update payment status
                models::PaymentRepository::updateStatusByStripeId(
                    event.paymentIntentId, "succeeded");
                
                // Find and update booking
                auto payment = models::PaymentRepository::findByStripePaymentIntentId(
                    event.paymentIntentId);
                if (payment) {
                    models::BookingRepository::updateStatus(payment->bookingId, "confirmed");
                }
            } else if (event.type == "payment_intent.payment_failed") {
                models::PaymentRepository::updateStatusByStripeId(
                    event.paymentIntentId, "failed");
            } else if (event.type == "charge.refunded") {
                models::PaymentRepository::updateStatusByStripeId(
                    event.paymentIntentId, "refunded");
            }
            
            res.code = 200;
            res.body = R"({"received": true})";
            
            return res;
        });
        
        // Get payment history
        CROW_ROUTE(app, "/api/payments/history")
        ([](const crow::request& req) {
            crow::response res;
            ::basma::middleware::SecurityHeaders::applyAll(res, true);
            
            auto claims = ::basma::middleware::AuthMiddleware::validateRequest(req);
            if (!claims) {
                res.code = 401;
                res.body = ::basma::middleware::AuthMiddleware::unauthorizedResponse();
                return res;
            }
            
            // Parse query parameters
            int limit = 50;
            int skip = 0;
            
            auto limitParam = req.url_params.get("limit");
            auto skipParam = req.url_params.get("skip");
            
            if (limitParam) limit = std::min(std::stoi(limitParam), 100);
            if (skipParam) skip = std::stoi(skipParam);
            
            auto payments = models::PaymentRepository::findByUserId(
                claims->userId, limit, skip);
            
            std::string json = R"({"payments": [)";
            for (size_t i = 0; i < payments.size(); ++i) {
                json += payments[i].toJson();
                if (i < payments.size() - 1) json += ",";
            }
            json += "]}";
            
            res.code = 200;
            res.body = json;
            
            return res;
        });
    }
};

} // namespace routes
} // namespace basma
