cmake_minimum_required(VERSION 3.16)
project(BasmaCenterBooking VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Security-focused compiler flags
if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(
        -Wall -Wextra -Wpedantic
        -fstack-protector-strong
        -D_FORTIFY_SOURCE=2
        -Wformat -Wformat-security
    )
endif()

if(MSVC)
    add_compile_options(/W4 /GS /DYNAMICBASE /NXCOMPAT)
endif()

# Find required packages
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)

# Crow is header-only, we include it directly
# For production, use vcpkg or download Crow headers

# MongoDB C++ Driver
find_package(mongocxx CONFIG REQUIRED)
find_package(bsoncxx CONFIG REQUIRED)

# JWT-CPP (header-only)
# find_package(jwt-cpp CONFIG REQUIRED)

# Source files
set(SOURCES
    src/main.cpp
    src/security/crypto.cpp
    src/security/jwt_handler.cpp
    src/security/input_validator.cpp
    src/middleware/rate_limiter.cpp
    src/database/db_connection.cpp
    src/models/user.cpp
    src/models/booking.cpp
    src/models/payment.cpp
    src/routes/auth_routes.cpp
    src/routes/user_routes.cpp
    src/routes/booking_routes.cpp
    src/routes/payment_routes.cpp
    src/routes/admin_routes.cpp
    src/services/stripe_service.cpp
)

add_executable(basma_server ${SOURCES})

target_include_directories(basma_server PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/vendor
)

target_link_libraries(basma_server PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    mongo::mongocxx_shared
    mongo::bsoncxx_shared
)

# Copy public files to build directory
file(COPY ${CMAKE_SOURCE_DIR}/public DESTINATION ${CMAKE_BINARY_DIR})

# Tests
option(BUILD_TESTS "Build test suite" OFF)
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest CONFIG REQUIRED)
    
    add_executable(basma_tests
        tests/test_auth.cpp
        tests/test_booking.cpp
        tests/test_security.cpp
    )
    
    target_link_libraries(basma_tests PRIVATE
        GTest::gtest
        GTest::gtest_main
    )
    
    add_test(NAME BasmaTests COMMAND basma_tests)
endif()
