#include "services/roomLiveAccess.h"
#include "services/roomManagerFactory.h"


void RoomLiveAccess::updateUserAccessInRoom(int idProject, int targetUserId, bool isWriteable) {
    std::shared_ptr<ProjectRoom> r = RoomManagerFactory::getInstance()->getRoom(idProject);
    if (r != nullptr) {
        r->updateUserAccess(targetUserId, isWriteable);
    }
}

void RoomLiveAccess::revokeUserAccessInRoom(int idProject, int targetUserId) {
    std::shared_ptr<ProjectRoom> r = RoomManagerFactory::getInstance()->getRoom(idProject);
    if (r != nullptr) {
        r->revokeUserAccess(targetUserId);
    }
}