#pragma once

#include <mutex>
#include <unordered_map>
#include <memory>
#include "services/projectRoom.h"

class RoomManager {
public:
    RoomManager():_rooms(),_mutex(){}
    ~RoomManager(){}
    std::shared_ptr<ProjectRoom> getRoom(int roomId);
    void addRoom(int roomId);
    void deleteRoom(int roomId);


private:
    std::unordered_map<int, std::shared_ptr<ProjectRoom>> _rooms;
    std::mutex _mutex;
};