#include "jsonHelper.h"


Json::Value JsonHelper::parseJson(const std::string& jsonString){
    Json::Value json;
    Json::Reader reader;
    if (!reader.parse(jsonString, json)) {
        throw std::runtime_error(reader.getFormattedErrorMessages());
    }
    return json;
}

std::string JsonHelper::buildDiffMessage(const std::string& diff){
    Json::Value json;
    addAction(json, JsonHelper::DIFF_ACTION);
    json[JsonHelper::DIFF_PATCH_KEY] = diff;

    return jsonToString(json);
}

std::string JsonHelper::makeErrorMessage(const std::string& message){
    Json::Value json;
    addAction(json, JsonHelper::ERROR_ACTION);
    json[JsonHelper::ERROR_MSG_KEY] = message;

    return jsonToString(json);
}


void JsonHelper::addAction(Json::Value & json, std::string const & action){
    json[JsonHelper::ACTION_KEY] = action;
    // return json;
}

std::string JsonHelper::jsonToString(const Json::Value& json){
    Json::StreamWriterBuilder writer;
    // writer["indentation"] = ""; // pour supprimer les sauts de ligne 
    return Json::writeString(writer, json);
}