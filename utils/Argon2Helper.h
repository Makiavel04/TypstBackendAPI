#pragma once
#include <argon2.h>
#include <random>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>

/**
 * @brief Helper class for hashing passwords using argon2id.
 *
 * Can generate the hash of a string and can verify if an hash is the hashed version of a string.
 *
 */
class Argon2Helper
{
public:
    static std::string hashPassword(const std::string &password);

    static bool verifyPassword(const std::string &password, const std::string &encodedHash);
};