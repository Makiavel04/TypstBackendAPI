#include "utils/SessionHelper.h"

int SessionHelper::getUserIdFromSession(const drogon::HttpRequestPtr &req) {
    auto session = req->session();
    if (!session || !session->find("userId")) {
        return -1;
    }
    return session->get<int>("userId");
}