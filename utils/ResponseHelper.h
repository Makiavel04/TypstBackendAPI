#pragma once
#include <drogon/drogon.h>
#include <string>
#include <functional>
#include <json/json.h>

class ResponseHelper
{
public:
    static void sendSimpleMessage(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const std::string &status, const std::string &message);

    static void sendJson(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const Json::Value &respJson);
    static void sendEmpty(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode);
    static void sendFile(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const std::filesystem::path &filePath);
};