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

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, false, callback,
        [idProject, callback](){ // S'exécute uniquement si l'accès est authorisé.
            
            // Trouver le dossier du projet
            std::filesystem::path path = PROJECTS_PATH / std::to_string(idProject);
            try{
                if (!std::filesystem::exists(path)) {
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage("Project doesn't exists. Please create it before accessing it.");
                    std::cout << "Arbre inexistant demandé : " << path.string() << std::endl;
                    ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                    return;

                }else if(!std::filesystem::is_directory(path)){
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage("This is not a valid project.");
                    std::cout << "Faux arbre demandé : " << path << std::endl;
                    ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                    return;
                }

            }catch (const std::filesystem::filesystem_error& e) {
                    Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                    ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                    return;
            }

            // Envoyer l'arborescence
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            // Récuperer l'arborescence du projet et convertir en JSON
            if (room == nullptr) {
                ResponseHelper::sendJson(callback, drogon::k404NotFound,
                    JsonHelper::buildErrorMessage("Le projet n'est pas ouvert..."));
                return;
            }
            Json::Value jsonTree = JsonHelper::buildTreeMessage(room->getProjectTreeJson());
            std::cout << "Arbre ok demandé : " << path << std::endl;
            ResponseHelper::sendJson(callback, drogon::k200OK, jsonTree);
        });
}


void ProjectWorkspaceController::getProjectFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    HttpReqReader reader(req);
    std::string filename =  reader.getString("filename", HttpReqReader::Source::Query);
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
                return;
            }

            // Récupération du fichier.
            auto fullpath = PROJECTS_PATH / std::to_string(idProject) / filename;

            if (!std::filesystem::exists(fullpath)) {
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("File doesn't exists on the server : "+ filename);
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                return;
            }


            auto resp = drogon::HttpResponse::newFileResponse(fullpath, filename);
            resp->setStatusCode(drogon::k200OK);
            callback(resp);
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
                    return;
                }
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, jsonRoot);
                return;
            }
            room->broadcastTreechangeNotification();

            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k200OK);
            callback(resp);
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
    if(reader.rejectIfInvalid(callback)){
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, fileId, idProject](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de supprimer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                return;
            }
            try{
                room->deleteFileOrDirectory(fileId);
                room->broadcastTreechangeNotification();
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
                return;
            }

            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k200OK);
            callback(resp);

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
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, fileId, newFilename](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de renommer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                return;
            }

            try{
                room->moveFileOrDirectory(fileId, newFilename, true);
                room->broadcastTreechangeNotification();
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, jsonRoot);
                return;
            }

            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k200OK);
            callback(resp);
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
    if (reader.rejectIfInvalid(callback)) {
        return;
    }

    
    // std::string fileIdStr = req->getParameter("fileId");
    // if(fileIdStr.empty()){
    //     Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'fileId' est requis.");
    //     ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
    //     return;
    // }
    // int fileId = stoi(fileIdStr);
    
    
    
    // std::string newPath = req->getParameter("newPath");
    // if(newPath.empty()){
    //     Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'newPath' est requis.");
    //     ResponseHelper::sendJson(callback, drogon::k400BadRequest, jsonRoot);
    //     return;
    // }

    ProjectAccessGuard::checkProjectAccessHttp(userId, idProject, true, callback,
        [callback, idProject, fileId, newPath](){
            std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
            if(room == nullptr){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de déplacer un fichier ou un dossier.");
                ResponseHelper::sendJson(callback, drogon::k404NotFound, jsonRoot);
                return;
            }

            try{
                room->moveFileOrDirectory(fileId, newPath, false);
                room->broadcastTreechangeNotification();
            }catch(const std::exception& e){
                Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, jsonRoot);
                return;
            }

            auto resp = drogon::HttpResponse::newHttpResponse();
            resp->setStatusCode(drogon::k200OK);
            callback(resp);
        });

    
}

