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

    void registerUser(const drogon::HttpRequestPtr &req,
                      std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void loginUser(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void logoutUser(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void isUserAuthenticated(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    
};