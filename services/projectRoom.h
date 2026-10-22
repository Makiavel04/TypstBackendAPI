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

        // Gestions des diffs
        void addDiff(int userId, std::string filename, std::string diff);
        void applyDiffs();
        bool applyPatchToProject(std::string const & patch);

        // Gestion des fichiers
        bool fileExists(std::string const & filename) const;
        void createFile(std::string const & relativePath);
        void createDirectory(std::string const & relativePath);

        void deleteFileOrDirectory(int fileId);

        void renameFileOrDirectory(int fileId, const std::string& newFilename);


        Json::Value createProjectTreeJson(const std::filesystem::path & p);
        Json::Value getProjectTreeJson();

        std::optional<std::string> getFilenameFromId(int id)const ;
        
    private: 
        inline static const std::filesystem::path PROJECTS_PATH = "data/projects"; // Localisation des projets sur le serveur

        int _roomId;
        trantor::TimerId _timerId;
        std::filesystem::path _path;
        std::string _mainFile;
        std::unordered_set<drogon::WebSocketConnectionPtr> _usersConnection;

        std::mutex _mutex_diffs;
        std::queue<TextDiff> _diffs;

        std::mutex _mutex_idfile;
        std::unordered_map<int, std::string> _idToFile; // uuid -> file
        std::unordered_map<std::string, int> _fileToId; // file -> uuid
        int _lastIdFile; 
        std::mutex _mutex_tree;
        Json::Value _actualTree;
    
};