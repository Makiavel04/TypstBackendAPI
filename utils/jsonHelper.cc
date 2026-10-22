#include "jsonHelper.h"


Json::Value JsonHelper::parseJson(const std::string& jsonString){
    Json::Value json;
    Json::Reader reader;
    if (!reader.parse(jsonString, json)) {
        throw std::runtime_error(reader.getFormattedErrorMessages());
    }
    return json;
}
std::string JsonHelper::jsonToString(const Json::Value& json){
    Json::StreamWriterBuilder writer;
    // writer["indentation"] = ""; // pour supprimer les sauts de ligne 
    return Json::writeString(writer, json);
}

Json::Value JsonHelper::buildDiffMessage(const std::string& diff){
    Json::Value json;
    addAction(json, JsonHelper::DIFF_ACTION);
    json[JsonHelper::DIFF_PATCH_KEY] = diff;

    return json;
}

Json::Value JsonHelper::buildTreeChangeNotif(){
    Json::Value json;
    addAction(json, JsonHelper::TREE_CHANGE_ACTION);
    return json;
}

Json::Value JsonHelper::buildTreeMessage(const Json::Value & tree){
    Json::Value json;
    addAction(json, JsonHelper::TREE_ACTION);
    json[JsonHelper::TREE_CONTENT_KEY] = tree;

    return json;
}

Json::Value JsonHelper::buildErrorMessage(const std::string& message){
    Json::Value json;
    addAction(json, JsonHelper::ERROR_ACTION);
    json[JsonHelper::ERROR_MSG_KEY] = message;

    return json;
}


void JsonHelper::addAction(Json::Value & json, std::string const & action){
    json[JsonHelper::ACTION_KEY] = action;
    // return json;
}
