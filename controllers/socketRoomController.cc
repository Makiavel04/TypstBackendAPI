#include "socketRoomController.h"

void socketRoomController::handleNewMessage(const WebSocketConnectionPtr& wsConnPtr, std::string &&message, const WebSocketMessageType &type)
{
    if (type == WebSocketMessageType::Text) {
        // 1. Récupérer le contexte de l'utilisateur (pour son pseudo)
        auto context = wsConnPtr->getContext<UserContext>();
        if (!context) return;

        std::string texteFinal = context->name + " a dit : " + message;

        // 2. Trouver le salon de l'utilisateur
        auto room = this->getRoom(context->room);
        if (room) {
            // 3. Diffuser le message à TOUS les utilisateurs de ce salon (méthode à créer dans ProjectRoom)
            room->broadcast(texteFinal);
        }
    }
}

void socketRoomController::handleNewConnection(const HttpRequestPtr &req, const WebSocketConnectionPtr& wsConnPtr)
{
    int roomId = std::atoi(req->getParameter("room").c_str());
    std::string name = req->getParameter("name");
    auto context = std::make_shared<UserContext>();
    context->id = 42; // Pour le test car universel
    context->name = name;
    context->room = roomId;

    wsConnPtr->setContext(context);

    this->connectUserToRoom(roomId, wsConnPtr);
}

void socketRoomController::handleConnectionClosed(const WebSocketConnectionPtr& wsConnPtr)
{
    auto context = wsConnPtr->getContext<UserContext>();
    auto r = this->getRoom(context->room);
    if(r!=nullptr){
        r->removeUser(wsConnPtr);
    }
}

void socketRoomController::connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection){
    std::shared_ptr<ProjectRoom> r = this->getRoom(roomId);
    if(r == nullptr){
        r = std::make_shared<ProjectRoom>(roomId);
        _rooms[roomId] = r;
    }

    r->addUser(userConnection);
    
}
std::shared_ptr<ProjectRoom> socketRoomController::getRoom(const int&  roomId) {
    auto it = _rooms.find(roomId);
    if (it != _rooms.end()) {
        return it->second; // Renvoie le shared_ptr existant
    }
    return nullptr; // Renvoie un nullptr si non trouvé
}
