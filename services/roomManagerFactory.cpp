#include "services/roomManagerFactory.h"

std::shared_ptr<RoomManager> RoomManagerFactory::getInstance() {
    static std::shared_ptr<RoomManager> instance = std::make_shared<RoomManager>(); // instancie un fois pour tout le monde et gère le thread safe pour éviter les multiples occurences à la création.
    return instance;
}