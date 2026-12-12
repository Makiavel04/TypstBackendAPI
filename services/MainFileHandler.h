#pragma once
#include <string>
#include <drogon/drogon.h>

class MainFileHandler {
public:
    enum class DenyReason {
        NotFound,
        DbError
    };
    static void setMainFile(int projectId, int newMainFileId, std::function<void(const std::string&)> onSuccess, std::function<void(const DenyReason&, const std::string& msg)> onError);
};