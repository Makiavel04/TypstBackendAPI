#pragma once
#include <drogon/drogon.h>

class SessionHelper {
public:
    static int getUserIdFromSession(const drogon::HttpRequestPtr &req);
};