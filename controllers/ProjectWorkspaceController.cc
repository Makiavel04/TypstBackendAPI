#include "ProjectWorkspaceController.h"
#include "utils/jsonHelper.h"
#include "services/roomManagerFactory.h"
#include <services/projectRoom.h>

void ProjectWorkspaceController::getProjectTree(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    // Trouver le dossier du projet
    std::string path = PROJECTS_PATH + "/" + std::to_string(idProject);
    try{
        if (!std::filesystem::exists(path)) {
            Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de demander l'arborescence.");
            auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
            resp->setStatusCode(drogon::k404NotFound);
            std::cout << "Arbre inexistant demandé : " << path << std::endl;
            callback(resp);
            return;

        }else if(!std::filesystem::is_directory(path)){
            Json::Value jsonRoot = JsonHelper::buildErrorMessage("L'élément demandé n'est pas un projet.");
            auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
            resp->setStatusCode(drogon::k404NotFound);
            std::cout << "Faux arbre demandé : " << path << std::endl;
            callback(resp);
            return;
        }

    }catch (const std::filesystem::filesystem_error& e) {
            Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
            auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
    }
    std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
    // Récuperer l'arborescence du projet et convertir en JSON
    Json::Value jsonTree = JsonHelper::buildTreeMessage(room->createProjectTreeJson(path));
    auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonTree);
            std::cout << "Arbre ok demandé : " << path << std::endl;
    resp->setStatusCode(drogon::k200OK);
    callback(resp);
}


void ProjectWorkspaceController::getProjectFile(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    auto filename = req->getParameter("filename");
    if(filename.empty()){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'filename' est manquant.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    auto path = PROJECTS_PATH + "/" + std::to_string(idProject) + "/" + filename;
    if (!std::filesystem::exists(path)) {
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le fichier demandé n'existe pas : "+ filename);
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k404NotFound);
        std::cout << "Fichier inexistant demandé : " << path << std::endl;
        callback(resp);
        return;
    }

    auto resp = drogon::HttpResponse::newFileResponse(path, filename);
    resp->setStatusCode(drogon::k200OK);
    callback(resp);


}



void ProjectWorkspaceController::createProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
    if(room == nullptr){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de créer un fichier ou un dossier.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k404NotFound);
        callback(resp);
        return;
    }

    std::string filename = req->getParameter("filename");
    std::string type = req->getParameter("type"); // "file" ou "directory"

    if(filename.empty() || type.empty()){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Les paramètres 'filename' et 'type' sont requis.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    try{
        if(type == "file"){
            room->createFile(filename);
        }else if(type == "directory"){
            room->createDirectory(filename);
        }else{
            Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'type' doit être 'file' ou 'directory'.");
            auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
            resp->setStatusCode(drogon::k400BadRequest);
            callback(resp);
            return;
        }
    }catch(const std::exception& e){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }
    room->broadcastTreechangeNotification();

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    callback(resp);
    
}

void ProjectWorkspaceController::deleteProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
    if(room == nullptr){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de supprimer un fichier ou un dossier.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k404NotFound);
        callback(resp);
        return;
    }
    std::string fileIdStr = req->getParameter("fileId");
    if(fileIdStr.empty()){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'fileId' est requis.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    int fileId = stoi(fileIdStr);
    try{
        room->deleteFileOrDirectory(fileId);
        room->broadcastTreechangeNotification();
    }catch(const std::exception& e){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    callback(resp);
}

void ProjectWorkspaceController::renameProjectFileOrDirectory(const drogon::HttpRequestPtr& req, std::function<void (const drogon::HttpResponsePtr &)> &&callback, int idProject){
    std::shared_ptr<ProjectRoom> room = RoomManagerFactory::getInstance()->getRoom(idProject);
    if(room == nullptr){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le projet demandé n'existe pas. Veuillez créer le projet avant de supprimer un fichier ou un dossier.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k404NotFound);
        callback(resp);
        return;
    }
    std::string fileIdStr = req->getParameter("fileId");
    if(fileIdStr.empty()){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage("Le paramètre 'fileId' est requis.");
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    int fileId = stoi(fileIdStr);
    std::string newFilename = req->getParameter("newFilename");
    try{
        room->renameFileOrDirectory(fileId, newFilename);
        room->broadcastTreechangeNotification();
    }catch(const std::exception& e){
        Json::Value jsonRoot = JsonHelper::buildErrorMessage(e.what());
        auto resp = drogon::HttpResponse::newHttpJsonResponse(jsonRoot);
        resp->setStatusCode(drogon::k400BadRequest);
        callback(resp);
        return;
    }

    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(drogon::k200OK);
    callback(resp);
}
