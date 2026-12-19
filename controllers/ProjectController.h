#pragma once
#include <drogon/HttpController.h>
#include <string>

/**
 * @brief Controller for handling project-related HTTP requests.
 */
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

    /**
     * @brief Creates a new project.
     * 
     * Route: POST /back/projects/create (filter: `AuthFilter`).
     * 
     * @par Body parameters:
     * - projectName (string): The name of the new project.
     */
    void createProject(const drogon::HttpRequestPtr &req,
                       std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Deletes a project.
     *
     * Route: DELETE /back/projects/{idProject}/delete (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project to delete.
     */
    void deleteProject(const drogon::HttpRequestPtr &req,
                       std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                       int idProject);
    /**
     * @brief Retrieves the list of projects for the authenticated user.
     * 
     * Route: GET /back/projects/list (filter: `AuthFilter`).
     */
    void getProjectsForUser(const drogon::HttpRequestPtr &req,
                            std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Retrieves the list of users for a specific project.
     *
     * Route: GET /back/projects/{idProject}/users (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to retrieve the users
     */
    void getUsersForProject(const drogon::HttpRequestPtr &req,
                            std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject);

    /**
     * @brief Exports the output of a specific project.
     * 
     * Route: GET /back/projects/{idProject}/export (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to export the output.
     */
    void exportOutput(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                          int idProject);    
};