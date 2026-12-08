#include "services/projectAccessGuard.h"
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"

void ProjectAccessGuard::checkProjectAccess(const int& userId, int idProject, bool requireWrite, std::function<void(const DenyReason&)> onDenied, std::function<void(bool isWriteable)> onAuthorized){
    
    // $1 = userId, $2 = idProject
    const std::string verifyIsAutorizedToAccesProject = "SELECT a.id_user, a.id_project, a.isWriteable FROM access a "
                                                        "WHERE a.id_user = $1 AND a.id_project = $2 "
                                                        "AND ($3 = FALSE OR a.isWriteable = TRUE)"; // Si ecriture non requise ou qu'on a le droit d'écriture.

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        verifyIsAutorizedToAccesProject,
        [onDenied, onAuthorized = std::move(onAuthorized)](const drogon::orm::Result& result) {
            if (result.empty()) {
                onDenied(DenyReason::NotFoundOrForbidden);
                return;
            }
            onAuthorized(result[0]["isWriteable"].as<bool>());
        },
        [onDenied](const drogon::orm::DrogonDbException &e){
            LOG_ERROR << "DB Exception during project access check: " << e.base().what();
            onDenied(DenyReason::DbError);
        },
        userId, idProject, requireWrite);
}

void ProjectAccessGuard::checkProjectAccessHttp(const int& userId, int idProject, bool requireWrite, std::function<void(const drogon::HttpResponsePtr&)> callback, std::function<void()> onAuthorized){
    ProjectAccessGuard::checkProjectAccess(userId, idProject, requireWrite, [callback](const DenyReason& reason){
        if(reason == DenyReason::NotFoundOrForbidden){
            ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Project not found or access denied"));
        }else{
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error when checking project access."));
        }
    }, [onAuthorized](bool){onAuthorized();});
}

void ProjectAccessGuard::checkProjectAccessWs(const int& userId, int idProject, bool requireWrite, std::function<void(const DenyReason&)> onDenied, std::function<void(bool isWriteable)> onAuthorized){
    ProjectAccessGuard::checkProjectAccess(userId, idProject, requireWrite, std::move(onDenied), std::move(onAuthorized));
}
