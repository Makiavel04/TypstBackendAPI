#pragma once
#include <memory>
#include "services/roomManager.h"

/**
 * @brief Factory class for creating and managing instances of RoomManager.
 * 
 * This class provides a static method to retrieve a shared instance of RoomManager.
 */
class RoomManagerFactory {
public:
    /**
     * @brief Retrieves a shared instance of RoomManager.
     * 
     * @return A shared pointer to the RoomManager instance.
     */
    static std::shared_ptr<RoomManager> getInstance();
};