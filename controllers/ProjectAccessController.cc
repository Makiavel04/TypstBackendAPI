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
    const std::string getTargetUserId = "SELECT id FROM users AS cible "
        "JOIN projects AS p ON p.id = $1 "
        "WHERE cible.username = $2 AND cible.id <> p.id_owner"; // Vérifie que l'utilisateur cible n'est pas le propriétaire du projet.

    // $1 = isWriteable; $2 = id_project; $3 = target_user_id ; $4 = requesting_user_id;
    const std::string addToAccess = "INSERT INTO access (id_user, id_project, isWriteable) " // Insert des éléments dans access
        "SELECT cible.id, p.id, $1 " // les éléments à insérer sont l'id de l'utilisateur cible, l'id du projet et le booléen isWriteable
        "FROM users AS cible " // Récupère les users pour trouver la cible
        "JOIN projects AS p ON p.id = $2 " // Parmi les projets, on ne garde que celui ciblé
        "WHERE cible.id = $3 " // On ne garde que l'utilisateur cible selon son username
        "AND p.id_owner = $4 " // On ne garde que le projet dont le propriétaire est celui qui fait la requête (Cela empêche de modifier un projet dont on n'est pas propriétaire)
        "AND cible.id <> p.id_owner " // Vérification que l'on ne modifie pas l'accès du propriétaire
        "ON CONFLICT(id_user, id_project) " // Si la cible a déjà des droits sur le projet, on met juste à jour.
        "DO UPDATE SET isWriteable = excluded.isWriteable;"; // Récupère dans excluded les valeurs de sortie du select et met à jour isWriteable.

    
    HttpReqReader reader(req);
    std::string targetUsername = reader.getString("targetUsername", HttpReqReader::Source::Body);
    bool isWriteable = reader.getBool("isWriteable", HttpReqReader::Source::Body);
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getTargetUserId,
        [dbClient, addToAccess, callback, targetUsername, idProject, isWriteable, requestingUserId](const drogon::orm::Result &result){
            if(result.empty())
            {
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Target user not found or is the project owner."));
                return;
            }

            int targetUserId = result[0]["id"].as<int>();

            dbClient->execSqlAsync(
                addToAccess,
                [callback, targetUserId, targetUsername, idProject, isWriteable](const drogon::orm::Result &result)
                {
                    if(result.affectedRows() == 0)
                    {
                        ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Error while updating access.(target user or project may not exist)"));
                        return;
                    }

                    LOG_INFO << "Access updated for user: " << targetUsername << " on project ID: " << idProject << " with writeable: " << isWriteable;
                    

                    RoomLiveAccess::updateUserAccessInRoom(idProject, targetUserId, isWriteable);

                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildAccessUpdatedMessage(targetUsername, idProject, isWriteable));
                    return;
                },
                [callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "DB Exception during access update: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError,JsonHelper::buildErrorMessage("Database error."));
                },
                isWriteable, idProject, targetUserId, requestingUserId);

        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "DB Exception during access revocation: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error while fetching target user."));
        },
        idProject, targetUsername
    );

    
}

void ProjectAccessController::revokeAccess(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int requestingUserId = SessionHelper::getUserIdFromSession(req);
    if (requestingUserId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = id_project; $2 = target_username;
    const std::string getTargetUserId = "SELECT id FROM users AS cible "
        "JOIN projects AS p ON p.id = $1 "
        "WHERE cible.username = $2 AND cible.id <> p.id_owner"; // Vérifie que l'utilisateur cible n'est pas le propriétaire du projet.

    // $1 = id_project; $2 = target_username; $3 = requesting_user_id
    const std::string deleteFormAccess = "DELETE FROM access " // Supprime des accès
        "WHERE id_project = $1 " // du projet
        "AND id_user = (SELECT id FROM users WHERE username = $2) " // Selon l'username de la cible
        "AND id_user <> (SELECT id_owner FROM projects WHERE id = $1) " // Empêche de supprimer l'accès du propriétaire
        "AND EXISTS ( SELECT 1 FROM projects WHERE id = $1 AND id_owner = $3 );"; // Vérifie qu'il existe un projet avec cet id et ce propriétaire.




    HttpReqReader reader(req);
    std::string targetUsername = reader.getString("targetUsername", HttpReqReader::Source::Body);
    if(reader.rejectIfInvalid(callback)) {
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getTargetUserId,
        [dbClient, deleteFormAccess, callback, targetUsername, idProject, requestingUserId](const drogon::orm::Result &result)
        {
            if(result.empty())
            {
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Target user not found or is the project owner."));
                return;
            }
            int targetUserId = result[0]["id"].as<int>();

            dbClient->execSqlAsync(
                deleteFormAccess,
                [callback, targetUserId, targetUsername, idProject](const drogon::orm::Result &result)
                {
                    if (result.affectedRows() == 0)
                    {
                        ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Access not found."));
                        return;
                    }

                    RoomLiveAccess::revokeUserAccessInRoom(idProject, targetUserId);

                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildAccessRevokedMessage(targetUsername, idProject));
                    return;
                },
                [callback](const drogon::orm::DrogonDbException &e)
                {
                    LOG_ERROR << "DB Exception during access revocation: " << e.base().what();
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
                },
                idProject, targetUsername, requestingUserId);

        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "DB Exception during access revocation (fetching target user): " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error while fetching target user."));
        },
        idProject, targetUsername
    );

    
}

