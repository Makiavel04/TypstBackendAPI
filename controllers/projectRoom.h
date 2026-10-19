#pragma once

#include <drogon/WebSocketController.h>


class ProjectRoom {
    public:
        ProjectRoom(int id):_roomId(id){}
        ~ProjectRoom(){}

        void addUser(const drogon::WebSocketConnectionPtr& user);
        void removeUser(const drogon::WebSocketConnectionPtr& user);
        void broadcast(std::string msg);
    private: 
        int _roomId;
        std::unordered_set<drogon::WebSocketConnectionPtr> _usersConnection;

    
};