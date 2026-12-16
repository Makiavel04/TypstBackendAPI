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

void ResponseHelper::sendFile(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const std::filesystem::path &filePath){
    std::string ext = filePath.extension().string();

    drogon::ContentType contentType = drogon::CT_APPLICATION_OCTET_STREAM; // Default content type

    std::vector<std::string> textExtensions = {
        ".txt", ".md", ".cpp", ".h", ".hpp", ".c", 
        ".py", ".java", ".js", ".html", ".css", ".json", ".xml"
    };

    if(ext == ".png"){
        contentType = drogon::CT_IMAGE_PNG;
    }else if(ext == ".jpg" || ext == ".jpeg"){
        contentType = drogon::CT_IMAGE_JPG;
    }else if(ext == ".svg"){
        contentType = drogon::CT_IMAGE_SVG_XML;
    }else if(ext == ".pdf"){
        contentType = drogon::CT_APPLICATION_PDF;
    }else if(std::find(textExtensions.begin(), textExtensions.end(), ext) != textExtensions.end()){
        contentType = drogon::CT_TEXT_PLAIN;
    }
    
    auto resp = drogon::HttpResponse::newFileResponse(filePath, filePath.filename().string(), contentType);
    resp->setStatusCode(statusCode);
    callback(resp);
}