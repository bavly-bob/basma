---
description: Build and Run Basma Center Platform
---

# How to Run the Project

This guide will help you set up and run the Basma Center Booking Platform on Windows.

## Prerequisites

1.  **C++ Build Tools**: Install [Visual Studio 2022](https://visualstudio.microsoft.com/downloads/) with "Desktop development with C++" workload.
2.  **CMake**: Install from [cmake.org](https://cmake.org/download/) or via Visual Studio installer.
3.  **MongoDB**: Download and install [MongoDB Community Server](https://www.mongodb.com/try/download/community).
    *   Ensure it is running as a service.
4.  **vcpkg**: Microsoft's C++ package manager.

## Step 1: Install Dependencies (vcpkg)

If you haven't installed `vcpkg` yet:

```powershell
# 1. Clone vcpkg (e.g., to C:\vcpkg)
git clone https://github.com/microsoft/vcpkg.git C:\vcpkg

# 2. Bootstrap
cd C:\vcpkg
.\bootstrap-vcpkg.bat

# 3. Integrate with system (optional but recommended)
.\vcpkg integrate install

# 4. Set Environment Variable (Recommended)
$env:VCPKG_ROOT = "C:\vcpkg"
[System.Environment]::SetEnvironmentVariable("VCPKG_ROOT", "C:\vcpkg", "User")
```

Install the required packages:

```powershell
// turbo
C:\vcpkg\vcpkg install crow:x64-windows mongo-cxx-driver:x64-windows openssl:x64-windows curl:x64-windows
```

## Step 2: Configuration

1.  A `config/.env` file is required.
2.  If it doesn't exist, copy the template: `Copy-Item config/.env.example config/.env`
3.  **Edit `config/.env`** and fill in your details:
    *   `MONGODB_URI`: Usually `mongodb://localhost:27017`
    *   `STRIPE_SECRET_KEY`: Get this from your Stripe Dashboard (Test Mode).
    *   `JWT_SECRET`: Generate a long random string.

## Step 3: Build and Run

You can use the helper script `build.ps1` or run commands manually.

**Option A: Using Helper Script**

```powershell
# Installs dependencies check, configures, and builds
.\build.ps1
```

**Option B: Manual Commands**

```powershell
# Configure
cmake -B build -S . -DCMAKE_TOOLCHAIN_FILE="C:/vcpkg/scripts/buildsystems/vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows

# Build
cmake --build build --config Release
```

## Step 4: Start the Server

```powershell
# Run using the helper script (loads env vars automatically)
.\run.ps1

# Or run manually (ensure env vars are set)
.\build\Release\basma_server.exe
```

Access the website at: [https://localhost:8443](https://localhost:8443)
*(Note: You might need to accept the self-signed certificate warning if not using a valid cert)*
