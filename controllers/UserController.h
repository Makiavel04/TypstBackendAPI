#pragma once

#include <drogon/HttpController.h>

using namespace drogon;

class UserController : public drogon::HttpController<UserController>
{
  public:
    METHOD_LIST_BEGIN
    
    ADD_METHOD_TO(UserController::getUsersFromPattern, "/back/users/search", drogon::Get, "AuthFilter");

    METHOD_LIST_END

    void getUsersFromPattern(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback);
};
