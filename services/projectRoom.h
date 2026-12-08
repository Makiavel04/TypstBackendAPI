#pragma once

#include <drogon/WebSocketController.h>
#include <mutex>
#include <queue>


struct TextDiff{
    int userId;
    std::string filename;
    std::string diff;
};

class ProjectRoom {
    public:
        ProjectRoom(int id);
        ~ProjectRoom();

        void addUser(const drogon::WebSocketConnectionPtr& user);
        void removeUser(const drogon::WebSocketConnectionPtr& user);
        void broadcastDiff(TextDiff const & diff);
        void broadcastTreechangeNotification();

        // Gestion des modifications de droits en live
        void updateUserAccess(int userId, bool isWriteable);
        void revokeUserAccess(int userId);

        // Gestions des diffs
        void addDiff(int userId, std::string filename, std::string diff);
        void applyDiffs();
        bool applyPatchToProject(std::string const & patch);

        // Gestion des fichiers
        bool fileExists(std::filesystem::path const & filename) const;
        void createFile(std::filesystem::path const & relativePath);
        void createDirectory(std::filesystem::path const & relativePath);

        void deleteFileOrDirectory(int fileId);

        void moveFileOrDirectory(int fileId, const std::string& newFilename, bool renaming);


        Json::Value getProjectTreeJson();

        std::optional<std::string> getFilenameFromId(int id) const;
        
    private: 
        Json::Value createProjectTreeJson(const std::filesystem::path & p);
        void addFileToMemory(const std::string & relativePath);
        void removeFileFromMemory(int fileId);
        void updateFileFromMemory(int fileId, const std::string & newRelativePath);

        inline static const std::filesystem::path PROJECTS_PATH = "data/projects"; // Localisation des projets sur le serveur

        int _roomId;
        trantor::TimerId _timerId;
        std::filesystem::path _path;
        std::string _mainFile;
        std::unordered_set<drogon::WebSocketConnectionPtr> _usersConnection;

        std::mutex _mutex_diffs;
        std::queue<TextDiff> _diffs;

        mutable std::mutex _mutex_idfile;
        std::unordered_map<int, std::string> _idToFile; // uuid -> file
        std::unordered_map<std::string, int> _fileToId; // file -> uuid
        int _lastIdFile; 
        std::mutex _mutex_tree;
        Json::Value _actualTree;
    
};