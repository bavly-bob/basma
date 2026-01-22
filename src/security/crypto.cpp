#include "crypto.hpp"

// Implementation file - most functionality is in the header
// This file exists for any non-inline implementations if needed

namespace basma {
namespace security {

// Static constexpr definitions for older compilers
constexpr int Crypto::PBKDF2_ITERATIONS;
constexpr int Crypto::SALT_LENGTH;
constexpr int Crypto::HASH_LENGTH;
constexpr int Crypto::AES_KEY_LENGTH;
constexpr int Crypto::AES_IV_LENGTH;
constexpr int Crypto::AES_TAG_LENGTH;

} // namespace security
} // namespace basma
