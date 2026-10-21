#include "socketRoomController.h"
#include <drogon/utils/Utilities.h>
#include "utils/jsonHelper.h"
int id_count = 1;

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
            wsConnPtr->send(JsonHelper::makeErrorMessage("Erreur lors de l'analyse du message JSON : " + std::string(e.what())));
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
    context->id = id_count++; // Pour le test car universel
    context->name = name;
    context->room = roomId;
    context->workingFile = workingFile;

    wsConnPtr->setContext(context);

    this->connectUserToRoom(roomId, wsConnPtr);
}

void SocketRoomController::handleConnectionClosed(const WebSocketConnectionPtr& wsConnPtr)
{
    auto context = wsConnPtr->getContext<UserContext>();
    if(context != nullptr){
        auto r = this->getRoom(context->room);
        if(r!=nullptr){
            r->removeUser(wsConnPtr);
        }
    }
}

void SocketRoomController::connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection){
    std::shared_ptr<ProjectRoom> r = this->getRoom(roomId);
    if(r == nullptr){
        auto context = userConnection->getContext<UserContext>();
        try {
            r = std::make_shared<ProjectRoom>(roomId);
            _rooms[roomId] = r;
            if(!r->fileExists(context->workingFile)){
                userConnection->send(JsonHelper::makeErrorMessage("Le fichier \""+context->workingFile+"\" n'existe pas dans le projet."));
                userConnection->forceClose();
                return;
            }
        } 
        catch (const std::exception& e) {
            std::cerr << "Impossible d'instancier la room : " << e.what() << std::endl;
            // Ferme la connexion du client car le projet n'a pas pu être créé
            userConnection->send(JsonHelper::makeErrorMessage("Impossible d'instancier la room : " + std::string(e.what())));
            userConnection->forceClose();
            return;
        }
    }

    r->addUser(userConnection);
    //userConnection->send("Connecter au projet de la room "+roomId);
    
}
std::shared_ptr<ProjectRoom> SocketRoomController::getRoom(const int&  roomId) {
    auto it = _rooms.find(roomId);
    if (it != _rooms.end()) {
        return it->second; // Renvoie le shared_ptr existant
    }
    return nullptr; // Renvoie un nullptr si non trouvé
}

void SocketRoomController::receiveDiffFromUser(std::shared_ptr<UserContext> const & context, std::string const & message){
        if (!context) return;

        // Trouver le salon de l'utilisateur
        auto room = this->getRoom(context->room);
        if (room) {
            // Ajouter le diff à la room
            room->addDiff(context->id, context->workingFile, message);
        }
}

void SocketRoomController::switchUserFile(std::shared_ptr<UserContext> & context, std::string const & newFile, const WebSocketConnectionPtr& wsConnPtr){
    if(!newFile.empty() and getRoom(context->room)->fileExists(newFile)){

        context->workingFile = newFile;
    }else{
        wsConnPtr->send(JsonHelper::makeErrorMessage("Le fichier \""+newFile+"\" n'existe pas dans le projet."));
    }
}