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

# Target Windows API level: default to Windows 10 (0x0A00). Change if you need older.
# This is passed as a preprocessor definition to compiler toolchains.
add_compile_definitions(_WIN32_WINNT=0x0A00)

# Enable SSL support in Crow
add_compile_definitions(CROW_ENABLE_SSL)

# Find required packages (vcpkg toolchain will set search paths)
find_package(OpenSSL REQUIRED)
find_package(CURL REQUIRED)

# Crow (installed via vcpkg) - prefer the config package if available
find_package(Crow CONFIG QUIET) # vcpkg may provide Crow::Crow

# MongoDB C++ Driver
find_package(mongocxx CONFIG REQUIRED)
find_package(bsoncxx CONFIG REQUIRED)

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

# Include directories:
# - source dirs (existing)
# - CONFIG header dir (source or generated in build)
# - also prefer generated config in build dir so we don't commit secrets to git
target_include_directories(basma_server PRIVATE
    ${CMAKE_SOURCE_DIR}                # Allows including "config/config.hpp" relative to root
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/vendor
)

# If vcpkg provided Crow, link its target. Otherwise the project can still include Crow headers.
if (TARGET Crow::Crow)
    target_link_libraries(basma_server PRIVATE Crow::Crow)
endif()

target_link_libraries(basma_server PRIVATE
    OpenSSL::SSL
    OpenSSL::Crypto
    CURL::libcurl
    mongo::mongocxx_shared
    mongo::bsoncxx_shared
)

# If you want to generate a config header from a template:
# - put a file at config/config.hpp.in with tokens like @MONGO_URI@ etc.
# - set the variables below (or override via -D on the cmake command line)
# CMake will then produce build/config/config.hpp which is on the include path above.
set(MONGO_URI "mongodb://localhost:27017")
set(STRIPE_API_KEY "REPLACE_ME")
set(SERVER_PORT "8080")

if(EXISTS "${CMAKE_SOURCE_DIR}/config/config.hpp.in")
    configure_file(
        "${CMAKE_SOURCE_DIR}/config/config.hpp.in"
        "${CMAKE_BINARY_DIR}/config/config.hpp"
        @ONLY
    )
else()
    # If a literal header is in source/config, that will be used (no generation)
    message(STATUS "No config/config.hpp.in found; expecting config/config.hpp in source or to be added manually.")
endif()

# Copy public files to build directory
if (EXISTS "${CMAKE_SOURCE_DIR}/public")
    file(COPY ${CMAKE_SOURCE_DIR}/public DESTINATION ${CMAKE_BINARY_DIR})
endif()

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
