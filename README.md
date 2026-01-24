# Basma Center Sohag - Secure Booking Platform

<div align="center">

**سنتر د. بسمة جميل سوهاج**  
*للعلاج الطبيعي والتغذية العلاجية*

A professional, secure, and scalable online booking and payment platform for health and wellness services.

[View Documentation](#table-of-contents) • [Getting Started](#getting-started) • [Architecture](#architecture)

</div>

---

## Table of Contents

- [Overview](#overview)
- [Features](#features)
- [Technology Stack](#technology-stack)
- [System Architecture](#system-architecture)
- [Project Structure](#project-structure)
- [Getting Started](#getting-started)
- [Configuration](#configuration)
- [Database Setup](#database-setup)
- [Building & Running](#building--running)
- [API Endpoints](#api-endpoints)
- [Security Features](#security-features)
- [Development Guide](#development-guide)
- [Troubleshooting](#troubleshooting)
- [Contributing](#contributing)
- [License](#license)

---

## Overview

This is a professional-grade online booking and payment system for **Basma Center Sohag** (سنتر د بسمة جميل سوهاج), a health and wellness center specializing in:

- 🏥 Physical Therapy (العلاج الطبيعي)
- ⚖️ Weight Management (إدارة الوزن)
- 🥗 Nutrition Consulting (استشارة التغذية)
- 🏃 Rehabilitation (إعادة التأهيل)
- 📋 Custom Diet Plans (نظام غذائي)

The system enables patients to book appointments online, make secure payments, and manage their health records through an intuitive dashboard, while providing administrators with comprehensive management tools.

---

## Features

### Core Functionality
- ✅ **User Management** - Registration, authentication, and profile management
- ✅ **Booking System** - Online appointment booking with availability management
- ✅ **Receptionist Booking** - In-person booking by staff members
- ✅ **Payment Integration** - Secure online payments via Stripe
- ✅ **User Dashboard** - Booking history, appointments, and account settings
- ✅ **Admin Panel** - Comprehensive staff management and analytics
- ✅ **Multi-language Support** - Arabic and English interface
- ✅ **Responsive Design** - Works on desktop, tablet, and mobile devices

### Security Features
- 🔒 **HTTPS/TLS** - All communications encrypted (SSL/TLS 1.2+)
- 🔐 **Password Security** - PBKDF2-SHA256 with 100,000 iterations
- 🛡️ **CSRF Protection** - Double-submit cookie pattern
- ⏱️ **Rate Limiting** - Brute-force attack prevention
- 🔑 **JWT Authentication** - Secure, stateless token-based authentication
- 🚫 **XSS Prevention** - Content Security Policy + input sanitization
- 💳 **PCI DSS Compliance** - No card data stored locally (Stripe handles all payment data)
- 🔏 **Account Lockout** - Protection against credential stuffing attacks
- 📋 **Input Validation** - Server-side validation for all user inputs
- 🔓 **CORS Protection** - Strict cross-origin request policies

---

## Technology Stack

| Layer | Technology |
|-------|------------|
| **Frontend** | HTML5, CSS3, JavaScript (ES6+) |
| **Backend** | C++ 17 with Crow Web Framework |
| **Database** | MongoDB (NoSQL) |
| **API Server** | HTTPS/REST API |
| **Payments** | Stripe Elements + Payment Intent API |
| **Security** | OpenSSL, JWT, PBKDF2, bcrypt algorithms |
| **Build System** | CMake 3.16+ |
| **Compiler** | MSVC 2019+ or GCC/Clang |

---

## System Architecture

```
┌─────────────────────────────────────────────────────────────┐
│                       Client Layer                          │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐      │
│  │   Login      │  │  Dashboard   │  │    Admin     │      │
│  │   Page       │  │   (User)     │  │    Panel     │      │
│  └──────────────┘  └──────────────┘  └──────────────┘      │
└─────────────────────────────────────────────────────────────┘
                              │
                    HTTPS/REST API Layer
                              │
┌─────────────────────────────────────────────────────────────┐
│                   Middleware Layer                          │
│  ┌─────────────────────────────────────────────────────┐   │
│  │ Security Headers │ CSRF │ Rate Limit │ Auth Check  │   │
│  └─────────────────────────────────────────────────────┘   │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                    Route Handlers                           │
│  ┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐  ┌──────┐        │
│  │ Auth │  │ User │  │Book. │  │Paym. │  │Admin │        │
│  └──────┘  └──────┘  └──────┘  └──────┘  └──────┘        │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                   Services & Models                         │
│  ┌────────────────┐  ┌──────────────┐  ┌──────────────┐   │
│  │ Stripe Service │  │ JWT Handler  │  │ Crypto Util  │   │
│  └────────────────┘  └──────────────┘  └──────────────┘   │
└─────────────────────────────────────────────────────────────┘
                              │
┌─────────────────────────────────────────────────────────────┐
│                   Data Layer (MongoDB)                      │
│  ┌──────────────┐  ┌──────────────┐  ┌──────────────┐     │
│  │    Users     │  │   Bookings   │  │   Payments   │     │
│  └──────────────┘  └──────────────┘  └──────────────┘     │
└─────────────────────────────────────────────────────────────┘
```

---

## Project Structure

```
basma/
├── src/                          # Source code
│   ├── main.cpp                  # Server entry point
│   ├── database/                 # Database operations
│   │   ├── db_connection.hpp/cpp # MongoDB connection & queries
│   ├── middleware/               # HTTP middleware
│   │   ├── auth_middleware.hpp   # JWT authentication
│   │   ├── csrf_protection.hpp   # CSRF token validation
│   │   ├── rate_limiter.hpp/cpp  # Request rate limiting
│   │   └── security_headers.hpp  # Security HTTP headers
│   ├── models/                   # Data models
│   │   ├── user.hpp/cpp          # User model & operations
│   │   ├── booking.hpp/cpp       # Booking model & operations
│   │   └── payment.hpp/cpp       # Payment model & operations
│   ├── routes/                   # API route handlers
│   │   ├── auth_routes.hpp/cpp   # Auth endpoints (login, register, logout)
│   │   ├── user_routes.hpp/cpp   # User endpoints (profile, settings)
│   │   ├── booking_routes.hpp/cpp # Booking endpoints (create, update, cancel)
│   │   ├── payment_routes.hpp/cpp # Payment endpoints (Stripe integration)
│   │   └── admin_routes.hpp/cpp  # Admin endpoints (management, analytics)
│   ├── security/                 # Security utilities
│   │   ├── crypto.hpp/cpp        # Password hashing, encryption
│   │   ├── jwt_handler.hpp/cpp   # JWT token generation & validation
│   │   └── input_validator.hpp/cpp # Input validation & sanitization
│   └── services/
│       └── stripe_service.hpp/cpp # Stripe payment integration
├── public/                       # Static web files
│   ├── index.html               # Home/landing page
│   ├── login.html               # Login form
│   ├── register.html            # Registration form
│   ├── dashboard.html           # User dashboard
│   ├── booking.html             # Booking form
│   ├── profile.html             # User profile
│   ├── admin/
│   │   └── index.html           # Admin dashboard
│   ├── css/
│   │   └── styles.css           # Main stylesheet
│   └── js/
│       ├── api.js               # API client utility
│       ├── auth.js              # Authentication functions
│       └── validation.js        # Client-side validation
├── config/
│   └── config.hpp               # Configuration management
├── build/                       # CMake build output
├── CMakeLists.txt              # CMake configuration
├── build.ps1                   # Build script (Windows)
├── run.ps1                     # Run script (Windows)
└── README.md                   # This file
```

---

## Getting Started

### Prerequisites

- **Windows 10 or later** (primary target OS)
- **Visual Studio 2019+** or GCC 9+ / Clang 10+
- **CMake 3.16+**
- **MongoDB** (locally or remote)
- **Git**
- **vcpkg** (for C++ package management)

### Quick Start

#### 1. Clone the Repository

```bash
git clone https://github.com/yourusername/basma-booking.git
cd basma
```

#### 2. Install Dependencies (vcpkg)

```bash
# If you don't have vcpkg, install it:
git clone https://github.com/Microsoft/vcpkg.git
cd vcpkg
.\bootstrap-vcpkg.bat

# Install required packages:
.\vcpkg install crow:x64-windows openssl:x64-windows curl:x64-windows mongocxx:x64-windows bsoncxx:x64-windows
```

#### 3. Configure Environment Variables

Create a `.env` file or set system environment variables:

```env
# Server Configuration
SERVER_PORT=8443
SERVER_HOST=0.0.0.0

# TLS/SSL Certificates
TLS_CERT_PATH=path/to/cert.pem
TLS_KEY_PATH=path/to/key.pem

# Database
MONGODB_URI=mongodb://localhost:27017
MONGODB_DB_NAME=basma_center

# Stripe Payment
STRIPE_SECRET_KEY=sk_test_your_stripe_key
STRIPE_PUBLIC_KEY=pk_test_your_stripe_key

# JWT
JWT_SECRET=your_very_secure_jwt_secret_key_here
JWT_EXPIRY=86400  # 24 hours in seconds

# Security
CSRF_TOKEN_EXPIRY=3600
RATE_LIMIT_REQUESTS=100
RATE_LIMIT_WINDOW=60  # seconds
```

#### 4. Build the Project

**Using the build script (Windows):**

```powershell
.\build.ps1
```

**Or manually with CMake:**

```bash
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake"
cmake --build . --config Release
```

#### 5. Generate SSL/TLS Certificates (Development)

```bash
# Generate self-signed certificate for development:
openssl req -x509 -newkey rsa:4096 -keyout server.key -out server.crt -days 365 -nodes
```

#### 6. Start the Server

**Using the run script:**

```powershell
.\run.ps1
```

**Or directly:**

```bash
cd build/Release
.\basma_server.exe
```

The server will start on `https://localhost:8443`

---

## Configuration

### Environment Variables

All sensitive configuration is managed through environment variables. See the `.env` section above for all available options.

### Security Configuration

Edit [config/config.hpp](config/config.hpp) to adjust:

- **JWT expiry times** - Default: 24 hours
- **CSRF token expiry** - Default: 1 hour
- **Rate limit thresholds** - Default: 100 requests per 60 seconds
- **Password hashing iterations** - Default: 100,000 iterations (PBKDF2)
- **TLS versions** - Default: TLS 1.2+

### Database Indexes

Indexes are automatically created on server startup. Key indexes include:

- `users.email` (unique)
- `bookings.user_id`
- `bookings.appointment_date`
- `payments.user_id`
- `payments.stripe_payment_id`

---

## Database Setup

### MongoDB Installation

**On Windows:**

1. Download MongoDB Community Edition from https://www.mongodb.com/try/download/community
2. Run the installer
3. MongoDB will run as a Windows service

**Using Docker:**

```bash
docker run -d -p 27017:27017 --name mongodb mongo:latest
```

### Database Schema

#### Users Collection

```json
{
  "_id": ObjectId,
  "email": "user@example.com",
  "password_hash": "pbkdf2$...",
  "full_name": "User Name",
  "phone": "+20xxxxxxxxx",
  "role": "user",  // or "admin", "receptionist"
  "is_active": true,
  "created_at": ISODate,
  "last_login": ISODate
}
```

#### Bookings Collection

```json
{
  "_id": ObjectId,
  "user_id": ObjectId,
  "service": "physical_therapy",
  "appointment_date": ISODate,
  "duration_minutes": 60,
  "notes": "Patient notes...",
  "status": "confirmed",  // or "pending", "cancelled"
  "created_at": ISODate,
  "updated_at": ISODate
}
```

#### Payments Collection

```json
{
  "_id": ObjectId,
  "user_id": ObjectId,
  "booking_id": ObjectId,
  "amount": 100.00,
  "currency": "EGP",
  "stripe_payment_id": "pi_...",
  "status": "succeeded",  // or "pending", "failed"
  "created_at": ISODate
}
```

---

## Building & Running

### Development Build

```bash
cmake .. -DCMAKE_BUILD_TYPE=Debug
cmake --build . --config Debug
```

### Release Build

```bash
cmake .. -DCMAKE_BUILD_TYPE=Release
cmake --build . --config Release
```

### Running Tests

```bash
# Build with tests enabled
cmake .. -DENABLE_TESTS=ON
cmake --build .

# Run tests
ctest --output-on-failure
```

### Troubleshooting Build Issues

See [Troubleshooting](#troubleshooting) section below.

---

## API Endpoints

### Authentication Routes

| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/auth/register` | User registration |
| POST | `/api/auth/login` | User login |
| POST | `/api/auth/logout` | User logout |
| POST | `/api/auth/refresh` | Refresh JWT token |
| POST | `/api/auth/forgot-password` | Request password reset |
| POST | `/api/auth/reset-password` | Reset password with token |

### User Routes

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/user/profile` | Get user profile |
| PUT | `/api/user/profile` | Update user profile |
| GET | `/api/user/bookings` | List user bookings |
| GET | `/api/user/payments` | List user payments |

### Booking Routes

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/bookings/available-slots` | Get available appointment slots |
| POST | `/api/bookings` | Create new booking |
| GET | `/api/bookings/{id}` | Get booking details |
| PUT | `/api/bookings/{id}` | Update booking |
| DELETE | `/api/bookings/{id}` | Cancel booking |

### Payment Routes

| Method | Endpoint | Description |
|--------|----------|-------------|
| POST | `/api/payments/create-intent` | Create Stripe payment intent |
| POST | `/api/payments/confirm` | Confirm payment |
| GET | `/api/payments/{id}` | Get payment details |
| POST | `/api/payments/webhook` | Stripe webhook handler |

### Admin Routes

| Method | Endpoint | Description |
|--------|----------|-------------|
| GET | `/api/admin/users` | List all users |
| GET | `/api/admin/bookings` | List all bookings |
| GET | `/api/admin/payments` | List all payments |
| GET | `/api/admin/analytics` | Get system analytics |
| POST | `/api/admin/staff/create` | Create staff member |
| DELETE | `/api/admin/users/{id}` | Delete user |

### Static Files

| Endpoint          | Purpose |
|----------         |---------|
| `/`               | Home page         |
| `/login`          | Login page        |
| `/register`       | Registration page |
| `/dashboard`      | User dashboard    |
| `/admin/`         | Admin panel       |
| `/css/styles.css` | Main stylesheet   |
| `/js/*`           | JavaScript files  |

---

## Security Features

### Password Security

- Passwords are hashed using **PBKDF2-SHA256** with 100,000 iterations
- Each password includes a unique salt
- Passwords are never stored in plain text
- Never transmitted over unencrypted connections

### JWT Tokens

- Tokens include user ID, email, role, and expiry
- Signed with HS256 algorithm
- Automatically refreshed via `/api/auth/refresh`
- Token expiry: 24 hours (configurable)

### CSRF Protection

- Double-submit cookie pattern
- Tokens rotated on login
- Validated on all state-changing requests (POST, PUT, DELETE)
- Expiry: 1 hour (configurable)

### Rate Limiting

- Per-IP rate limiting to prevent brute-force attacks
- Default: 100 requests per 60 seconds
- Applies to all endpoints
- Returns 429 (Too Many Requests) when limit exceeded

### Input Validation

- All user inputs validated server-side
- XSS prevention through HTML escaping
- SQL injection prevention through parameterized queries
- CSRF token validation

### HTTPS/TLS

- All connections use HTTPS with TLS 1.2+
- Self-signed certificates for development
- Production-ready certificate management
- HSTS header enforces HTTPS

### Security Headers

- **X-Content-Type-Options:** nosniff
- **X-Frame-Options:** DENY
- **X-XSS-Protection:** 1; mode=block
- **Content-Security-Policy:** restrictive default policy
- **Strict-Transport-Security:** enforces HTTPS

### Payment Security (PCI DSS Compliance)

- No credit card data stored locally
- Stripe Elements handles all card input
- Tokenized payments using Stripe Payment Intent API
- All payment data encrypted in transit
- Webhook signature verification

---

## Development Guide

### Adding a New Route

1. Create handler in appropriate routes file (e.g., `src/routes/booking_routes.cpp`)
2. Define route in main.cpp:

```cpp
CROW_ROUTE(app, "/api/endpoint").methods("POST"_method)
([](const crow::request& req) {
    // Handle request
    return crow::response(200, "Success");
});
```

3. Add middleware/security checks as needed
4. Implement error handling
5. Test thoroughly

### Adding a New Database Model

1. Create model files: `src/models/model_name.hpp` and `.cpp`
2. Define MongoDB operations (insert, update, delete, find)
3. Add database indexes in `db_connection.cpp`
4. Create corresponding routes and API endpoints

### Code Style

- Use C++ 17 features
- Follow Google C++ style guide
- Use meaningful variable names
- Comment complex logic
- No magic numbers - use constants
- Use RAII principles

### Testing

- Write unit tests for security functions
- Test all API endpoints
- Verify error handling
- Test with invalid/malicious inputs
- Load testing with multiple concurrent users

---

## Troubleshooting

### Build Issues

#### Error: "Could not find Crow"

```bash
# Make sure vcpkg packages are installed:
.\vcpkg install crow:x64-windows openssl:x64-windows curl:x64-windows
```

#### CMake Configuration Error

```bash
# Use correct vcpkg toolchain path:
cmake .. -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake" -G "Visual Studio 16 2019"
```

### Runtime Issues

#### Database Connection Error

- Verify MongoDB is running: `mongosh` should connect
- Check `MONGODB_URI` environment variable
- Ensure database credentials are correct
- Check firewall settings if MongoDB is remote

#### HTTPS/TLS Certificate Error

```
SSL: CERTIFICATE_VERIFY_FAILED
```

For development, this is normal with self-signed certificates. Options:

1. Disable certificate verification in development (not recommended for production)
2. Generate a proper certificate
3. Add certificate to your system's trusted root store

#### Port Already in Use

```bash
# Find process using port 8443:
netstat -ano | findstr :8443

# Kill the process:
taskkill /PID <PID> /F
```

#### Rate Limit Too Strict

Adjust in [config/config.hpp](config/config.hpp):

```cpp
RATE_LIMIT_REQUESTS = 200  // Increase from default 100
RATE_LIMIT_WINDOW = 120    // Increase from default 60
```

### Debug Mode

Enable debug logging:

```cpp
// In main.cpp or respective handlers
#define DEBUG 1

#ifdef DEBUG
    std::cout << "[DEBUG] Request received: " << req.url_params.get("param") << std::endl;
#endif
```

---

## Contributing

We welcome contributions! Please follow these guidelines:

1. **Fork the repository**
2. **Create a feature branch** (`git checkout -b feature/amazing-feature`)
3. **Commit changes** (`git commit -m 'Add amazing feature'`)
4. **Push to branch** (`git push origin feature/amazing-feature`)
5. **Open a Pull Request**

### Code Review Process

- All PRs require at least one review
- All tests must pass
- Security review required for auth/payment changes
- Documentation must be updated

---

## Deployment

### Production Checklist

- [ ] Environment variables configured securely
- [ ] SSL/TLS certificates from trusted CA installed
- [ ] MongoDB running on secure connection
- [ ] Firewall configured to allow only necessary ports
- [ ] Rate limiting appropriate for expected traffic
- [ ] Logging and monitoring set up
- [ ] Database backups configured
- [ ] Error notifications configured
- [ ] Load balancer configured (if needed)

### Deployment on Windows Server

```powershell
# Build release version
.\build.ps1

# Copy to server
Copy-Item -Path "build/Release/basma_server.exe" -Destination "C:\Services\basma\"

# Create Windows service (optional):
# Use NSSM (Non-Sucking Service Manager) or Task Scheduler
```

---

## Performance Optimization

- MongoDB queries use proper indexes
- Connection pooling for database connections
- Static files served with caching headers
- Rate limiting prevents resource exhaustion
- Middleware for request filtering

---

## Monitoring & Logging

Key metrics to monitor:

- API response times
- Database query performance
- Failed authentication attempts
- Payment success rate
- System resource usage (CPU, memory, disk)

---

## Support & Issues

For bugs and feature requests, please open an issue on GitHub with:

- Detailed description of the problem
- Steps to reproduce
- Expected vs. actual behavior
- Environment details (OS, CMake version, etc.)
- Relevant error logs

---

## License

This project is proprietary software for Basma Center Sohag. All rights reserved.

---

## Contact

**Basma Center Sohag**

- Website: [www.basma-center.com]
- Email: info@basma-center.com
- Phone: +20 (XXX) XXX-XXXX

---

<div align="center">

**Made with ❤️ for Basma Center Sohag**

سنتر د. بسمة جميل سوهاج للعلاج الطبيعي والتغذية العلاجية

</div>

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