#pragma once

#include <drogon/HttpController.h>
#include <filesystem>
#include "services/projectRoom.h"

using namespace drogon;

/**
 * @brief Controller for handling project workspace-related HTTP requests.
 */
class ProjectWorkspaceController : public drogon::HttpController<ProjectWorkspaceController>
{
  public:
    inline static const std::string HTTP_PREFIX = "/back/projects/{1:id}/workspace";

    METHOD_LIST_BEGIN
    ADD_METHOD_TO(ProjectWorkspaceController::getProjectTree, ProjectWorkspaceController::HTTP_PREFIX+"/tree", Get, "AuthFilter");
    ADD_METHOD_TO(ProjectWorkspaceController::getProjectFile, ProjectWorkspaceController::HTTP_PREFIX+"/file", Get, "AuthFilter"); // Paramètres GET : filename
    ADD_METHOD_TO(ProjectWorkspaceController::createProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/create", Put, Options,"AuthFilter"); // Paramètre : filename, type (file/directory)
    ADD_METHOD_TO(ProjectWorkspaceController::deleteProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/delete", Delete, Options,"AuthFilter"); // Paramètre : fileId
    ADD_METHOD_TO(ProjectWorkspaceController::renameProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/rename", Post, Options,"AuthFilter"); // Paramètres : fileId, newFilename 
    ADD_METHOD_TO(ProjectWorkspaceController::moveProjectFileOrDirectory, ProjectWorkspaceController::HTTP_PREFIX+"/move", Post, Options,"AuthFilter"); // Paramètres : fileId, newPath 
    ADD_METHOD_TO(ProjectWorkspaceController::changeMainFile, "/back/projects/{idProject}/workspace/mainfile", drogon::Post, "AuthFilter");
    ADD_METHOD_TO(ProjectWorkspaceController::importFile, ProjectWorkspaceController::HTTP_PREFIX+"/import", Post, Options,"AuthFilter"); // Paramètres : file
    ADD_METHOD_TO(ProjectWorkspaceController::exportLog, "/back/projects/{idProject}/workspace/log", drogon::Get, "AuthFilter");
    METHOD_LIST_END

    /**
     * @brief Retrieves the project tree for a given project.
     * 
     * Route: GET /back/projects/{idProject}/workspace/tree (filter: `AuthFilter`).
     *
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to retrieve the tree.
     */
    void getProjectTree(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    /**
     * @brief Retrieves the content of a file in the project workspace.
     * 
     * Route: GET /back/projects/{idProject}/workspace/file (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project containing the file.
     * 
     * @par Query parameters:
     * - fileId (int): The ID of the file to retrieve.
     */
    void getProjectFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);

    /**
     * @brief Creates a new file or directory in the project workspace.
     * 
     * Route: PUT /back/projects/{idProject}/workspace/create (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project in which to create the file or directory.
     * 
     * @par Body parameters:
     * - filename (string): The name of the file or directory to create.
     * - type (string): The type of the item to create, either "file" or "directory".
     */
    void createProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    /**
     * @brief Deletes a file or directory from the project workspace.
     * 
     * Route: DELETE /back/projects/{idProject}/workspace/delete (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project from which to delete the file or directory.
     * 
     * @par Query parameters:
     * - fileId (int): The ID of the file or directory to delete.
     */
    void deleteProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    /**
     * @brief Renames a file or directory in the project workspace.
     * 
     * Route: POST /back/projects/{idProject}/workspace/rename (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project containing the file or directory to rename.
     * 
     * @par Body parameters:
     * - fileId (int): The ID of the file or directory to rename.
     * - newFilename (string): The new name for the file or directory.
     */
    void renameProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    /**
     * @brief Moves a file or directory to a new location in the project workspace.
     * 
     * Route: POST /back/projects/{idProject}/workspace/move (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project containing the file or directory to move.
     * 
     * @par Body parameters:
     * - fileId (int): The ID of the file or directory to move.
     * - newDirId (int): The ID of the new directory to which the file or directory should be moved.
     */
    void moveProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);
    /**
     * @brief Changes the main file of the project workspace.
     * 
     * Route: POST /back/projects/{idProject}/workspace/mainfile (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to change the main file.
     * 
     * @par Body parameters:
     * - newMainFileId (int): The ID of the new main file to set.
     */
    void changeMainFile(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject);
    /**
     * @brief Imports a file into the project workspace.
     * 
     * Route: POST /back/projects/{idProject}/workspace/import (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project into which to import the file
     * 
     * @par Body parameters:
     * - file (file): The file to import.
     */
    void importFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);

    /**
     * @brief Exports the log of the project workspace.
     * 
     * Route: GET /back/projects/{idProject}/workspace/log (filter: `AuthFilter`).
     * 
     * @par Route parameters:
     * - idProject (int): The ID of the project for which to export the log
     */
    void exportLog(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject);

    /**
     * @brief Checks preconditions for accessing a project room.
     * 
     * @param room The shared pointer to the ProjectRoom object.
     * @param userId The ID of the user attempting to access the project room.
     * @param idProject The ID of the project.
     * @param callback The callback function to be called in case of failure.
     * @return true if the preconditions are met, false otherwise.
     */
    static bool checkPreconditon(const std::shared_ptr<ProjectRoom> room, int userId, int idProject, std::function<void (const drogon::HttpResponsePtr &)> callback);
};
