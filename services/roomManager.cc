#include "services/roomManager.h"

std::shared_ptr<ProjectRoom> RoomManager::getRoom(int roomId) {
    std::lock_guard<std::mutex> lock(_mutex);
    auto it = _rooms.find(roomId);
    if (it != _rooms.end()) {
        return it->second; // Renvoie le shared_ptr existant
    }
    return nullptr; // Renvoie un nullptr si non trouvé
}

void RoomManager::addRoom(int roomId) {
    std::lock_guard<std::mutex> lock(_mutex);
    if (_rooms.find(roomId) == _rooms.end()) { //Si arrive à la fin sans trouver
        _rooms[roomId] = std::make_shared<ProjectRoom>(roomId);
    }
}

void RoomManager::deleteRoom(int roomId) {
    std::lock_guard<std::mutex> lock(_mutex);
    if(_rooms.find(roomId) != _rooms.end()) { // Si trouve avant la fin
        _rooms.erase(roomId);
    }
}