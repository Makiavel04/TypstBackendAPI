#pragma once
#include <string>
#include <drogon/drogon.h>

/**
 * @brief Class for handling the main file of a project.
 */
class MainFileHandler {
public:
    /// @brief Reasons for denying access to a project.
    enum class DenyReason {
        NotFound,
        DbError,
        BadRequest
    };
    /**
     * @brief Sets the main file of a project.
     * 
     * @param projectId The ID of the project for which to set the main file.
     * @param newMainFileId The ID of the new main file to set.
     * @param onSuccess Callback function to be called upon successful operation.
     * @param onError Callback function to be called upon error, providing the reason for denial and an error message.
     * @note This function checks if the project exists, verifies the new main file ID, and updates the main file in the database. It invokes the appropriate callback based on the outcome of the operation.
     */
    static void setMainFile(int projectId, int newMainFileId, std::function<void(const std::string&)> onSuccess, std::function<void(const DenyReason&, const std::string& msg)> onError);
};