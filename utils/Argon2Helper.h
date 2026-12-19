#pragma once
#include <argon2.h>
#include <random>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstring>

class Argon2Helper
{
public:
    static std::string hashPassword(const std::string &password);

    static bool verifyPassword(const std::string &password, const std::string &encodedHash);
};