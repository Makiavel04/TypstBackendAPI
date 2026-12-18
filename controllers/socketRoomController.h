#pragma once

#include <drogon/WebSocketController.h>
#include <services/roomManager.h>
#include <services/roomManagerFactory.h>

using namespace drogon;

/**
 * @brief Context associated with a user connected to a WebSocket room.
 */
struct UserContext{
    int id;
    std::string name;
    bool canWrite;

    int room;
    int workingFile;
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
    WS_PATH_ADD("/back/projects/rooms", Get, "AuthFilter");
    // list path definitions here;
    // WS_PATH_ADD("/path", "filter1", "filter2", ...);
    WS_PATH_LIST_END

  private:
    /**
     * @brief Connects a user to a room.
     * 
     * @param roomId The ID of the room to connect the user to.
     * @param userConnection The WebSocket connection of the user.
     */
    void connectUserToRoom(int roomId, const WebSocketConnectionPtr& userConnection);

    // Processing json requests 
    /**
     * @brief Processes a JSON message received from a user.
     * 
     * @param context The context of the user sending the message.
     * @param message The JSON message received from the user.
     */
    void receiveDiffFromUser(std::shared_ptr<UserContext> const & context, std::string const & message);
    /**
     * @brief Processes a request to switch the working file for a user.
     * 
     * @param context The context of the user requesting the file switch.
     * @param newFileId The ID of the new file to switch to.
     * @param wsConnPtr The WebSocket connection of the user.
     */
    void switchUserFile(std::shared_ptr<UserContext> & context, int const & newFileId, const WebSocketConnectionPtr& wsConnPtr);
    /**
     * @brief Processes a request to change the main file of the project.
     * 
     * @param context The context of the user requesting the main file change.
     * @param newMainFileId The ID of the new main file to set.
     * @param wsConnPtr The WebSocket connection of the user.
     */
    void verifyNewRenderRequest(std::shared_ptr<UserContext> const & context, int64_t oldTimestamp, const WebSocketConnectionPtr& wsConnPtr);
    /**
     * @brief Processes a request to change the main file of the project.
     * 
     * @param context The context of the user requesting the main file change.
     * @param newMainFileId The ID of the new main file to set.
     * @param wsConnPtr The WebSocket connection of the user.
     */
    void verifyNewLogRequest(std::shared_ptr<UserContext> const & context, std::uint64_t cursor, const WebSocketConnectionPtr& wsConnPtr);
    
    std::shared_ptr<RoomManager> _roomManager = RoomManagerFactory::getInstance();
};
