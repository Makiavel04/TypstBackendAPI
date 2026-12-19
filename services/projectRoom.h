#pragma once

#include <drogon/WebSocketConnection.h>
#include <drogon/MultiPart.h>
#include <unordered_set>
#include <mutex>
#include <queue>
#include <services/DockerHandler.h>
#include <trantor/utils/Funcs.h>
#include <trantor/net/EventLoop.h>

/// @brief Represents the diff send by a user.
struct TextDiff{
    int userId;
    int fileId;
    std::string diff;
};

/// @brief Represents a chunk of log data to be sent to the client.
struct LogChunk {
    std::string content;
    std::uint64_t cursor; // à renvoyer à la prochaine demande
    bool reset;           // true : le front doit remplacer son contenu car remis à zéro
};

/**
 * @brief Class representing a project room.
 * 
 * This class manages users connected to the room, file operations, diffs, and access permissions.
 */
class ProjectRoom {
    public:
        ProjectRoom(int id);
        ~ProjectRoom();
        
        /**
         * @brief Adds a user to the room.
         * 
         * @param user The WebSocket connection of the user to add.
         */
        void addUser(const drogon::WebSocketConnectionPtr& user);

        /**
         * @brief Removes a user from the room.
         * 
         * @param user The WebSocket connection of the user to remove.
         */
        void removeUser(const drogon::WebSocketConnectionPtr& user);
        
        /**
         * @brief Checks if a user is connected to the room.
         * 
         * @param idUser The ID of the user to check.
         * @return true if the user is connected, false otherwise.
         */
        bool isUserConnected(const int& idUser) const;

        /**
         * @brief Broadcasts a text diff to all connected users in the room.
         * 
         * @param diff The TextDiff object containing the diff information to broadcast.
         */
        void broadcastDiff(TextDiff const & diff);
        /**
         * @brief Broadcasts a tree change notification to all connected users in the room.
         */
        void broadcastTreechangeNotification();

        /**
         * @brief Update the access permissions of a user if he is connected.
         * 
         * @param userId The ID of the user whose access permissions are to be updated.
         * @param canWrite A boolean indicating whether the user should have write access (true) or read-only access (false).
         */
        void updateUserAccess(int userId, bool canWrite);
        /**
         * @brief Revokes the access of a user if he is connected.
         * 
         * @param userId The ID of the user whose access is to be revoked.
         */
        void revokeUserAccess(int userId);

        /**
         * @brief Adds a text diff to the queue of diffs to be applied.
         * 
         * @param userId The ID of the user who made the diff.
         * @param fileId The ID of the file to which the diff applies.
         * @param diff The diff string to be added.
         */
        void addDiff(int userId, int fileId, std::string diff);
        /**
         * @brief Applies all queued diffs to the project files.
         */
        void applyDiffs();
        /**
         * @brief Applies a patch to the project files.
         * 
         * @param patch The patch string to be applied.
         * @return true if the patch was applied successfully, false otherwise.
         */
        bool applyPatchToProject(std::string const & patch);

        /**
         * @brief Checks if a file exists in the project folder of the room.
         * 
         * @param filename The relative path of the file to check.
         * @return true if the file exists, false otherwise.
         */
        bool fileExists(std::filesystem::path const & filename) const;
        /**
         * @brief Creates a new file in the project folder of the room.
         * 
         * @param relativePath The relative path of the file to create.
         */
        void createFile(std::filesystem::path const & relativePath);
        /**
         * @brief Creates a new directory in the project folder of the room.
         * 
         * @param relativePath The relative path of the directory to create.
         */
        void createDirectory(std::filesystem::path const & relativePath);
        /**
         * @brief Deletes a file or directory from the project folder of the room.
         * 
         * @param fileId The ID of the file or directory to delete.
         */
        void deleteFileOrDirectory(int fileId);

        /**
         * @brief Moves or renames a file or directory in the project folder of the room.
         * 
         * @param fileId The ID of the file or directory to move or rename.
         * @param newFilename The new relative path or name for the file or directory.
         * @param renaming A boolean indicating whether the operation is a renaming (true) or a move (false).
         * @note If renaming, we check that the file doesn't move to another directory.
         */
        void moveFileOrDirectory(int fileId, const std::string& newFilename, bool renaming);

        /**
         * @brief Imports a file into the project folder of the room.
         * 
         * @param file The drogon::HttpFile object representing the file to import.
         */
        void importFile(const drogon::HttpFile& file);

        /**
         * @brief Sets the main file of the project in the room.
         * 
         * @param newId The ID of the new main file to set.
         */
        void setMainFile(int newId);
        /**
         * @brief Retrieves the ID of the main file of the project in the room.
         * 
         * @return The ID of the main file.
         */
        int getMainFileId() const;
        /**
         * @brief Checks if a given file ID corresponds to the main file of the project in the room.
         * 
         * @param fileId The ID of the file to check.
         * @return true if the file ID corresponds to the main file, false otherwise.
         */
        bool isMainFile(int fileId) const;

        /**
         * @brief Retrieves the timestamp of the last render operation in milliseconds.
         * 
         * @return The timestamp of the last render operation in milliseconds.
         */
        int64_t getRenderTimestampMs();

        /**
         * @brief Retrieves the project tree structure as a JSON object.
         * 
         * @return A Json::Value object representing the project tree structure.
         */
        Json::Value getProjectTreeJson();

        /**
         * @brief Retrieves the filename associated with a given file ID.
         * 
         * @param id The ID of the file.
         * @return An optional string containing the filename if it exists; otherwise, returns std::nullopt.
         */
        std::optional<std::string> getFilenameFromId(int id) const;
        /**
         * @brief Retrieves the file ID associated with a given filename.
         * 
         * @param filename The filename to look up.
         * @return The file ID if it exists; otherwise, returns -1.
         */
        int getIdFromFilename(const std::string& filename) const;

        /**
         * @brief Checks if the project room has any connected users.
         * 
         * @return true if there are no connected users, false otherwise.
         */
        bool isEmpty() const;
        
        /**
         * @brief Reads a chunk of log data starting from the specified cursor position.
         * 
         * @param cursor The position in the log from which to start reading.
         * @return A LogChunk object containing the log content, the new cursor position, and a reset flag.
         */
        LogChunk readLogFrom(std::uint64_t cursor) const;
        /**
         * @brief Retrieves the size of the log data in bytes.
         * 
         * @return The size of the log data in bytes.
         */
        std::uint64_t getLogSize() const;

    private: 
        /**
         * @brief Creates a JSON representation of the project tree starting from the specified path.
         * 
         * @param p The path from which to create the project tree JSON.
         * @return A Json::Value object representing the project tree structure.
         */
        Json::Value createProjectTreeJson(const std::filesystem::path & p);
        /**
         * @brief Patches the main file in the project tree JSON representation.
         * 
         * @param node The Json::Value object representing the project tree to patch.
         * @note This function modifies the provided JSON object to reflect the main file of the project
         */
        void patchMainInProjectTree(Json::Value& node);
        /**
         * @brief Adds a file to the in-memory mapping of file IDs to filenames.
         * 
         * @param relativePath The relative path of the file to add.
         */
        void addFileToMemory(const std::string & relativePath);
        /**
         * @brief Removes a file from the in-memory mapping.
         * 
         * @param fileId The ID of the file to remove.
         */
        void removeFileFromMemory(int fileId);
        /**
         * @brief Updates the filename associated with a given file ID in the in-memory mapping.
         * 
         * @param fileId The ID of the file to update.
         * @param newRelativePath The new relative path or name for the file.
         */
        void updateFileFromMemory(int fileId, const std::string & newRelativePath);

    
        /// @brief The ID of the project room.
        int _roomId;
        /// @brief Timer to periodically apply diffs to the project files.
        trantor::TimerId _timerId;
        /// @brief The path to the project folder associated with the room.
        std::filesystem::path _path;
        /// @brief Id of the main file.
        int _idMainFile;
    

        mutable std::mutex _mutex_connections;
        /// @brief A set of WebSocket connections representing the users connected to the room.
        std::unordered_set<drogon::WebSocketConnectionPtr> _usersConnection;

        std::mutex _mutex_diffs;
        /// @brief A queue of text diffs to be applied to the project files.
        std::queue<TextDiff> _diffs;

        mutable std::mutex _mutex_idfile;
        /// @brief In-memory mappings of file IDs to filenames.
        std::unordered_map<int, std::string> _idToFile; // uuid -> file
        /// @brief In-memory mappings of filenames to file IDs.
        std::unordered_map<std::string, int> _fileToId; // file -> uuid
        // @brief The last assigned file ID, used to generate unique IDs for new files.
        int _lastIdFile; 
        std::mutex _mutex_tree;
        /// @brief The in-memory representation of the project tree structure as a JSON object.
        Json::Value _actualTree;
    
        /// @brief The DockerHandler for managing the docker container associated with the room.
        DockerHandler _dockerHandler;
};
