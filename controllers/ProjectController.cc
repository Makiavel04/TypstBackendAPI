#include "ProjectController.h"
#include <drogon/drogon.h>
#include <filesystem>
#include <fstream>
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/SessionHelper.h"
#include "utils/HttpReqReader.h"
#include "services/roomManagerFactory.h"

namespace fs = std::filesystem;

void ProjectController::createProject(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = projectName, $2 = userId
    const std::string insertIntoProject = "INSERT INTO projects (name, id_owner) "
                                          "SELECT $1, id FROM users WHERE id = $2;";

    // $1 = userId, $2 = projectId
    const std::string insertIntoAccess =
        "INSERT INTO access (id_user, id_project, iswriteable) " 
        "SELECT u.id, p.id, 1 "// Ajoute le projet, l'user et le droit d'écriture
        "FROM users u "
        "JOIN projects p ON p.id_owner = u.id " // Lien sur l'utilisateur propriétaire du projet
        "WHERE u.id = $1 AND p.id = $2 "// Assure que l'utilisateur et le projet existent
        "AND NOT EXISTS ( "
        "    SELECT 1 FROM access a WHERE a.id_user = u.id AND a.id_project = p.id "
        ");";

    HttpReqReader reader(req);
    std::string projectName = reader.getString("projectName", HttpReqReader::Source::Body);
    if (reader.rejectIfInvalid(callback)) {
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
                if(result.affectedRows() == 0){
                    ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage("Project creation failed : can't create project."));
                    trans->rollback();
                    return;
                }
                int idProject = result.insertId(); // Récupère l'ID du projet nouvellement créé

                trans->execSqlAsync(
                    insertIntoAccess,
                    [trans, callback, userId, idProject, projectName](const drogon::orm::Result &accessResult)
                    {
                        if(accessResult.affectedRows() == 0){
                            ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage("Project creation failed : can't assign ownership access."));
                            trans->rollback();
                            return;
                        }
                        fs::path projectPath(PROJECTS_PATH / std::to_string(idProject));
                        try
                        {
                            if (!fs::exists(projectPath))
                            {
                                fs::create_directories(projectPath);
                                LOG_INFO << "Created project directory at: " << projectPath.string();
                            }
                            else{
                                throw std::runtime_error("Project directory already exists.");
                            }
                        }
                        catch (const std::exception &e)
                        {
                            LOG_ERROR << "Filesystem error creating project directory: " << e.what();
                            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Project creation failed : can't create project directory."));
                            trans->rollback();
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
                LOG_ERROR << "DB Exception during project creation: " << e.base().what();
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
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = idProject, $2 = userId
    const std::string deleteProject = "DELETE FROM projects  "
                                      "WHERE id = $1 "
                                      "AND id_owner = (SELECT id FROM users AS u WHERE u.id = $2);";
    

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
                    trans->rollback();
                    return;
                }

                try
                {
                    fs::path projectPath(PROJECTS_PATH / std::to_string(idProject));
                    if (fs::exists(projectPath) && fs::is_directory(projectPath))
                    {
                        fs::remove_all(projectPath);
                        LOG_INFO << "Deleted project directory at: " << projectPath.string();
                    }else{
                        LOG_ERROR << "Project directory does not exist or is not a directory: " << projectPath.string();
                        throw std::runtime_error("Project directory does not exist or is not a directory : " + projectPath.string());
                    }
                }
                catch (const std::exception &e)
                {
                    LOG_ERROR << "Filesystem error deleting project directory: " << e.what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Project deletion failed : can't delete project directory."));
                    trans->rollback();
                    return;
                }
                
                //Success
                RoomManagerFactory::getInstance()->deleteRoom(idProject);

                ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildDeleteProjectMessage(idProject));
                return;
            },
            [trans, callback](const drogon::orm::DrogonDbException &e)
            {
                LOG_ERROR << "DB Exception during project deletion: " << e.base().what();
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
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // 
    const std::string getListProjects = "SELECT DISTINCT p.id, p.name, a.isWriteable "
        "FROM projects p "
        "JOIN access a ON p.id = a.id_project "
        "JOIN users u ON a.id_user = u.id "
        "WHERE u.id = $1;";

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getListProjects,
        [callback, userId](const drogon::orm::Result &result)
        {
            std::vector<Json::Value> projectsList;

            for (auto const &row : result)
            {
                Json::Value projectObj = JsonHelper::buildProjectInfo(
                    row["id"].as<int>(),
                    row["name"].as<std::string>(),
                    row["isWriteable"].as<bool>());
                    // TODO : Ajouter id_owner
                projectsList.push_back(projectObj);
            }
            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildProjectListMessage(projectsList));
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "DB Exception during user projects fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
        },
        userId);
}

//TODO : Liste des users projets