#pragma once
#include <drogon/HttpController.h>

/**
 * @brief Controller for handling project access-related HTTP requests.
 */
class ProjectAccessController : public drogon::HttpController<ProjectAccessController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProjectAccessController::setProjectAccess, "/back/projects/{idProject}/access/update", drogon::Post, "AuthFilter");
    ADD_METHOD_TO(ProjectAccessController::revokeAccess, "/back/projects/{idProject}/access/revoke", drogon::Delete, "AuthFilter");

    METHOD_LIST_END

    /**
     * @brief Sets the access permissions for a specific user on a project.
     * 
     * Route: POST /back/projects/{idProject}/access/update (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to set access permissions
     * 
     * @par Body parameters:
     * - targetUser (int): The ID of the user for whom to set access permissions
     * - canWrite (bool): A boolean indicating whether the user should have write access (true) or read-only access (false)
     */
    void setProjectAccess(const drogon::HttpRequestPtr &req,
                          std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                          int idProject);

    /**
     * @brief Revokes the access of a specific user on a project.
     * 
     * Route: DELETE /back/projects/{idProject}/access/revoke (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to revoke access
     *
     * @par Body parameters:
     * - targetUser (int): The ID of the user for whom to revoke access
     */
    void revokeAccess(const drogon::HttpRequestPtr &req,
                      std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                      int idProject);

};