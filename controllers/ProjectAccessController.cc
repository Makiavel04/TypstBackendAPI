#include "ProjectAccessController.h"
#include <drogon/drogon.h>
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/SessionHelper.h"
#include "utils/HttpReqReader.h"
#include "services/roomLiveAccess.h"

void ProjectAccessController::setProjectAccess(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int requestingUserId = SessionHelper::getUserIdFromSession(req);
    if (requestingUserId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = id_project; $2 = target_username;
    const std::string getTargetUserId = "SELECT cible.id FROM users AS cible "
        "JOIN projects AS p ON p.id = $1 "
        "WHERE cible.username = $2 AND cible.id <> p.id_owner"; // Vérifie que l'utilisateur cible n'est pas le propriétaire du projet.

    // $1 = canWrite; $2 = id_project; $3 = target_user_id ; $4 = requesting_user_id;
    const std::string addToAccess = "INSERT INTO access (id_user, id_project, canWrite) " // Insert des éléments dans access
        "SELECT cible.id, p.id, $1 " // les éléments à insérer sont l'id de l'utilisateur cible, l'id du projet et le booléen canWrite
        "FROM users AS cible " // Récupère les users pour trouver la cible
        "JOIN projects AS p ON p.id = $2 " // Parmi les projets, on ne garde que celui ciblé
        "WHERE cible.id = $3 " // On ne garde que l'utilisateur cible selon son username
        "AND p.id_owner = $4 " // On ne garde que le projet dont le propriétaire est celui qui fait la requête (Cela empêche de modifier un projet dont on n'est pas propriétaire)
        "AND cible.id <> p.id_owner " // Vérification que l'on ne modifie pas l'accès du propriétaire
        "ON CONFLICT(id_user, id_project) " // Si la cible a déjà des droits sur le projet, on met juste à jour.
        "DO UPDATE SET canWrite = excluded.canWrite;"; // Récupère dans excluded les valeurs de sortie du select et met à jour canWrite.

    
    HttpReqReader reader(req);
    int targetId = reader.getInt("targetId", HttpReqReader::Source::Body); // ID? 
    bool canWrite = reader.getBool("canWrite", HttpReqReader::Source::Body);
    LOG_INFO << "[ACCESS] Update for user: " << targetId << " on project ID: " << idProject << " with writeable: " << canWrite;
    if (reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[ACCESS] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    // dbClient->execSqlAsync(
    //     getTargetUserId,
    //     [dbClient, addToAccess, callback, targetId, idProject, canWrite, requestingUserId](const drogon::orm::Result &result){
    //         if(result.empty())
    //         {
    //             ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Target user not found or is the project owner."));
    //             LOG_ERROR << "[ACCESS] Target user not found or is the project owner: " << targetId;
    //             return;
    //         }

    //         int targetUserId = result[0]["id"].as<int>();

            dbClient->execSqlAsync(
                addToAccess,
                [callback, targetId, idProject, canWrite](const drogon::orm::Result &result)
                {
                    if(result.affectedRows() == 0)
                    {
                        ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Error while updating access.(target user or project may not exist)"));
                        LOG_ERROR << "[ACCESS] Error while updating access for user: " << targetId << " on project ID: " << idProject;
                        return;
                    }

                    

                    RoomLiveAccess::updateUserAccessInRoom(idProject, targetId, canWrite);

                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildAccessUpdatedMessage(targetId, idProject, canWrite));
                    LOG_INFO << "[ACCESS] Access updated for user: " << targetId << " on project ID: " << idProject << " with writeable: " << canWrite;
                    return;
                },
                [callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "[ACCESS] DB Exception during access update: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError,JsonHelper::buildErrorMessage("Database error."));
                },
                canWrite, idProject, targetId, requestingUserId);

    //     },
    //     [callback](const drogon::orm::DrogonDbException &e)
    //     {
    //         LOG_ERROR << "[ACCESS] DB Exception during access update: " << e.base().what();
    //         ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error while fetching target user."));
    //     },
    //     idProject, targetId
    // );

    
}

void ProjectAccessController::revokeAccess(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int requestingUserId = SessionHelper::getUserIdFromSession(req);
    if (requestingUserId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = id_project; $2 = target_username;
    const std::string getTargetUserId = "SELECT cible.id FROM users AS cible "
        "JOIN projects AS p ON p.id = $1 "
        "WHERE cible.id = $2 AND cible.id <> p.id_owner"; // Vérifie que l'utilisateur cible n'est pas le propriétaire du projet.

    // $1 = id_project; $2 = target_id; $3 = requesting_user_id
    const std::string deleteFormAccess = "DELETE FROM access " // Supprime des accès
        "WHERE id_project = $1 " // du projet
        "AND id_user = $2 " // Selon l'id de la cible
        //"AND id_user <> (SELECT id_owner FROM projects WHERE id = $1) " // Empêche de supprimer l'accès du propriétaire
        "AND EXISTS ( SELECT 1 FROM projects WHERE id = $1 AND id_owner = $3 AND id_owner <> $2 );"; // Vérifie qu'il existe un projet avec cet id et ce propriétaire dont celui qu'on cherche n'est pas l'owner.




    HttpReqReader reader(req);
    int targetId = reader.getInt("targetId", HttpReqReader::Source::Body); // ID? 
    LOG_INFO << "[ACCESS] Revoke access for user: " << targetId << " on project ID: " << idProject;
    if(reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[ACCESS] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    // dbClient->execSqlAsync(
    //     getTargetUserId,
    //     [dbClient, deleteFormAccess, callback, targetId, idProject, requestingUserId](const drogon::orm::Result &result)
    //     {
    //         if(result.empty())
    //         {
    //             ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Target user not found or is the project owner."));
    //             LOG_ERROR << "[ACCESS] Target user not found or is the project owner: " << targetId;
    //             return;
    //         }
    //         int targetUserId = result[0]["id"].as<int>();

            dbClient->execSqlAsync(
                deleteFormAccess,
                [callback, targetId, idProject](const drogon::orm::Result &result)
                {
                    if (result.affectedRows() == 0)
                    {
                        ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Access not found."));
                        LOG_ERROR << "[ACCESS] Access not found for user: " << targetId << " on project ID: " << idProject;
                        return;
                    }

                    RoomLiveAccess::revokeUserAccessInRoom(idProject, targetId);

                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildAccessRevokedMessage(targetId, idProject));
                    LOG_INFO << "[ACCESS] Access revoked for user: " << targetId << " on project ID: " << idProject;
                    return;
                },
                [callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "[ACCESS] DB Exception during access revocation: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
                },
                idProject, targetId, requestingUserId);

    //     },
    //     [callback](const drogon::orm::DrogonDbException &e)
    //     {
    //         LOG_ERROR << "[ACCESS] DB Exception during access revocation (fetching target user): " << e.base().what();
    //         ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error while fetching target user."));
    //     },
    //     idProject, targetId
    // );

    
}

void ProjectAccessController::getUsersFromPattern(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int requestingUserId = SessionHelper::getUserIdFromSession(req);
    if (requestingUserId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    std::string getUsers = "SELECT id, username "
        "FROM users "
        "WHERE LOWER(username) LIKE LOWER($1) "
        "ORDER BY username ASC "
        "LIMIT $2;";

    HttpReqReader reader(req);
    std::string pattern = reader.getString("pattern", HttpReqReader::Source::Body);
    LOG_INFO << "[USERS] Fetching users on pattern: " << pattern;
    if(reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[USERS] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getUsers,
        [callback, pattern](const drogon::orm::Result &result)
        {
            std::vector<Json::Value> usersList;

            for (auto const &row : result)
            {
                Json::Value userObj = JsonHelper::buildUserSumInfo(
                    row["id"].as<int>(),
                    row["username"].as<std::string>());
                usersList.push_back(userObj);
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildUserSumListMessage(usersList));
            LOG_INFO << "[USERS] Successfully fetched users on pattern: " << pattern;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[USERS] DB Exception during users fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
            return;
        },
        "%" + pattern + "%", 
        10 // Limite à 10 résultats pour éviter de surcharger la réponse
    );
}