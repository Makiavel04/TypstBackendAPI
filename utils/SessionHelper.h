#pragma once
#include <drogon/drogon.h>

/**
 * @brief Helper class for session operations.
 * 
 * It contains static methods to retrieve user information from the session associated with an HTTP request.
 */
class SessionHelper {
public:
    /**
     * @brief Retrieves the user ID from the session associated with the given HTTP request.
     * 
     * @param req The HTTP request from which to retrieve the session.
     * @return The user ID if present in the session; otherwise, returns -1.
     */
    static int getUserIdFromSession(const drogon::HttpRequestPtr &req);
};