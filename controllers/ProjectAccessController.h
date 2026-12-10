#pragma once
#include <drogon/HttpController.h>
#include <string>

class ProjectAccessController : public drogon::HttpController<ProjectAccessController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProjectAccessController::setProjectAccess, "/back/projects/{idProject}/access/update", drogon::Post, "AuthFilter");
    ADD_METHOD_TO(ProjectAccessController::revokeAccess, "/back/projects/{idProject}/access/revoke", drogon::Delete, "AuthFilter");
    ADD_METHOD_TO(ProjectAccessController::getUsersFromPattern, "/back/projects/access/users/search", drogon::Get, "AuthFilter");

    METHOD_LIST_END

    void setProjectAccess(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                          int idProject);

    void revokeAccess(const drogon::HttpRequestPtr &req,
                      std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                      int idProject);

    void getUsersFromPattern(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback);

};