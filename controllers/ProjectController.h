#pragma once
#include <drogon/HttpController.h>
#include <string>

class ProjectController : public drogon::HttpController<ProjectController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProjectController::createProject, "/back/projects/create", drogon::Post, "AuthFilter");
    ADD_METHOD_TO(ProjectController::deleteProject, "/back/projects/{idProject}/delete", drogon::Delete, "AuthFilter");
    ADD_METHOD_TO(ProjectController::getProjectsForUser, "/back/projects/list", drogon::Get, "AuthFilter");
    ADD_METHOD_TO(ProjectController::getUsersForProject, "/back/projects/{idProject}/users", drogon::Get, "AuthFilter");
    ADD_METHOD_TO(ProjectController::exportOutput, "/back/projects/{idProject}/export", drogon::Get, "AuthFilter");
    METHOD_LIST_END

    void createProject(const drogon::HttpRequestPtr &req,
                       std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void deleteProject(const drogon::HttpRequestPtr &req,
                       std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                       int idProject);

    void getProjectsForUser(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void getUsersForProject(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject);

    void exportOutput(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                          int idProject);    
                          
    

private: 
    inline static const std::filesystem::path PROJECTS_PATH = "data/projects";
    inline static const std::filesystem::path EXPORTS_PATH = "data/exports";
    inline static const std::filesystem::path EXPORT_FILE = "project.pdf";
};