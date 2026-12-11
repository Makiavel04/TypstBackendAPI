#pragma once

#include <drogon/HttpController.h>
#include <filesystem>
#include "services/projectRoom.h"

using namespace drogon;

class ProjectWorkspaceController : public drogon::HttpController<ProjectWorkspaceController>
{
  public:
    inline static const std::string HTTP_PREFIX = "/back/projects/{1:id}/workspace";
    inline static const std::filesystem::path PROJECTS_PATH = "data/projects";

    METHOD_LIST_BEGIN
    // use METHOD_ADD to add your custom processing function here;
    // METHOD_ADD(ProjectWorkspaceController::get, "/{2}/{1}", Get); // path is /ProjectWorkspaceController/{arg2}/{arg1}
    // METHOD_ADD(ProjectWorkspaceController::your_method_name, "/{1}/{2}/list", Get); // path is /ProjectWorkspaceController/{arg1}/{arg2}/list
    // ADD_METHOD_TO(ProjectWorkspaceController::your_method_name, "/absolute/path/{1}/{2}/list", Get); // path is /absolute/path/{arg1}/{arg2}/list
    ADD_METHOD_TO(ProjectWorkspaceController::getProjectTree, ProjectWorkspaceController::HTTP_PREFIX+"/tree", Get, "AuthFilter");
    ADD_METHOD_TO(ProjectWorkspaceController::getProjectFile, ProjectWorkspaceController::HTTP_PREFIX+"/file", Get, "AuthFilter"); // Paramètres GET : filename
    // ADD_METHOD_TO(, ProjectWorkspaceController::PREFIX+"/compile", Get); // Paramètres GET : type de rendu (HTML, PDF, etc.)
    ADD_METHOD_TO(ProjectWorkspaceController::createProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/create", Put, Options,"AuthFilter"); // Paramètre : filename, type (file/directory)
    ADD_METHOD_TO(ProjectWorkspaceController::deleteProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/delete", Delete, Options,"AuthFilter"); // Paramètre : fileId
    ADD_METHOD_TO(ProjectWorkspaceController::renameProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/rename", Post, Options,"AuthFilter"); // Paramètres : fileId, newFilename 
    ADD_METHOD_TO(ProjectWorkspaceController::moveProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/move", Post, Options,"AuthFilter"); // Paramètres : fileId, newPath 

    METHOD_LIST_END
    // your declaration of processing function maybe like this:
    // void get(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, int p1, std::string p2);
    // void your_method_name(const HttpRequestPtr& req, std::function<void (const HttpResponsePtr &)> &&callback, double p1, int p2) const;

    void getProjectTree(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);

    void getProjectFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);

    void createProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    void deleteProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    void renameProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    void moveProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);

    static bool checkPreconditon(const std::shared_ptr<ProjectRoom> room, int userId, int idProject, std::function<void (const drogon::HttpResponsePtr &)> callback);
};
