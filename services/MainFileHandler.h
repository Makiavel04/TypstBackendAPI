#pragma once
#include <string>
#include <drogon/drogon.h>

class MainFileHandler {
public:

    inline static const std::filesystem::path PROJECTS_PATH = "data/projects";
    enum class DenyReason {
        NotFound,
        DbError,
        BadRequest
    };
    static void setMainFile(int projectId, int newMainFileId, std::function<void(const std::string&)> onSuccess, std::function<void(const DenyReason&, const std::string& msg)> onError);
};