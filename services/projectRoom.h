#pragma once

#include <drogon/WebSocketConnection.h>
#include <drogon/MultiPart.h>
#include <unordered_set>
#include <mutex>
#include <queue>
#include <services/DockerHandler.h>
#include <trantor/utils/Funcs.h>
#include <trantor/net/EventLoop.h>

struct TextDiff{
    int userId;
    int fileId;
    std::string diff;
};


struct LogChunk {
    std::string content;
    std::uint64_t cursor; // à renvoyer à la prochaine demande
    bool reset;           // true : le front doit remplacer son contenu car remis à zéro
};


class ProjectRoom {
    public:
        ProjectRoom(int id);
        ~ProjectRoom();

        void addUser(const drogon::WebSocketConnectionPtr& user);
        void removeUser(const drogon::WebSocketConnectionPtr& user);
        bool isUserConnected(const int& idUser) const;
        void broadcastDiff(TextDiff const & diff);
        void broadcastTreechangeNotification();

        // Gestion des modifications de droits en live
        void updateUserAccess(int userId, bool canWrite);
        void revokeUserAccess(int userId);

        // Gestions des diffs
        void addDiff(int userId, int fileId, std::string diff);
        void applyDiffs();
        bool applyPatchToProject(std::string const & patch);

        // Gestion des fichiers
        bool fileExists(std::filesystem::path const & filename) const;
        void createFile(std::filesystem::path const & relativePath);
        void createDirectory(std::filesystem::path const & relativePath);

        void deleteFileOrDirectory(int fileId);

        void moveFileOrDirectory(int fileId, const std::string& newFilename, bool renaming);

        void importFile(const drogon::HttpFile& file);

        void setMainFile(int newId);
        int getMainFileId() const;
        bool isMainFile(int fileId) const;

        int64_t getRenderTimestampMs();

        Json::Value getProjectTreeJson();

        std::optional<std::string> getFilenameFromId(int id) const;
        int getIdFromFilename(const std::string& filename) const;

        bool isEmpty() const;
        
        LogChunk readLogFrom(std::uint64_t cursor) const;
        std::uint64_t getLogSize() const;

    private: 
        Json::Value createProjectTreeJson(const std::filesystem::path & p);
        void patchMainInProjectTree(Json::Value& node);
        void addFileToMemory(const std::string & relativePath);
        void removeFileFromMemory(int fileId);
        void updateFileFromMemory(int fileId, const std::string & newRelativePath);

        inline static const std::filesystem::path PROJECTS_PATH = "data/projects"; // Localisation des projets sur le serveur
        inline static const std::filesystem::path EXPORT_PATH = "data/exports"; // Localisation des exports sur le serveur

        int _roomId;
        trantor::TimerId _timerId;
        std::filesystem::path _path;
        int _idMainFile;
        mutable std::mutex _mutex_connections;
        std::unordered_set<drogon::WebSocketConnectionPtr> _usersConnection;

        std::mutex _mutex_diffs;
        std::queue<TextDiff> _diffs;

        mutable std::mutex _mutex_idfile;
        std::unordered_map<int, std::string> _idToFile; // uuid -> file
        std::unordered_map<std::string, int> _fileToId; // file -> uuid
        int _lastIdFile; 
        std::mutex _mutex_tree;
        Json::Value _actualTree;
    
        DockerHandler _dockerHandler;
};
