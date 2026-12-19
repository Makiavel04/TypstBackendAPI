#pragma once
#include <string>
#include <functional>
#include <drogon/drogon.h>

/**
 * @brief Class to check acces to a project for a user.
 */
class ProjectAccessGuard{

public:
    /// @brief Reasons for denying access to a project.
    enum class DenyReason {
        NotFoundOrForbidden,
        DbError
    };

    /**
     * @brief Checks if a user has access to a project for an HTTP request.
     * Invokes the HTTP callback in case of denial, or onAuthorized callback if access is granted.
     * 
     * @param userId The ID of the user to check access for.
     * @param idProject The ID of the project to check access for.
     * @param requireWrite A boolean indicating whether write access is required.
     * @param callback The HTTP callback function to invoke in case of denial.
     * @param onAuthorized The callback function to invoke if access is granted. 
     */
    static void checkProjectAccessHttp(const int& userId, int idProject, bool requireWrite, std::function<void(const drogon::HttpResponsePtr&)> callback, std::function<void()> onAuthorized);
    
    /**
     * @brief Checks if a user has access to a project for a WebSocket connection.
     * Invokes the onDenied callback in case of denial, or onAuthorized callback if access is granted.
     * 
     * @param userId The ID of the user to check access for.
     * @param idProject The ID of the project to check access for.
     * @param requireWrite A boolean indicating whether write access is required.
     * @param onDenied The callback function to invoke in case of denial, providing the reason for denial.
     * @param onAuthorized The callback function to invoke if access is granted, providing a boolean indicating whether the user has write access.
     */
    static void checkProjectAccessWs(const int& userId, int idProject, bool requireWrite, std::function<void(const DenyReason&)> onDenied, std::function<void(bool canWrite)> onAuthorized);

private: 
    /**
     * @brief Checks if a user has access to a project.
     * Invokes the onDenied callback in case of denial, or onAuthorized callback if access is granted.
     * 
     * @param userId The ID of the user to check access for.
     * @param idProject The ID of the project to check access for.
     * @param requireWrite A boolean indicating whether write access is required.
     * @param onDenied The callback function to invoke in case of denial, providing the reason for denial.
     * @param onAuthorized The callback function to invoke if access is granted, providing a boolean indicating whether the user has write access.
     * @note This function is used internally by both checkProjectAccessHttp and checkProjectAccessWs to perform the actual access check logic.
     */
    static void checkProjectAccess(const int& userId, int idProject, bool requireWrite, std::function<void(const DenyReason&)> onDenied, std::function<void(bool canWrite)> onAuthorized);
};