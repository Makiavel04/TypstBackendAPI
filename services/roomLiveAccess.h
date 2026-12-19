#pragma once

/**
 * @brief Class for managing live access of users in rooms.
 * 
 * This class provides static methods to update and revoke live user access in a room based on the project ID and user ID.
 */
class RoomLiveAccess {
public:
    /**
     * @brief Updates the access permissions of a user in a live room.
     * 
     * @param idProject The ID of the project (room) where access is to be updated.
     * @param targetUserId The ID of the user whose access is to be updated.
     * @param canWrite A boolean indicating whether the user should have write access (true) or read-only access (false).
     */
    static void updateUserAccessInRoom(int idProject, int targetUserId, bool canWrite);

    /**
     * @brief Revokes the access of a user in a live room.
     * 
     * @param idProject The ID of the project (room) where access is to be revoked.
     * @param targetUserId The ID of the user whose access is to be revoked.
     */
    static void revokeUserAccessInRoom(int idProject, int targetUserId);
};