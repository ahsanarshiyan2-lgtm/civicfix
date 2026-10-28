#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace auth {

/**
 * @brief Computes standard SHA-256 hash of any input string.
 * @param input Raw input text.
 * @return 64-character lowercase hexadecimal hash string.
 */
std::string sha256(const std::string& input);

/**
 * @brief Generates cryptographically strong random hexadecimal salt.
 * @param length_bytes Number of random bytes (default 16 bytes = 32 hex chars).
 * @return Hexadecimal salt string.
 */
std::string generate_salt(size_t length_bytes = 16);

/**
 * @brief Generates a cryptographically strong session token.
 * @param length_bytes Number of random bytes (default 32 bytes = 64 hex chars).
 * @return Hexadecimal session token.
 */
std::string generate_session_token(size_t length_bytes = 32);

/**
 * @brief Hashes a plain password with salt using SHA-256.
 * Multiple rounds of salted hashing are performed for security.
 */
std::string hash_password(const std::string& password, const std::string& salt);

/**
 * @brief Verifies whether candidate password matches the stored hash.
 */
bool verify_password(const std::string& candidate_password,
                     const std::string& salt,
                     const std::string& stored_hash);

} // namespace auth
