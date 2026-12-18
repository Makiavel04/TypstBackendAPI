#include "ProjectWorkspaceController.h"
#include "utils/jsonHelper.h"
#include "utils/ResponseHelper.h"
#include "utils/SessionHelper.h"
#include "services/roomManagerFactory.h"
#include "services/projectAccessGuard.h"
#include "utils/HttpReqReader.h"
#include "utils/filepathHelper.h"
#include "services/MainFileHandler.h"

void ProjectWorkspaceController::getProjectTree(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    LOG_INFO << "[WORKSPACE] Fetching project tree for user ID: " << userId << " and project ID: " << idProject;
    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback,
        [idProject, callback, userId](){ // S'exécute uniquement si l'accès est authorisé.
            // Envoyer l'arborescence
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }

            
            // Trouver le dossier du projet
            std::filesystem::path path = PROJECTS_PATH / std::to_string(idProject);
            try{
                if (!std::filesystem::exists(path)) {
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage("Project doesn't exists. Please create it before accessing it.");
                    ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                    LOG_ERROR << "[WORKSPACE] Project directory does not exist for project ID: " << idProject;
                    return;

                }else if(!std::filesystem::is_directory(path)){
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage("This is not a valid project.");
                    ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                    LOG_ERROR << "[WORKSPACE] Project path is not a directory for project ID: " << idProject;
                    return;
                }

            }catch (const std::filesystem::filesystem_error& e) {
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                    ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                    LOG_ERROR << "[WORKSPACE] Filesystem error accessing project directory for project ID: " << idProject << " - " << e.what();
                    return;
            }

            // Récuperer l'arborescence du projet et convertir en JSON
            Json::Value jsonTree = JsonHelper::buildTreeMessage(room->getProjectTreeJson());
            
            ResponseHelper::sendJson(callback, drogon::k200OK, jsonTree);
            LOG_INFO << "[WORKSPACE] Successfully fetched project tree for project ID: " << idProject;
            return;
        });
}


void ProjectWorkspaceController::getProjectFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    HttpReqReader reader(req);
    int fileId = reader.getInt("fileId", HttpReqReader::Source::Query);

    LOG_INFO << "[WORKSPACE] Fetching project file for user ID: " << userId << ", project ID: " << idProject << ", fileId: " << fileId;

    if(reader.rejectIfInvalid(callback)){
        return;
    }
    
    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback,
        [callback, idProject, fileId, userId](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }

            std::optional<std::string> filenameOpt = room->getFilenameFromId(fileId);
            if(!filenameOpt.has_value()){
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("File ID not found in the project."));
                LOG_ERROR << "[WORKSPACE] File ID not found in project for project ID: " << idProject << ", fileId: " << fileId;
                return;
            }    
            std::string filename = filenameOpt.value();
            
            auto rootPath = PROJECTS_PATH / std::to_string(idProject);
            std::filesystem::path targetPath(filename);    
            if(FilepathHelper::verifyPathTraversal(rootPath, targetPath) == false){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Access to the file denied.");
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Path traversal attempt detected for project ID: " << idProject << ", filename: " << filename;
                return;
            }

            // Récupération du fichier.
            std::filesystem::path fullpath = PROJECTS_PATH / std::to_string(idProject) / filename;

            if (!std::filesystem::exists(fullpath)) {
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("File doesn't exists on the server : "+ filename);
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                LOG_ERROR << "[WORKSPACE] File not found for project ID: " << idProject << ", filename: " << filename;
                return;
            }

            // std::string ext = fullpath.extension().string();

            // drogon::ContentType contentType = drogon::CT_TEXT_PLAIN; // Default content type
            // if(ext == ".png"){
            //     contentType = drogon::CT_IMAGE_PNG;
            // }else if(ext == ".jpg" || ext == ".jpeg"){
            //     contentType = drogon::CT_IMAGE_JPG;
            // }else if(ext == ".svg"){
            //     contentType = drogon::CT_IMAGE_SVG_XML;
            // }else if(ext == ".pdf"){
            //     contentType = drogon::CT_APPLICATION_PDF;
            // }


            // auto resp = drogon::HttpResponse::newFileResponse(fullpath, fullpath.filename().string(), contentType);
            // resp->setStatusCode(drogon::k200OK);
            // callback(resp);
            ResponseHelper::sendFile(callback, drogon::k200OK, fullpath);
            LOG_INFO << "[WORKSPACE] Successfully fetched project file for project ID: " << idProject << ", filename: " << filename;
            return;
        });

}



void ProjectWorkspaceController::createProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    

    HttpReqReader reader(req);

    std::string file_str = reader.getString("filename", HttpReqReader::Source::Body);
    std::string type = reader.getString("type", HttpReqReader::Source::Body); // "file" ou "directory"

    LOG_INFO << "[WORKSPACE] Creating project file or directory for user ID: " << userId << ", project ID: " << idProject << ", filename: " << file_str << ", type: " << type;
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    std::filesystem::path filepath(file_str);

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, userId, filepath, type](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }


            try{
                if(type == "file"){
                    room->createFile(filepath);
                }else if(type == "directory"){
                    room->createDirectory(filepath);
                }else{
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'type' doit être 'file' ou 'directory'.");
                    ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                    LOG_ERROR << "[WORKSPACE] Invalid file type parameter for project ID: " << idProject << ", type: " << type;
                    return;
                }
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Error creating file or directory for project ID: " << idProject << ", error: " << e.what();
                return;
            }
            room->broadcastTreechangeNotification();

            
            ResponseHelper::sendEmpty(callback, drogon::k201Created);
            LOG_INFO << "[WORKSPACE] Successfully created " << type << " for project ID: " << idProject << ", filename: " << filepath.string();
            return;
        });
}

void ProjectWorkspaceController::deleteProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){    
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    HttpReqReader reader(req);
    int fileId = reader.getInt("fileId", HttpReqReader::Source::Query);
    LOG_INFO << "[WORKSPACE] Deleting project file or directory for user ID: " << userId << ", project ID: " << idProject << ", file ID: " << fileId;
    if(reader.rejectIfInvalid(callback)){
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, fileId, idProject, userId](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }

            std::optional<std::string> mainOpt = room->getFilenameFromId(room->getMainFileId());
            std::optional<std::string> targetOpt = room->getFilenameFromId(fileId);
            std::filesystem::path mainPath;
            std::filesystem::path targetPath;
            if(targetOpt.has_value() && mainOpt.has_value()){
                mainPath = std::filesystem::weakly_canonical(PROJECTS_PATH / std::to_string(idProject) / mainOpt.value());
                targetPath = std::filesystem::weakly_canonical(PROJECTS_PATH / std::to_string(idProject) / targetOpt.value());
            }else if(!targetOpt.has_value()){
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("File ID not found in the project."));
                LOG_ERROR << "[WORKSPACE] File ID not found in project for project ID: " << idProject << ", fileId: " << fileId;
                return;
            }else if(!mainOpt.has_value()){
                LOG_WARN << "[WORKSPACE] Main file not found in project for project ID: " << idProject;
            }


            if(fileId == room->getMainFileId() || FilepathHelper::isParentOf(targetPath, mainPath)){
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage("Cannot delete the main file of the project."));
                LOG_ERROR << "[WORKSPACE] Can't delete main file for project ID: " << idProject << ", file ID: " << fileId;
                return;
            }

            try{
                room->deleteFileOrDirectory(fileId);
                room->broadcastTreechangeNotification();
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                LOG_INFO << "[WORKSPACE] Error deleting file or directory for project ID: " << idProject << ", error: " << e.what();
                return;
            }

            ResponseHelper::sendEmpty(callback, drogon::k200OK);
            LOG_INFO << "[WORKSPACE] Successfully deleted file or directory for project ID: " << idProject << ", file ID: " << fileId;
            return; 

        });

}

void ProjectWorkspaceController::renameProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    HttpReqReader reader(req);
    int fileId = reader.getInt("fileId", HttpReqReader::Source::Body);
    std::string newFilename = reader.getString("newFilename", HttpReqReader::Source::Body);
    LOG_INFO << "[WORKSPACE] Renaming project file or directory for user ID: " << userId << ", project ID: " << idProject << ", file ID: " << fileId << ", new filename: " << newFilename;
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, fileId, userId, newFilename](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }

            try{std::optional<std::string> tmpOpt = room->getFilenameFromId(room->getMainFileId());
                if(!tmpOpt.has_value()){
                    LOG_WARN << "[WORKSPACE] Main file not found in project for project ID: " << idProject;
                }
                std::string oldMain = tmpOpt.value_or("");

                room->moveFileOrDirectory(fileId, newFilename, true);

                tmpOpt = room->getFilenameFromId(room->getMainFileId());
                if(!tmpOpt.has_value()){
                    LOG_WARN << "[WORKSPACE] Main file not found in project after moving for project ID: " << idProject;
                }
                std::string newMain = tmpOpt.value_or("");
                if(newMain != oldMain){ //|| room->getMainFileId() == fileId){
                    MainFileHandler::setMainFile(idProject, room->getMainFileId(),
                        [idProject, callback](const std::string& filename){
                            LOG_INFO << "[PROJECT] Main file for project "<< idProject << " changed successfully to: " << filename;
                            return;
                        },
                        [idProject, callback](MainFileHandler::DenyReason reason, const std::string& msg ){
                            if(reason == MainFileHandler::DenyReason::NotFound){
                                LOG_ERROR << "[PROJECT] Change main file failed for project ID: " << idProject << " : project not found.";
                            }else if(reason == MainFileHandler::DenyReason::DbError){
                                LOG_ERROR << "[PROJECT] Database error during change main file for project ID: " << idProject;
                            }else{
                                LOG_ERROR << "[PROJECT] Unknown error during change main file for project ID: " << idProject;
                            }
                            return;
                        });
                }
                room->broadcastTreechangeNotification();
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Error renaming file or directory for project ID: " << idProject << ", error: " << e.what();
                return;
            }

            ResponseHelper::sendEmpty(callback, drogon::k200OK);
            LOG_INFO << "[WORKSPACE] Successfully renamed file or directory for project ID: " << idProject << ", file ID: " << fileId << ", new filename: " << newFilename;
            return;
        });

    
}

void ProjectWorkspaceController::moveProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    HttpReqReader reader(req);
    int fileId = reader.getInt("fileId", HttpReqReader::Source::Body);
    int newDirId = reader.getInt("newDirId", HttpReqReader::Source::Body);
    LOG_INFO << "[WORKSPACE] Moving project file or directory for user ID: " << userId << ", project ID: " << idProject << ", file ID: " << fileId << ", dir ID: " << newDirId;
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, fileId, userId, newDirId](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }


            //Reconstruction du chemin depuis l'id du nouveau dossier.
            std::optional<std::string> newDirPathOpt = room->getFilenameFromId(newDirId);
            if(!newDirPathOpt.has_value()){
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("New directory ID not found in the project."));
                LOG_ERROR << "[WORKSPACE] New directory ID not found in project for project ID: " << idProject << ", newDirId: " << newDirId;
                return;
            }
            std::filesystem::path newDirPath(newDirPathOpt.value());
            if(!std::filesystem::is_directory(PROJECTS_PATH / std::to_string(idProject) / newDirPath)){
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage("Selected element is not a directory."));
                LOG_ERROR << "[WORKSPACE] Element ID: " << newDirId << " is not a directory for project ID: " << idProject;
                return;
            }

            std::optional<std::string> targetOpt = room->getFilenameFromId(fileId);
            if(!targetOpt.has_value()){
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("File ID not found in the project."));
                LOG_ERROR << "[WORKSPACE] File ID not found in project for project ID: " << idProject << ", fileId: " << fileId;
                return;
            }
            std::filesystem::path targetPath(targetOpt.value());
            
            std::filesystem::path newPath( newDirPath / targetPath.filename());

            try{
                std::optional<std::string> tmpOpt = room->getFilenameFromId(room->getMainFileId());
                if(!tmpOpt.has_value()){
                    LOG_WARN << "[WORKSPACE] Main file not found in project for project ID: " << idProject;
                }
                std::string oldMain = tmpOpt.value_or("");

                room->moveFileOrDirectory(fileId, newPath.string(), false);

                tmpOpt = room->getFilenameFromId(room->getMainFileId());
                if(!tmpOpt.has_value()){
                    LOG_WARN << "[WORKSPACE] Main file not found in project after moving for project ID: " << idProject;
                }
                std::string newMain = tmpOpt.value_or("");

                if(oldMain != newMain){ //|| room->getMainFileId() == fileId){
                    MainFileHandler::setMainFile(idProject, room->getMainFileId(),
                        [idProject, callback](const std::string& filename){
                            LOG_INFO << "[PROJECT] Main file for project "<< idProject << " changed successfully to: " << filename;
                            return;
                        },
                        [idProject, callback](MainFileHandler::DenyReason reason, const std::string& msg ){
                            if(reason == MainFileHandler::DenyReason::NotFound){
                                LOG_ERROR << "[PROJECT] Change main file failed for project ID: " << idProject << " : project not found.";
                            }else if(reason == MainFileHandler::DenyReason::DbError){
                                LOG_ERROR << "[PROJECT] Database error during change main file for project ID: " << idProject;
                            }else{
                                LOG_ERROR << "[PROJECT] Unknown error during change main file for project ID: " << idProject;
                            }
                            return;
                        });
                }
                room->broadcastTreechangeNotification();

            }catch(const std::invalid_argument& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Invalid argument error moving file or directory for project ID: " << idProject << ", error: " << e.what();
                return;
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Error moving file or directory for project ID: " << idProject << ", error: " << e.what();
                return;
            }

            ResponseHelper::sendEmpty(callback, drogon::k200OK);
            LOG_INFO << "[WORKSPACE] Successfully moved file or directory for project ID: " << idProject << ", file ID: " << fileId << ", new path: " << newPath;
            return;
        });
}

bool ProjectWorkspaceController::checkPreconditon(const std::shared_ptr<ProjectRoom> room, int userId, int idProject, std::function<void (const drogon::HttpResponsePtr &)> callback){
    if (room == nullptr) {
        ResponseHelper::sendJson(callback, drogon::k404NotFound,
        JsonHelper::buildErrorMessage("Project is not open."));
        LOG_ERROR << "[WORKSPACE] Project room not found for project ID: " << idProject;
        return false;
    }else if(!room->isUserConnected(userId)){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("User is not connected to the project room.");
        ResponseHelper::sendJson(callback, drogon::k403Forbidden, jsonRoot);
        LOG_ERROR << "[WORKSPACE] User ID: " << userId << " is not connected to project room for project ID: " << idProject;
        return false;
    }

    return true;
}

void ProjectWorkspaceController::changeMainFile(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    HttpReqReader reader(req);
    int newMainFileId = reader.getInt("newMainFileId", HttpReqReader::Source::Body);
    LOG_INFO << "[PROJECT] Change main file request for project ID: " << idProject << " to new main file: " << newMainFileId;
    if(reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[PROJECT] Invalid request parameters.";
        return;
    }

    // $1 = idProject, $2 = userId
    std::string verifyOwnership = "SELECT p.id FROM projects p WHERE p.id = $1 AND p.id_owner = $2;";

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        verifyOwnership,
        [callback, idProject, newMainFileId](const drogon::orm::Result &result)
        {
            if (result.size() == 0)
            {
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Change main file failed : project not found or user is not the owner."));
                LOG_ERROR << "[PROJECT] Change main file failed for project ID: " << idProject << " : project not found or user is not the owner.";
                return;
            }

            // Update the main file in the database
            MainFileHandler::setMainFile(idProject, newMainFileId,
                [idProject, callback](const std::string& filename){
                    LOG_INFO << "[PROJECT] Main file for project "<< idProject << " changed successfully to: " << filename;
                    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildChangeMainFileMessage(idProject, filename));
                    return;
                },
                [idProject, callback](MainFileHandler::DenyReason reason, const std::string& msg ){
                    if(reason == MainFileHandler::DenyReason::NotFound){
                        ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Change main file failed : project not found."));
                        LOG_ERROR << "[PROJECT] Change main file failed for project ID: " << idProject << " : project not found.";
                    }else if(reason == MainFileHandler::DenyReason::DbError){
                        ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during change main file."));
                        LOG_ERROR << "[PROJECT] Database error during change main file for project ID: " << idProject;
                    }else{
                        ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Unknown error during change main file."));
                        LOG_ERROR << "[PROJECT] Unknown error during change main file for project ID: " << idProject;
                    }
                    return;
                });
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[PROJECT] DB Exception during change main file: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during change main file."));
            return;
        },
        idProject, userId
    );

}

void ProjectWorkspaceController::importFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    LOG_INFO << "[WORKSPACE] Importing file into project ID: " << idProject << " for user ID: " << userId;

    
    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, userId, req](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(checkPreconditon(room, userId, idProject, callback) == false){
                return;
            }

            drogon::MultiPartParser parser;
            if (parser.parse(req) != 0 || parser.getFiles().empty()) {
                ResponseHelper::sendJson(callback, k400BadRequest, JsonHelper::buildErrorMessage("Missing file."));
                LOG_ERROR << "[WORKSPACE] Missing file in import request for project ID: " << idProject;
                return;
            }
            const auto& file = parser.getFiles()[0];
            try{
                room->importFile(file);
                room->broadcastTreechangeNotification();
            }catch(const std::invalid_argument& e){
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage(e.what()));
                LOG_ERROR << "[WORKSPACE] Invalid argument error during file import for project ID: " << idProject << ", error: " << e.what();
                return;
            }catch(const std::exception& e){    
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage(e.what()));
                LOG_ERROR << "[WORKSPACE] Error during file import for project ID: " << idProject << ", error: " << e.what();
                return;
            }

            LOG_INFO << "[WORKSPACE] Successfully imported file into project ID: " << idProject;
            ResponseHelper::sendEmpty(callback, drogon::k200OK);
            return;

        });
        
}

void ProjectWorkspaceController::exportLog(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    LOG_INFO << "[WORKSPACE] Exporting log for project ID: " << idProject << " for user ID: " << userId;

    HttpReqReader reader(req);
    std::uint64_t cursor = reader.getInt("cursor", HttpReqReader::Source::Query);
    if(reader.rejectIfInvalid(callback)){
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback,
        [callback, idProject, userId, cursor](){
        std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
        if(checkPreconditon(room, userId, idProject, callback) == false){
            return;
        }
        const LogChunk log = room->readLogFrom(cursor);

        ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildNewLogHttpMessage(log.content, log.cursor, log.reset));
    });
}