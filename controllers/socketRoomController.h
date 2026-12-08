#pragma once

#include <drogon/WebSocketController.h>
#include <services/roomManager.h>
#include <services/roomManagerFactory.h>

using namespace drogon;

struct UserContext{
    int id;
    std::string name;
    bool isWriteable;

    int room;
    std::string workingFile;
};

class SocketRoomController : public drogon::WebSocketController<SocketRoomController>
{
  public:
    void handleNewMessage(const WebSocketConnectionPtr&,
                                  std::string &&,
                                  const WebSocketMessageType &) override;
    void handleNewConnection(const HttpRequestPtr &,
                                     const WebSocketConnectionPtr&) override;
    void handleConnectionClosed(const WebSocketConnectionPtr&) override;
    
    WS_PATH_LIST_BEGIN
    WS_PATH_ADD("back/projects/rooms", Get, "AuthFilter");
    // list path definitions here;
    // WS_PATH_ADD("/path", "filter1", "filter2", ...);
    WS_PATH_LIST_END

  private:
    void connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection);

    // Processing json requests 
    void receiveDiffFromUser(std::shared_ptr<UserContext> const & context, std::string const & message);
    void switchUserFile(std::shared_ptr<UserContext> & context, std::string const & newFile, const WebSocketConnectionPtr& wsConnPtr);
    
    
    std::shared_ptr<RoomManager> _roomManager = RoomManagerFactory::getInstance();
};
