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

        bool fileExists(std::string const & filename) const;

        void addDiff(int userId, std::string filename, std::string diff);
        void applyDiffs();
        bool applyPatchToProject(std::string const & patch);

    private: 
        inline static const std::string PROJECTS_PATH = "data/projects";

        int _roomId;
        trantor::TimerId _timerId;
        std::string _path;
        std::string _mainFile;
        std::unordered_set<drogon::WebSocketConnectionPtr> _usersConnection;

        std::mutex _mutex;
        std::queue<TextDiff> _diffs;

    
};