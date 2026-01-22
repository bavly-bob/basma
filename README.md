# Basma Center Sohag - Secure Booking Platform

<div align="center">

**سنتر د. بسمة جميل سوهاج**  
*للعلاج الطبيعي والتغذية العلاجية*

A professional, secure, and scalable booking platform for health and wellness services.

</div>

## Overview

This is a secure online booking and payment system for **Basma Center Sohag** (سنتر د بسمة جميل سوهاج), a health and wellness center specializing in:

- 🏥 Physical Therapy (العلاج الطبيعي)
- ⚖️ Weight Management (إدارة الوزن)
- 🥗 Nutrition Consulting (استشارة التغذية)
- 🏃 Rehabilitation (إعادة التأهيل)
- 📋 Custom Diet Plans (نظام غذائي)

## Features

### Core Functionality
- ✅ User registration and authentication
- ✅ Online booking system
- ✅ In-person booking by receptionist
- ✅ Secure online payments via Stripe
- ✅ User dashboard with booking history
- ✅ Admin panel for staff

### Security Features
- 🔒 HTTPS/TLS - All communications encrypted
- 🔐 Password Security - PBKDF2-SHA256 with 100k iterations
- 🛡️ CSRF Protection - Double-submit cookie pattern
- ⏱️ Rate Limiting - Brute-force prevention
- 🔑 JWT Authentication - Secure token-based auth
- 🚫 XSS Prevention - Content Security Policy + input sanitization
- 💳 PCI DSS Compliant - No card data stored (Stripe handles it)
- 🔏 Account Lockout - Protection against credential stuffing

## Technology Stack

| Component | Technology |
|-----------|------------|
| Frontend | HTML5, CSS3, JavaScript (ES6+) |
| Backend | C++ with Crow Framework |
| Database | MongoDB (NoSQL) |
| Payments | Stripe Elements + API |
| Security | OpenSSL, JWT, bcrypt-style hashing |

## Prerequisites

- C++17 compatible compiler
- CMake 3.16+
- MongoDB 4.4+
- OpenSSL 1.1+

## Quick Start

1. Install dependencies with vcpkg
2. Copy `config/.env.example` to `config/.env` and fill in credentials
3. Build with CMake
4. Run `./build/basma_server`

## Contact

**Basma Center Sohag**
- 📍 El Kashif Street, Sohag, Egypt
- 📞 +20 100 633 6148