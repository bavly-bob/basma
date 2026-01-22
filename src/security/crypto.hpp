#pragma once

#include <string>
#include <random>
#include <sstream>
#include <iomanip>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>
#include <openssl/hmac.h>
#include <cstring>
#include <vector>
#include <stdexcept>

namespace basma {
namespace security {

/**
 * Cryptographic utilities for Basma Center Booking System
 * 
 * Security Features:
 * - bcrypt-style password hashing using PBKDF2-SHA256
 * - AES-256-GCM encryption for sensitive data
 * - Secure random token generation
 * - Constant-time comparison to prevent timing attacks
 */
class Crypto {
public:
    // Password hashing parameters
    static constexpr int PBKDF2_ITERATIONS = 100000;
    static constexpr int SALT_LENGTH = 16;
    static constexpr int HASH_LENGTH = 32;
    
    // AES-256-GCM parameters
    static constexpr int AES_KEY_LENGTH = 32;
    static constexpr int AES_IV_LENGTH = 12;
    static constexpr int AES_TAG_LENGTH = 16;
    
    /**
     * Hash a password using PBKDF2-SHA256
     * Returns: salt$iterations$hash (base64 encoded)
     */
    static std::string hashPassword(const std::string& password) {
        // Generate random salt
        unsigned char salt[SALT_LENGTH];
        if (RAND_bytes(salt, SALT_LENGTH) != 1) {
            throw std::runtime_error("Failed to generate random salt");
        }
        
        // Derive key using PBKDF2
        unsigned char hash[HASH_LENGTH];
        if (PKCS5_PBKDF2_HMAC(password.c_str(), static_cast<int>(password.length()),
                              salt, SALT_LENGTH,
                              PBKDF2_ITERATIONS,
                              EVP_sha256(),
                              HASH_LENGTH, hash) != 1) {
            throw std::runtime_error("PBKDF2 hashing failed");
        }
        
        // Format: salt$iterations$hash
        std::string saltB64 = base64Encode(salt, SALT_LENGTH);
        std::string hashB64 = base64Encode(hash, HASH_LENGTH);
        
        return saltB64 + "$" + std::to_string(PBKDF2_ITERATIONS) + "$" + hashB64;
    }
    
    /**
     * Verify a password against a stored hash
     * Uses constant-time comparison to prevent timing attacks
     */
    static bool verifyPassword(const std::string& password, const std::string& storedHash) {
        // Parse stored hash
        size_t firstDelim = storedHash.find('$');
        size_t secondDelim = storedHash.find('$', firstDelim + 1);
        
        if (firstDelim == std::string::npos || secondDelim == std::string::npos) {
            return false;
        }
        
        std::string saltB64 = storedHash.substr(0, firstDelim);
        int iterations = std::stoi(storedHash.substr(firstDelim + 1, secondDelim - firstDelim - 1));
        std::string hashB64 = storedHash.substr(secondDelim + 1);
        
        // Decode salt
        std::vector<unsigned char> salt = base64Decode(saltB64);
        std::vector<unsigned char> expectedHash = base64Decode(hashB64);
        
        // Compute hash of provided password
        unsigned char computedHash[HASH_LENGTH];
        if (PKCS5_PBKDF2_HMAC(password.c_str(), static_cast<int>(password.length()),
                              salt.data(), static_cast<int>(salt.size()),
                              iterations,
                              EVP_sha256(),
                              HASH_LENGTH, computedHash) != 1) {
            return false;
        }
        
        // Constant-time comparison
        return constantTimeCompare(computedHash, expectedHash.data(), HASH_LENGTH);
    }
    
    /**
     * Encrypt data using AES-256-GCM
     * Returns: iv$ciphertext$tag (base64 encoded)
     */
    static std::string encrypt(const std::string& plaintext, const std::string& key) {
        if (key.length() != AES_KEY_LENGTH) {
            throw std::runtime_error("Invalid key length for AES-256");
        }
        
        // Generate random IV
        unsigned char iv[AES_IV_LENGTH];
        if (RAND_bytes(iv, AES_IV_LENGTH) != 1) {
            throw std::runtime_error("Failed to generate IV");
        }
        
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        if (!ctx) {
            throw std::runtime_error("Failed to create cipher context");
        }
        
        std::vector<unsigned char> ciphertext(plaintext.length() + 16);
        unsigned char tag[AES_TAG_LENGTH];
        int len, ciphertext_len;
        
        try {
            if (EVP_EncryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) != 1) {
                throw std::runtime_error("EVP_EncryptInit_ex failed");
            }
            
            if (EVP_EncryptInit_ex(ctx, nullptr, nullptr, 
                                   reinterpret_cast<const unsigned char*>(key.c_str()), iv) != 1) {
                throw std::runtime_error("EVP_EncryptInit_ex key/iv failed");
            }
            
            if (EVP_EncryptUpdate(ctx, ciphertext.data(), &len,
                                  reinterpret_cast<const unsigned char*>(plaintext.c_str()),
                                  static_cast<int>(plaintext.length())) != 1) {
                throw std::runtime_error("EVP_EncryptUpdate failed");
            }
            ciphertext_len = len;
            
            if (EVP_EncryptFinal_ex(ctx, ciphertext.data() + len, &len) != 1) {
                throw std::runtime_error("EVP_EncryptFinal_ex failed");
            }
            ciphertext_len += len;
            
            if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_GET_TAG, AES_TAG_LENGTH, tag) != 1) {
                throw std::runtime_error("Failed to get tag");
            }
            
            EVP_CIPHER_CTX_free(ctx);
        } catch (...) {
            EVP_CIPHER_CTX_free(ctx);
            throw;
        }
        
        ciphertext.resize(ciphertext_len);
        
        // Format: iv$ciphertext$tag
        return base64Encode(iv, AES_IV_LENGTH) + "$" +
               base64Encode(ciphertext.data(), ciphertext_len) + "$" +
               base64Encode(tag, AES_TAG_LENGTH);
    }
    
    /**
     * Decrypt data using AES-256-GCM
     */
    static std::string decrypt(const std::string& encryptedData, const std::string& key) {
        if (key.length() != AES_KEY_LENGTH) {
            throw std::runtime_error("Invalid key length for AES-256");
        }
        
        // Parse encrypted data
        size_t firstDelim = encryptedData.find('$');
        size_t secondDelim = encryptedData.find('$', firstDelim + 1);
        
        if (firstDelim == std::string::npos || secondDelim == std::string::npos) {
            throw std::runtime_error("Invalid encrypted data format");
        }
        
        std::vector<unsigned char> iv = base64Decode(encryptedData.substr(0, firstDelim));
        std::vector<unsigned char> ciphertext = base64Decode(
            encryptedData.substr(firstDelim + 1, secondDelim - firstDelim - 1));
        std::vector<unsigned char> tag = base64Decode(encryptedData.substr(secondDelim + 1));
        
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        if (!ctx) {
            throw std::runtime_error("Failed to create cipher context");
        }
        
        std::vector<unsigned char> plaintext(ciphertext.size());
        int len, plaintext_len;
        
        try {
            if (EVP_DecryptInit_ex(ctx, EVP_aes_256_gcm(), nullptr, nullptr, nullptr) != 1) {
                throw std::runtime_error("EVP_DecryptInit_ex failed");
            }
            
            if (EVP_DecryptInit_ex(ctx, nullptr, nullptr,
                                   reinterpret_cast<const unsigned char*>(key.c_str()),
                                   iv.data()) != 1) {
                throw std::runtime_error("EVP_DecryptInit_ex key/iv failed");
            }
            
            if (EVP_DecryptUpdate(ctx, plaintext.data(), &len,
                                  ciphertext.data(), static_cast<int>(ciphertext.size())) != 1) {
                throw std::runtime_error("EVP_DecryptUpdate failed");
            }
            plaintext_len = len;
            
            if (EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_GCM_SET_TAG, AES_TAG_LENGTH,
                                    const_cast<unsigned char*>(tag.data())) != 1) {
                throw std::runtime_error("Failed to set tag");
            }
            
            if (EVP_DecryptFinal_ex(ctx, plaintext.data() + len, &len) != 1) {
                EVP_CIPHER_CTX_free(ctx);
                throw std::runtime_error("Decryption failed - authentication error");
            }
            plaintext_len += len;
            
            EVP_CIPHER_CTX_free(ctx);
        } catch (...) {
            EVP_CIPHER_CTX_free(ctx);
            throw;
        }
        
        return std::string(reinterpret_cast<char*>(plaintext.data()), plaintext_len);
    }
    
    /**
     * Generate a cryptographically secure random token
     */
    static std::string generateSecureToken(size_t length = 32) {
        std::vector<unsigned char> buffer(length);
        if (RAND_bytes(buffer.data(), static_cast<int>(length)) != 1) {
            throw std::runtime_error("Failed to generate secure token");
        }
        return bytesToHex(buffer.data(), length);
    }
    
    /**
     * Generate a CSRF token
     */
    static std::string generateCSRFToken() {
        return generateSecureToken(32);
    }
    
    /**
     * SHA-256 hash
     */
    static std::string sha256(const std::string& input) {
        unsigned char hash[SHA256_DIGEST_LENGTH];
        SHA256(reinterpret_cast<const unsigned char*>(input.c_str()), 
               input.length(), hash);
        return bytesToHex(hash, SHA256_DIGEST_LENGTH);
    }

    /**
     * Compute HMAC-SHA256
     * Returns: hex string
     */
    static std::string hmacSha256(const std::string& key, const std::string& data) {
        unsigned char hash[EVP_MAX_MD_SIZE];
        unsigned int len = 0;
        
        HMAC(EVP_sha256(),
             key.c_str(), static_cast<int>(key.length()),
             reinterpret_cast<const unsigned char*>(data.c_str()),
             data.length(),
             hash, &len);
             
        return bytesToHex(hash, len);
    }

private:
    /**
     * Constant-time comparison to prevent timing attacks
     */
    static bool constantTimeCompare(const unsigned char* a, const unsigned char* b, size_t length) {
        unsigned char result = 0;
        for (size_t i = 0; i < length; ++i) {
            result |= a[i] ^ b[i];
        }
        return result == 0;
    }
    
    /**
     * Base64 encoding
     */
    static std::string base64Encode(const unsigned char* data, size_t length) {
        static const char* chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        std::string result;
        result.reserve(((length + 2) / 3) * 4);
        
        for (size_t i = 0; i < length; i += 3) {
            unsigned int n = static_cast<unsigned int>(data[i]) << 16;
            if (i + 1 < length) n |= static_cast<unsigned int>(data[i + 1]) << 8;
            if (i + 2 < length) n |= static_cast<unsigned int>(data[i + 2]);
            
            result += chars[(n >> 18) & 0x3F];
            result += chars[(n >> 12) & 0x3F];
            result += (i + 1 < length) ? chars[(n >> 6) & 0x3F] : '=';
            result += (i + 2 < length) ? chars[n & 0x3F] : '=';
        }
        
        return result;
    }
    
    /**
     * Base64 decoding
     */
    static std::vector<unsigned char> base64Decode(const std::string& encoded) {
        static const int decode[] = {
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
            -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,62,-1,-1,-1,63,
            52,53,54,55,56,57,58,59,60,61,-1,-1,-1,-1,-1,-1,
            -1, 0, 1, 2, 3, 4, 5, 6, 7, 8, 9,10,11,12,13,14,
            15,16,17,18,19,20,21,22,23,24,25,-1,-1,-1,-1,-1,
            -1,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,
            41,42,43,44,45,46,47,48,49,50,51,-1,-1,-1,-1,-1
        };
        
        std::vector<unsigned char> result;
        result.reserve(encoded.length() * 3 / 4);
        
        unsigned int buffer = 0;
        int bits = 0;
        
        for (char c : encoded) {
            if (c == '=') break;
            if (c < 0 || decode[static_cast<unsigned char>(c)] == -1) continue;
            
            buffer = (buffer << 6) | decode[static_cast<unsigned char>(c)];
            bits += 6;
            
            if (bits >= 8) {
                bits -= 8;
                result.push_back(static_cast<unsigned char>((buffer >> bits) & 0xFF));
            }
        }
        
        return result;
    }
    
    /**
     * Convert bytes to hex string
     */
    static std::string bytesToHex(const unsigned char* data, size_t length) {
        std::ostringstream ss;
        ss << std::hex << std::setfill('0');
        for (size_t i = 0; i < length; ++i) {
            ss << std::setw(2) << static_cast<int>(data[i]);
        }
        return ss.str();
    }
};

} // namespace security
} // namespace basma
