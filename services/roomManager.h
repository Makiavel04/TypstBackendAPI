#pragma once

#include <mutex>
#include <unordered_map>
#include <memory>
#include "services/projectRoom.h"

/**
 * @brief Manages multiple ProjectRoom instances.
 * 
 * This class provides methods to retrieve, add, and delete ProjectRoom instances based on their room IDs.
 * It ensures thread-safe access to the collection of rooms using a mutex.
 */
class RoomManager {
public:
    RoomManager():_rooms(),_mutex(){}
    ~RoomManager(){}
    /**
     * @brief Retrieves a shared pointer to the ProjectRoom instance associated with the given room ID.
     * 
     * @param roomId The ID of the room to retrieve.
     * @return A shared pointer to the ProjectRoom instance if it exists; otherwise, returns nullptr.
     */
    std::shared_ptr<ProjectRoom> getRoom(int roomId);
    /**
     * @brief Adds a new ProjectRoom instance associated with the given room ID.
     * 
     * @param roomId The ID of the room to add.
     */
    void addRoom(int roomId);
    /**
     * @brief Deletes the ProjectRoom instance associated with the given room ID.
     * 
     * @param roomId The ID of the room to delete.
     */
    void deleteRoom(int roomId);


private:
    /// @brief A map storing shared pointers to ProjectRoom instances, keyed by their room IDs.
    std::unordered_map<int, std::shared_ptr<ProjectRoom>> _rooms;
    /// @brief A mutex to ensure thread-safe access to the _rooms map.
    std::mutex _mutex;
};