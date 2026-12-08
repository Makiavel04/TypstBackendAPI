#include "socketRoomController.h"
#include <drogon/utils/Utilities.h>
#include "utils/jsonHelper.h"
#include "services/projectAccessGuard.h"

void SocketRoomController::handleNewMessage(const WebSocketConnectionPtr& wsConnPtr, std::string &&message, const WebSocketMessageType &type)
{
    if (type == WebSocketMessageType::Text) {
        auto context = wsConnPtr->getContext<UserContext>();
        
        // Parser le message JSON pour extraire les données
        Json::Value json;
        try{
            json = JsonHelper::parseJson(message);
        }catch(std::exception e){
            std::cerr << "Erreur lors de l'analyse du message JSON : " << e.what() << std::endl;
            wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Erreur lors de l'analyse du message JSON : " + std::string(e.what()))));
            return;
        }

        std::string action = json.get(JsonHelper::ACTION_KEY, "").asString();

        if (action == JsonHelper::DIFF_ACTION) {
            auto diff = json.get(JsonHelper::DIFF_PATCH_KEY, "").asString();
            this->receiveDiffFromUser(context, diff);

        } else if(action == JsonHelper::SWITCH_FILE_ACTION){
            std::string newFile = json.get(JsonHelper::SWITCH_FILENAME_KEY, "").asString();
            switchUserFile(context, newFile, wsConnPtr);

        }else {
            std::cerr << "Action inconnue reçue : " << action << std::endl;
        }



    }
}

void SocketRoomController::handleNewConnection(const HttpRequestPtr &req, const WebSocketConnectionPtr& wsConnPtr)
{
    int roomId = std::atoi(req->getParameter("room").c_str());
    std::string name = req->getParameter("name");
    std::string workingFile = req->getParameter("filename");
    

    auto context = std::make_shared<UserContext>();
    context->id = req->session()->get<int>("userId"); // filtre avant pour vérifier que user est co . Cela refuse le handshake si user pas co
    context->name = name;
    context->room = roomId;
    context->workingFile = workingFile;

    wsConnPtr->setContext(context);

    ProjectAccessGuard::checkProjectAccessWs(context->id, context->room, false,
        [wsConnPtr](const ProjectAccessGuard::DenyReason& reason){ //onDenied
        std::string msg;
        if(reason == ProjectAccessGuard::DenyReason::NotFoundOrForbidden){
            msg = "Project not found or access denied";
        }else{
            msg = "Internal server error when checking project access.";
        }
        wsConnPtr->shutdown(drogon::CloseCode::kViolation, msg);

    }, 
    [this, roomId, wsConnPtr, context](bool isWriteable){ // onAuthorized
        context->isWriteable = isWriteable;
        this->connectUserToRoom(roomId, wsConnPtr);
    });
}

void SocketRoomController::handleConnectionClosed(const WebSocketConnectionPtr& wsConnPtr)
{
    auto context = wsConnPtr->getContext<UserContext>();
    if(context != nullptr){
        auto r = _roomManager->getRoom(context->room);
        if(r!=nullptr){
            r->removeUser(wsConnPtr);
        }
    }
}

void SocketRoomController::connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection){
    std::shared_ptr<ProjectRoom> r = _roomManager->getRoom(roomId);
    if(r == nullptr){
        auto context = userConnection->getContext<UserContext>();
        try {
            _roomManager->addRoom(roomId);
            r = _roomManager->getRoom(roomId);

            if(!r->fileExists(context->workingFile)){
                throw std::invalid_argument("Le fichier \""+context->workingFile+"\" n'existe pas dans le projet.");
            }
        } 
        catch (const std::exception& e) {
            std::cerr << "Problème lors de la connexion : " << e.what() << std::endl;
            // Ferme la connexion du client car le projet n'a pas pu être créé
            userConnection->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Problème lors de la connexion : " + std::string(e.what()))));
            userConnection->forceClose();
            _roomManager->deleteRoom(roomId); // Supprime la room si elle a été créée mais qu'il y a eu un problème
            return;
        }
    }

    r->addUser(userConnection);
    //userConnection->send("Connecter au projet de la room "+roomId);
    
}


void SocketRoomController::receiveDiffFromUser(std::shared_ptr<UserContext> const & context, std::string const & message){
        if (!context) return;
        else if(context->workingFile.empty()){
            std::cerr << "L'utilisateur " << context->name << " (ID: " << context->id << ") n'a pas de fichier actif pour envoyer un diff." << std::endl;
            return;
        }else if(context->isWriteable == false){
            std::cerr << "L'utilisateur " << context->name << " (ID: " << context->id << ") n'a pas les droits d'écriture pour envoyer un diff." << std::endl;
            return;
        }

        // Trouver le salon de l'utilisateur
        auto room = _roomManager->getRoom(context->room);
        if (room) {
            // Ajouter le diff à la room
            room->addDiff(context->id, context->workingFile, message);
        }
}

void SocketRoomController::switchUserFile(std::shared_ptr<UserContext> & context, std::string const & newFile, const WebSocketConnectionPtr& wsConnPtr){
    if(!newFile.empty() and _roomManager->getRoom(context->room)->fileExists(newFile)){

        context->workingFile = newFile;
    }else{
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Le fichier \""+newFile+"\" n'existe pas dans le projet.")));
    }
}