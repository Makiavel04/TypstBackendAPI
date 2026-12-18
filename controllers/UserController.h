#pragma once

#include <drogon/HttpController.h>

using namespace drogon;

/**
 * @brief Controller for handling user-related HTTP requests.
 */
class UserController : public drogon::HttpController<UserController>
{
  public:
    METHOD_LIST_BEGIN
    
    ADD_METHOD_TO(UserController::getUsersFromPattern, "/back/users/search", drogon::Get, "AuthFilter");

    METHOD_LIST_END

    /**
     * @brief Handles the HTTP GET request to search for users based on a pattern.
     * 
     * Route: GET /back/users/search (filter: `AuthFilter`).
     *
     * @par Query parameters:
     * - pattern (string, required): pattern to search usernames.
     */
    void getUsersFromPattern(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback);
};
