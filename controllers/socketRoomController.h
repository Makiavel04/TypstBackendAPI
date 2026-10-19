#pragma once

#include <drogon/WebSocketController.h>
#include "controllers/projectRoom.h"

using namespace drogon;

struct UserContext{
    int id;
    std::string name;
    int room;
};

class socketRoomController : public drogon::WebSocketController<socketRoomController>
{
  public:
    void handleNewMessage(const WebSocketConnectionPtr&,
                                  std::string &&,
                                  const WebSocketMessageType &) override;
    void handleNewConnection(const HttpRequestPtr &,
                                     const WebSocketConnectionPtr&) override;
    void handleConnectionClosed(const WebSocketConnectionPtr&) override;
    
    WS_PATH_LIST_BEGIN
    WS_PATH_ADD("/rooms", Get);
    // list path definitions here;
    // WS_PATH_ADD("/path", "filter1", "filter2", ...);
    WS_PATH_LIST_END

  private:
    void connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection);
    std::shared_ptr<ProjectRoom> getRoom(const int& roomId);

    std::unordered_map<int, std::shared_ptr<ProjectRoom>> _rooms;
};
