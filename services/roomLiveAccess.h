#pragma once

class RoomLiveAccess {
public:
    static void updateUserAccessInRoom(int idProject, int targetUserId, bool isWriteable);
    static void revokeUserAccessInRoom(int idProject, int targetUserId);
};