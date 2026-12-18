#include "services/MainFileHandler.h"
#include "services/projectRoom.h"
#include "services/roomManagerFactory.h"
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/Constants.h"

void MainFileHandler::setMainFile(int projectId, int newMainFileId, std::function<void(const std::string& filename)> onSuccess, std::function<void(const DenyReason&, const std::string& msg)> onError) {
    // $1 = mainFile, $2 = projectId
    const std::string updateMainFileQuery = "UPDATE projects SET main_file = $1 WHERE id = $2;";

    std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(projectId);
    if(room == nullptr){
        LOG_ERROR << "[MAINFILE] Project room not found for project ID: " << projectId;
        onError(DenyReason::NotFound, "Project room not found.");
        return;
    }

    std::optional<std::string> mainFileOpt = room->getFilenameFromId(newMainFileId);
    if(!mainFileOpt.has_value()){
        LOG_ERROR << "[MAINFILE] File ID not found in project for project ID: " << projectId << ", file ID: " << newMainFileId;
        onError(DenyReason::NotFound, "File ID not found in the project.");
        return;  
    }
    std::string mainFile = mainFileOpt.value();

    std::filesystem::path mainPath(Constants::PROJECTS_PATH / mainFile);
    if(std::filesystem::is_directory(mainPath)){
        LOG_ERROR << "[MAINFILE] Cannot set main file to a directory for project ID: " << projectId << ", file ID: " << newMainFileId;
        onError(DenyReason::BadRequest, "Cannot set main file to a directory.");
        return;  
    }else if(mainPath.extension() != ".typ"){
        LOG_ERROR << "[MAINFILE] Cannot set main file to a non-.typ file for project ID: " << projectId << ", file ID: " << newMainFileId;
        onError(DenyReason::BadRequest, "Cannot set main file to a non-.typ file.");
        return;  
    }


    auto dbClient = drogon::app().getDbClient();
    dbClient->newTransactionAsync(
        [updateMainFileQuery, room, projectId, newMainFileId, mainFile, onSuccess, onError](const std::shared_ptr<drogon::orm::Transaction> &trans){
            trans->execSqlAsync(
            updateMainFileQuery,
            [trans, room, projectId, newMainFileId, mainFile, onSuccess, onError](const drogon::orm::Result &result) {
                if (result.affectedRows() == 0) {
                    LOG_ERROR << "[MAINFILE] Failed to set main file for project ID: " << projectId << ". Project not found.";
                    onError(DenyReason::NotFound, "Failed to set main file: project not found.");
                    return; // Failed to set main file
                } else {
                    try{
                        room->setMainFile(newMainFileId);
                        room->broadcastTreechangeNotification();
                    } catch (const std::exception& e) {
                        LOG_ERROR << "[MAINFILE] Exception while setting main file in ProjectRoom for project ID: " << projectId << ". Error: " << e.what();
                        trans->rollback();
                        onError(DenyReason::DbError, "Exception while setting main file in ProjectRoom.");
                        return; // Exception occurred
                    }

                    LOG_INFO << "[MAINFILE] Successfully set main file for project ID: " << projectId << " to: " << mainFile;

                    onSuccess(mainFile);
                    return; // Successfully set main file
                }
            },
            [projectId, onError](const drogon::orm::DrogonDbException &e) {
                LOG_ERROR << "[MAINFILE] DB Exception during setting main file for project ID: " << projectId << ". Error: " << e.base().what();
                onError(DenyReason::DbError, "Database error during setting main file.");
                return; // Database error
            },
            mainFile, projectId);
        });
    
}