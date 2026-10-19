#include "controllers/projectRoom.h"
#include "controllers/socketRoomController.h"

void ProjectRoom::addUser(const drogon::WebSocketConnectionPtr& user){
    _usersConnection.insert(user);
    auto context = user->getContext<UserContext>();
    std::cout << "The room ("<<_roomId<<") was joined by "<<context->name<<"."<<std::endl;
}

void ProjectRoom::removeUser(const drogon::WebSocketConnectionPtr& user){
    _usersConnection.erase(user);
    auto context = user->getContext<UserContext>();
    std::cout << "The room ("<<_roomId<<") was quitted by "<<context->name<<"."<<std::endl;
}

void ProjectRoom::broadcast(std::string msg){
    std::cout<<"Broadcast for room ("<<_roomId<<") with message : \""<<msg<<"\""<<std::endl;
    for(auto user : _usersConnection){
        user->send(msg);
    }
}
