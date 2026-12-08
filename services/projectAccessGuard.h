#pragma once
#include <string>
#include <functional>
#include <drogon/drogon.h>

class ProjectAccessGuard{

public:
    enum class DenyReason {
        NotFoundOrForbidden,
        DbError
    };

    static void checkProjectAccessHttp(const int& userId, int idProject, bool requireWrite, std::function<void(const drogon::HttpResponsePtr&)> callback, std::function<void()> onAuthorized);
    static void checkProjectAccessWs(const int& userId, int idProject, bool requireWrite, std::function<void(const DenyReason&)> onDenied, std::function<void(bool isWriteable)> onAuthorized);

private: 
    static void checkProjectAccess(const int& userId, int idProject, bool requireWrite, std::function<void(const DenyReason&)> onDenied, std::function<void(bool isWriteable)> onAuthorized);
};