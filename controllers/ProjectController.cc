#include "ProjectController.h"
#include <drogon/drogon.h>
#include <filesystem>
#include <fstream>
#include <unordered_map>
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/SessionHelper.h"
#include "utils/HttpReqReader.h"
#include "services/roomManagerFactory.h"
#include "services/projectAccessGuard.h"

namespace fs = std::filesystem;

void ProjectController::createProject(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = projectName, $2 = userId
    const std::string insertIntoProject = "INSERT INTO projects (name, id_owner, main_file) "
                                          "SELECT $1, id, \"main.typ\" FROM users WHERE id = $2;";

    // $1 = userId, $2 = projectId
    const std::string insertIntoAccess =
        "INSERT INTO access (id_user, id_project, canWrite) "
        "SELECT u.id, p.id, 1 " // Ajoute le projet, l'user et le droit d'écriture
        "FROM users u "
        "JOIN projects p ON p.id_owner = u.id " // Lien sur l'utilisateur propriétaire du projet
        "WHERE u.id = $1 AND p.id = $2 "        // Assure que l'utilisateur et le projet existent
        "AND NOT EXISTS ( "
        "    SELECT 1 FROM access a WHERE a.id_user = u.id AND a.id_project = p.id "
        ");";

    HttpReqReader reader(req);
    std::string projectName = reader.getString("projectName", HttpReqReader::Source::Body);
    LOG_INFO << "[PROJECT] Create project request for user ID: " << userId << " with project name: " << projectName;
    if (reader.rejectIfInvalid(callback))
    {
        LOG_ERROR << "[PROJECT] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->newTransactionAsync(
        [callback, userId, projectName, insertIntoProject, insertIntoAccess](
            const std::shared_ptr<drogon::orm::Transaction> &trans)
        {
            trans->execSqlAsync(
                insertIntoProject,
                [trans, callback, userId, projectName, insertIntoAccess](const drogon::orm::Result &result)
                {
                    if (result.affectedRows() == 0)
                    {
                        ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage("Project creation failed : can't create project."));
                        LOG_ERROR << "[PROJECT] Project creation failed for user ID: " << userId << " with project name: " << projectName;
                        trans->rollback();
                        return;
                    }
                    int idProject = result.insertId(); // Récupère l'ID du projet nouvellement créé

                    trans->execSqlAsync(
                        insertIntoAccess,
                        [trans, callback, userId, idProject, projectName](const drogon::orm::Result &accessResult)
                        {
                            if (accessResult.affectedRows() == 0)
                            {
                                ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage("Project creation failed : can't assign ownership access."));
                                LOG_ERROR << "[PROJECT] Project creation failed (user: " << userId << ", project: " << projectName << ") : can't assign ownership access.";
                                trans->rollback();
                                return;
                            }
                            fs::path projectPath(PROJECTS_PATH / std::to_string(idProject));
                            fs::path exportPath(EXPORTS_PATH / std::to_string(idProject));
                            try
                            {
                                if (!fs::exists(projectPath))
                                {
                                    fs::create_directories(projectPath);
                                    std::ofstream mainFile(projectPath / "main.typ");
                                    if (!mainFile.is_open())
                                    {
                                        throw std::runtime_error("Failed to create main.typ");
                                    }
                                    mainFile.close();
                                    LOG_INFO << "[PROJECT] Created project directory at: " << projectPath.string();
                                }
                                else
                                {
                                    throw std::runtime_error("Project directory already exists.");
                                }
                                if (!fs::exists(exportPath))
                                {
                                    fs::create_directories(exportPath);
                                }
                            }
                            catch (const std::exception &e)
                            {
                                LOG_ERROR << "[PROJECT] Filesystem error creating project directory: " << e.what();
                                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Project creation failed : can't create project directory."));
                                trans->rollback();
                                fs::remove_all(projectPath);
                                return;
                            }

                            ResponseHelper::sendJson(callback, drogon::k201Created, JsonHelper::buildCreateProjectMessage(projectName, idProject));
                            return;
                        },
                        [trans, callback](const drogon::orm::DrogonDbException &e)
                        {
                            LOG_ERROR << "DB Exception during access insert: " << e.base().what();
                            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during access insert."));
                            trans->rollback();
                            return;
                        },
                        userId, idProject);
                },
                [trans, callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "[PROJECT] DB Exception during project creation: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during project creation."));
                    trans->rollback();
                    return;
                },
                projectName, userId);
        });
}

void ProjectController::deleteProject(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = idProject, $2 = userId
    const std::string deleteProject = "DELETE FROM projects  "
                                      "WHERE id = $1 "
                                      "AND id_owner = (SELECT id FROM users AS u WHERE u.id = $2);";

    LOG_INFO << "[PROJECT] Delete project request for project ID: " << idProject;

    auto dbClient = drogon::app().getDbClient();

    dbClient->newTransactionAsync(
        [callback, idProject, userId, deleteProject](
            const std::shared_ptr<drogon::orm::Transaction> &trans)
        {
            trans->execSqlAsync(
                deleteProject,
                [trans, callback, idProject, userId](const drogon::orm::Result &result)
                {
                    if (result.affectedRows() == 0)
                    {
                        ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Project deletion failed : project not found or user is not the owner."));
                        LOG_ERROR << "[PROJECT] Project deletion failed for (project: " << idProject << ", user: " << userId << ") : project not found or user is not the owner.";
                        trans->rollback();
                        return;
                    }

                    try
                    {
                        fs::path projectPath(PROJECTS_PATH / std::to_string(idProject));
                        if (fs::exists(projectPath) && fs::is_directory(projectPath))
                        {
                            fs::remove_all(projectPath);
                            LOG_INFO << "[PROJECT] Deleted project directory at: " << projectPath.string();
                        }
                        else
                        {
                            LOG_ERROR << "[PROJECT] Project directory does not exist or is not a directory: " << projectPath.string();
                            throw std::runtime_error("Project directory does not exist or is not a directory : " + projectPath.string());
                        }
                    }
                    catch (const std::exception &e)
                    {
                        LOG_ERROR << "[PROJECT] Filesystem error deleting project directory: " << e.what();
                        ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Project deletion failed : can't delete project directory."));
                        trans->rollback();
                        return;
                    }

                    // Success
                    RoomManagerFactory::getInstance()->deleteRoom(idProject);

                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildDeleteProjectMessage(idProject));
                    LOG_INFO << "[PROJECT] Project deleted successfully for project ID: " << idProject;
                    return;
                },
                [trans, callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "[PROJECT] DB Exception during project deletion: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during project deletion."));
                    trans->rollback();
                    return;
                },
                idProject, userId);
        });
}

void ProjectController::getProjectsForUser(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    //
    const std::string getListProjects = "SELECT DISTINCT p.id, p.name, a.canWrite, p.id_owner, u.username AS owner_name "
                                        "FROM projects p "
                                        "JOIN access a ON p.id = a.id_project "
                                        "JOIN users u ON a.id_user = u.id "
                                        "WHERE u.id = $1 "
                                        "ORDER BY p.name COLLATE NOCASE ASC;";

    auto dbClient = drogon::app().getDbClient();
    LOG_INFO << "[PROJECT] Fetching projects for user ID: " << userId;

    dbClient->execSqlAsync(
        getListProjects,
        [dbClient, callback, userId](const drogon::orm::Result &result)
        {
            struct ProjectRow
            {
                int id;
                std::string name;
                bool canWrite;
                int idOwner;
                std::string ownerName;
            };

            std::vector<ProjectRow> projectRows;
            projectRows.reserve(result.size());
            std::string inClause;

            for (auto const &row : result)
            {
                ProjectRow p{
                    row["id"].as<int>(),
                    row["name"].as<std::string>(),
                    row["canWrite"].as<bool>(),
                    row["id_owner"].as<int>(),
                    row["owner_name"].as<std::string>()};

                projectRows.push_back(p);

                if (!inClause.empty())
                {
                    inClause += ",";
                }
                inClause += std::to_string(p.id);
            }

            if (projectRows.empty())
            {
                ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildProjectListMessage({}));
                return;
            }

            const std::string getTagsForProjects =
                "SELECT projectId, tagId "
                "FROM projectTag "
                "WHERE projectId IN (" +
                inClause + ");";

            dbClient->execSqlAsync(
                getTagsForProjects,
                [callback, userId, projectRows = std::move(projectRows)](const drogon::orm::Result &tagResult)
                {
                    std::unordered_map<int, std::vector<int>> tagsByProject;
                    for (const auto &tagRow : tagResult)
                    {
                        int projectId = tagRow["projectId"].as<int>();
                        int tagId = tagRow["tagId"].as<int>();
                        tagsByProject[projectId].push_back(tagId);
                    }

                    std::vector<Json::Value> projectsList;
                    projectsList.reserve(projectRows.size());

                    for (const auto &p : projectRows)
                    {
                        const auto it = tagsByProject.find(p.id);
                        const std::vector<int> &tagIds = (it != tagsByProject.end()) ? it->second : std::vector<int>{};

                        projectsList.push_back(JsonHelper::buildProjectInfo(
                            p.id,
                            p.name,
                            p.canWrite,
                            p.idOwner,
                            p.ownerName,
                            tagIds));
                    }

                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildProjectListMessage(projectsList));
                    LOG_INFO << "[PROJECT] Successfully fetched projects for user ID: " << userId;
                    return;
                },
                [callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "[PROJECT] DB Exception during project tags fetch: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
                });
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[PROJECT] DB Exception during user projects fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
            return;
        },
        userId);
}

void ProjectController::getUsersForProject(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    std::string getListUsers = "SELECT u.id, u.username, a.canWrite "
                               "FROM users u "
                               "JOIN access a ON u.id = a.id_user "
                               "WHERE a.id_project = $1;";

    auto dbClient = drogon::app().getDbClient();
    LOG_INFO << "[PROJECT] Fetching users for project ID: " << idProject;

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback, [getListUsers, callback, idProject, dbClient]()
                                               { dbClient->execSqlAsync(
                                                     getListUsers,
                                                     [callback, idProject](const drogon::orm::Result &result)
                                                     {
                                                         std::vector<Json::Value> usersList;

                                                         for (auto const &row : result)
                                                         {
                                                             Json::Value userObj = JsonHelper::buildUserInfo(
                                                                 row["id"].as<int>(),
                                                                 row["username"].as<std::string>(),
                                                                 row["canWrite"].as<bool>());
                                                             usersList.push_back(userObj);
                                                         }

                                                         ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildUsersListMessage(usersList));
                                                         LOG_INFO << "[PROJECT] Successfully fetched users for project ID: " << idProject;
                                                         return;
                                                     },
                                                     [callback](const drogon::orm::DrogonDbException &e)
                                                     {
                                                         LOG_ERROR << "[PROJECT] DB Exception during project users fetch: " << e.base().what();
                                                         ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
                                                         return;
                                                     },
                                                     idProject); });
}

void ProjectController::exportOutput(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    LOG_INFO << "[PROJECT] Export request for project ID: " << idProject;

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback, [userId, idProject, callback]()
                                               {
                                                   std::filesystem::path filepath = EXPORTS_PATH / std::to_string(idProject) / EXPORT_FILE;

                                                   if (!std::filesystem::exists(filepath))
                                                   {
                                                       LOG_ERROR << "[PROJECT] Export file not found for project ID: " << idProject;
                                                       ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Export file not found."));
                                                       return;
                                                   }

                                                   ResponseHelper::sendFile(callback, drogon::k200OK, filepath);
                                                   LOG_INFO << "[PROJECT] Successfully sent export file for project ID: " << idProject;
                                                   return; });
}
