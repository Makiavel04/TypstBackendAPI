#pragma once

class RoomLiveAccess {
public:
    static void updateUserAccessInRoom(int idProject, int targetUserId, bool canWrite);
    static void revokeUserAccessInRoom(int idProject, int targetUserId);
};