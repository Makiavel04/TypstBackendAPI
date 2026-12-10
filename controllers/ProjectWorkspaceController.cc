#include "ProjectWorkspaceController.h"
#include "utils/jsonHelper.h"
#include "utils/ResponseHelper.h"
#include "utils/SessionHelper.h"
#include "services/roomManagerFactory.h"
#include "services/projectRoom.h"
#include "services/projectAccessGuard.h"
#include "utils/HttpReqReader.h"
#include "utils/filepathHelper.h"

void ProjectWorkspaceController::getProjectTree(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    LOG_INFO << "[WORKSPACE] Fetching project tree for user ID: " << userId << " and project ID: " << idProject;
    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback,
        [idProject, callback](){ // S'exécute uniquement si l'accès est authorisé.
            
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

            // Envoyer l'arborescence
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            // Récuperer l'arborescence du projet et convertir en JSON
            if (room == nullptr) {
                ResponseHelper::sendJson(callback, drogon::k404NotFound,
                    JsonHelper::buildErrorMessage("Le projet n'est pas ouvert."));
                LOG_ERROR << "[WORKSPACE] Project room not found for project ID: " << idProject;
                return;
            }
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
    std::string filename =  reader.getString("filename", HttpReqReader::Source::Query); //TODO : Passer à un ID ?

    LOG_INFO << "[WORKSPACE] Fetching project file for user ID: " << userId << ", project ID: " << idProject << ", filename: " << filename;

    if(reader.rejectIfInvalid(callback)){
        return;
    }
    
    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback,
        [callback, idProject, filename](){

            auto rootPath = PROJECTS_PATH / std::to_string(idProject);
            std::filesystem::path targetPath(filename);    
            if(FilepathHelper::verifyPathTraversal(rootPath, targetPath) == false){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Access to the file denied.");
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Path traversal attempt detected for project ID: " << idProject << ", filename: " << filename;
                return;
            }

            // Récupération du fichier.
            auto fullpath = PROJECTS_PATH / std::to_string(idProject) / filename;

            if (!std::filesystem::exists(fullpath)) {
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("File doesn't exists on the server : "+ filename);
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                LOG_ERROR << "[WORKSPACE] File not found for project ID: " << idProject << ", filename: " << filename;
                return;
            }


            auto resp = drogon::HttpResponse::newFileResponse(fullpath, filename);
            resp->setStatusCode(drogon::k200OK);
            callback(resp);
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
        [callback, idProject, filepath, type](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet ou lancer l'espace collaboratif avant de créer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Project room not found for project ID: " << idProject;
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
        [callback, fileId, idProject](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'est pas ouvert. Veuillez ouvrir le projet avant de supprimer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Project room not found for project ID: " << idProject;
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
        [callback, idProject, fileId, newFilename](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de renommer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Project room not found for project ID: " << idProject;
                return;
            }

            try{
                room->moveFileOrDirectory(fileId, newFilename, true);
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
    std::string newPath = reader.getString("newPath", HttpReqReader::Source::Body);
    LOG_INFO << "[WORKSPACE] Moving project file or directory for user ID: " << userId << ", project ID: " << idProject << ", file ID: " << fileId << ", new path: " << newPath;
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, fileId, newPath](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de déplacer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                LOG_ERROR << "[WORKSPACE] Project room not found for project ID: " << idProject;
                return;
            }

            try{
                room->moveFileOrDirectory(fileId, newPath, false);
                room->broadcastTreechangeNotification();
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

