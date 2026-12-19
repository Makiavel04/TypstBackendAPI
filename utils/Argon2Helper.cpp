#include "utils/Argon2Helper.h"

std::string Argon2Helper::hashPassword(const std::string &password)
{
    // OWASP baseline defaults
    uint32_t t_cost = 2;
    uint32_t m_cost = 19456;
    uint32_t parallelism = 1;
    size_t hash_len = 32;
    size_t salt_len = 16;

    std::vector<uint8_t> salt(salt_len);
    std::random_device rd;
    for (size_t i = 0; i < salt_len; ++i)
    {
        salt[i] = static_cast<uint8_t>(rd());
    }

    size_t encoded_len = argon2_encodedlen(t_cost, m_cost, parallelism,
                                           salt_len, hash_len, Argon2_id);
    std::string encoded(encoded_len, '\0');

    int result = argon2id_hash_encoded(
        t_cost,
        m_cost,
        parallelism,
        password.data(), password.size(),
        salt.data(), salt.size(),
        hash_len,
        encoded.data(), encoded_len);

    if (result != ARGON2_OK)
    {
        throw std::runtime_error(argon2_error_message(result));
    }

    encoded.resize(std::strlen(encoded.c_str()));
    return encoded;
}

bool Argon2Helper::verifyPassword(const std::string &password, const std::string &encodedHash){
    int result = argon2id_verify(encodedHash.c_str(), password.data(), password.size());
    return result == ARGON2_OK;
}