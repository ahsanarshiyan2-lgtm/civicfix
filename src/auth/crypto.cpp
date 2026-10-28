#include "crypto.hpp"
#include "../../third_party/picosha2/picosha2.h"
#include <sstream>
#include <iomanip>
#include <random>

namespace auth {

std::string sha256(const std::string& input) {
    return picosha2::hash256_hex_string(input);
}

static std::string random_hex(size_t length_bytes) {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::uniform_int_distribution<uint32_t> dist(0, 255);

    std::ostringstream oss;
    for (size_t i = 0; i < length_bytes; ++i) {
        oss << std::hex << std::setw(2) << std::setfill('0') << dist(gen);
    }
    return oss.str();
}

std::string generate_salt(size_t length_bytes) {
    return random_hex(length_bytes);
}

std::string generate_session_token(size_t length_bytes) {
    return random_hex(length_bytes);
}

std::string hash_password(const std::string& password, const std::string& salt) {
    // Salted hashing using SHA-256 (picosha2)
    std::string current = salt + ":" + password;
    for (int i = 0; i < 1000; ++i) {
        current = picosha2::hash256_hex_string(current + salt);
    }
    return current;
}

bool verify_password(const std::string& candidate_password,
                     const std::string& salt,
                     const std::string& stored_hash) {
    std::string computed = hash_password(candidate_password, salt);
    if (computed.size() != stored_hash.size()) return false;

    // Constant-time comparison to prevent timing attacks
    int diff = 0;
    for (size_t i = 0; i < computed.size(); ++i) {
        diff |= (computed[i] ^ stored_hash[i]);
    }
    return diff == 0;
}

} // namespace auth
