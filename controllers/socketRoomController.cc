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
            LOG_ERROR << "[SOCKET] Erreur lors de l'analyse du message JSON : " << e.what() ;
            wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Erreur lors de l'analyse du message JSON : " + std::string(e.what()))));
            return;
        }

        std::string action = json.get(JsonHelper::ACTION_KEY, "").asString();

        if (action == JsonHelper::DIFF_ACTION) {
            LOG_INFO << "[SOCKET] Received diff from user ID: " << context->id << " in room ID: " << context->room;
            auto diff = json.get(JsonHelper::DIFF_PATCH_KEY, "").asString();
            this->receiveDiffFromUser(context, diff);

        } else if(action == JsonHelper::SWITCH_FILE_ACTION){
            int newFile = json.get(JsonHelper::SWITCH_FILENAME_KEY, -1).asInt();
            LOG_INFO << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " is switching to file: " << newFile;
            switchUserFile(context, newFile, wsConnPtr);

        } else if(action == JsonHelper::NEW_RENDER_ACTION){
            // LOG_INFO << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " requested new render check.";
            int64_t oldTimestamp = json.get(JsonHelper::TIMESTAMP_KEY, 0).asInt64();
            verifyNewRenderRequest(context, oldTimestamp, wsConnPtr);
        }else if(action == JsonHelper::NEW_LOG_ACTION){
            std::uint64_t cursor = json.get(JsonHelper::CURSOR_KEY, 0).asUInt64();
            //LOG_INFO << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " requested new log from cursor: " << cursor;
            verifyNewLogRequest(context, cursor, wsConnPtr);
        }else {
            LOG_ERROR << "[SOCKET] Action inconnue reçue : " << action;
        }


    }
}

void SocketRoomController::handleNewConnection(const HttpRequestPtr &req, const WebSocketConnectionPtr& wsConnPtr)
{
    int roomId = std::atoi(req->getParameter("room").c_str());
    //std::string name = req->getParameter("name");
    //std::string workingFile = req->getParameter("filename");
    

    auto context = std::make_shared<UserContext>();
    context->id = req->session()->get<int>("userId"); // filtre avant pour vérifier que user est co . Cela refuse le handshake si user pas co
    context->name = "name";
    context->room = roomId;
    context->workingFile = -1;

    LOG_INFO << "[SOCKET] New connection request for room ID: " << roomId << " from user ID: " << context->id;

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
    [this, roomId, wsConnPtr, context](bool canWrite){ // onAuthorized
        context->canWrite = canWrite;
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
            if(r->isEmpty()){
                _roomManager->deleteRoom(context->room);
                LOG_INFO << "[SOCKET] Room ID: " << context->room << " is empty and has been deleted.";
            }
        }
    }
}

void SocketRoomController::connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection){
    std::shared_ptr<ProjectRoom> r = _roomManager->getRoom(roomId);
    auto context = userConnection->getContext<UserContext>();
    if(r == nullptr){
        try {
            _roomManager->addRoom(roomId);
            r = _roomManager->getRoom(roomId);
        } 
        catch (const std::exception& e) {
            LOG_ERROR << "Problème lors de la connexion : " << e.what();
            // Ferme la connexion du client car le projet n'a pas pu être créé
            userConnection->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Problème lors de la connexion : " + std::string(e.what()))));
            userConnection->shutdown(drogon::CloseCode::kViolation, "Problème lors de la connexion : " + std::string(e.what()));
            _roomManager->deleteRoom(roomId); // Supprime la room si elle a été créée mais qu'il y a eu un problème
            return;
        }
    }

    context->workingFile = r->getMainFileId();
    LOG_INFO << "[SOCKET] User ID: " << userConnection->getContext<UserContext>()->id << " connected to room ID: " << roomId;
    r->addUser(userConnection);
    userConnection->send(JsonHelper::jsonToString(JsonHelper::buildWsConnectedMessage()));
    
}


void SocketRoomController::receiveDiffFromUser(std::shared_ptr<UserContext> const & context, std::string const & message){
        if (!context) return;
        else if(context->workingFile==-1){
            LOG_ERROR << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " has no working file set. Cannot process diff.";
            return;
        }else if(context->canWrite == false){
            LOG_ERROR << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " does not have write access. Cannot process diff.";
            return;
        }

        // Trouver le salon de l'utilisateur
        auto room = _roomManager->getRoom(context->room);
        if (room) {
            // Ajouter le diff à la room
            room->addDiff(context->id, context->workingFile, message);
        }
}

void SocketRoomController::switchUserFile(std::shared_ptr<UserContext> & context, int const & newFileId, const WebSocketConnectionPtr& wsConnPtr){
    std::string newFile = _roomManager->getRoom(context->room)->getFilenameFromId(newFileId).value_or("");

    if(newFileId!=-1 and !newFile.empty() and _roomManager->getRoom(context->room)->fileExists(newFile)){
        LOG_INFO << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " switched to file: " << newFile;
        context->workingFile = newFileId;
    }else{
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Le fichier \""+newFile+"\" n'existe pas dans le projet.")));
        LOG_ERROR << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " attempted to switch to non-existent file: " << newFile;
    }
}

void SocketRoomController::verifyNewRenderRequest(std::shared_ptr<UserContext> const & context, int64_t oldTimestamp, const WebSocketConnectionPtr& wsConnPtr){
    if(!context){
        LOG_ERROR << "[SOCKET] Received new render check request from a null context.";
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Invalid user context.")));
        return;
    }
    auto room = _roomManager->getRoom(context->room);
    if(room){
        int64_t renderTs = room->getRenderTimestampMs();
        if(renderTs == -1){
            LOG_ERROR << "[SOCKET] Can't get render timestamp for project "<<context->room<<".";
            wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildNewRenderRespMessage(false, -1)));
            return;
        }
        bool hasNewer = renderTs > oldTimestamp;
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildNewRenderRespMessage(hasNewer, renderTs)));
    }else{
        LOG_ERROR << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " requested new render check but room does not exist.";
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Room does not exist.")));
    }
}

void SocketRoomController::verifyNewLogRequest(std::shared_ptr<UserContext> const & context, std::uint64_t cursor, const WebSocketConnectionPtr& wsConnPtr){
    if(!context){
        LOG_ERROR << "[SOCKET] Received new log request from a null context.";
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Invalid user context.")));
        return;
    }
    auto room = _roomManager->getRoom(context->room);
    if(room){
        std::uint64_t logSize = room->getLogSize();
        bool hasNewer = logSize != cursor;
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildNewLogWSMessage(hasNewer)));
    }else{
        LOG_ERROR << "[SOCKET] User ID: " << context->id << " in room ID: " << context->room << " requested new log but room does not exist.";
        wsConnPtr->send(JsonHelper::jsonToString(JsonHelper::buildErrorMessage("Room does not exist.")));
    }
}