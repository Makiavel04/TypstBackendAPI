#include "utils/ResponseHelper.h"

void ResponseHelper::sendSimpleMessage(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const std::string &status, const std::string &message){
        Json::Value respJson;
        respJson["status"] = status;
        respJson["message"] = message;

        auto resp = drogon::HttpResponse::newHttpJsonResponse(respJson);
        resp->setStatusCode(statusCode);
        callback(resp);
    }

void ResponseHelper::sendJson(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const Json::Value &respJson){
    auto resp = drogon::HttpResponse::newHttpJsonResponse(respJson);
    resp->setStatusCode(statusCode);
    callback(resp);
}

void ResponseHelper::sendEmpty(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode){
    auto resp = drogon::HttpResponse::newHttpResponse();
    resp->setStatusCode(statusCode);
    callback(resp);
}