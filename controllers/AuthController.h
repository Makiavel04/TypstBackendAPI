#pragma once
#include <drogon/HttpController.h>

class AuthController : public drogon::HttpController<AuthController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(AuthController::registerUser, "/back/register", drogon::Post);
    ADD_METHOD_TO(AuthController::loginUser, "/back/login", drogon::Post);
    ADD_METHOD_TO(AuthController::logoutUser, "/back/logout", drogon::Post);
    ADD_METHOD_TO(AuthController::isUserAuthenticated, "/back/auth/check", drogon::Get);
    METHOD_LIST_END

    /**
     * @brief Registers a new user.
     * 
     * Route: POST /back/register.
     * 
     * @par Body parameters:
     * - username (string): The desired username for the new user.
     * - password (string): The desired password for the new user.
     */
    void registerUser(const drogon::HttpRequestPtr &req,
                      std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Logs in an existing user.
     * 
     * Route: POST /back/login.
     * 
     *  @par Body parameters:
     * - username (string): The username of the user attempting to log in.
     * - password (string): The password of the user attempting to log in.
     */
    void loginUser(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Logs out the currently authenticated user.
     *
     * Route: POST /back/logout.
     */
    void logoutUser(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Checks if the user is currently authenticated.
     * 
     * Route: GET /back/auth/check.
     */
    void isUserAuthenticated(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    
};