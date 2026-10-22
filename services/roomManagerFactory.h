#pragma once
#include <memory>
#include "services/roomManager.h"

class RoomManagerFactory {
public:
    static std::shared_ptr<RoomManager> getInstance();
};