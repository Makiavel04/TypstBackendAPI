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
    json[JsonHelper::MSG_KEY] = message;

    return json;
}

Json::Value JsonHelper::buildLoginMessage(const std::string& message){
    Json::Value json;
    addAction(json, JsonHelper::LOGIN_ACTION);
    json[JsonHelper::MSG_KEY] = message;

    return json;
}


Json::Value JsonHelper::buildAccessUpdatedMessage(const std::string& targetUser, const int& idProject, bool isWriteable){
    Json::Value json;
    addAction(json, JsonHelper::ACCESS_UPDATED_ACTION);
    json[JsonHelper::ACCESS_TARGET_KEY] = targetUser;
    json[JsonHelper::ACCESS_PROJECT_KEY] = idProject;
    json[JsonHelper::ACCESS_WRITEABLE_KEY] = isWriteable;

    return json;
}
Json::Value JsonHelper::buildAccessRevokedMessage(const std::string& targetUser, const int& idProject){
    Json::Value json;
    addAction(json, JsonHelper::ACCESS_REVOKED_ACTION);
    json[JsonHelper::ACCESS_TARGET_KEY] = targetUser;
    json[JsonHelper::ACCESS_PROJECT_KEY] = idProject;

    return json;
}

Json::Value JsonHelper::buildCreateProjectMessage(const std::string& projectName, const int& idProject){
    Json::Value json;
    addAction(json, JsonHelper::CREATE_PROJECT_ACTION);
    json[JsonHelper::PROJECT_NAME_KEY] = projectName;
    json[JsonHelper::PROJECT_ID_KEY] = idProject;

    return json;
}
Json::Value JsonHelper::buildDeleteProjectMessage(const int& idProject){
    Json::Value json;
    addAction(json, JsonHelper::DELETE_PROJECT_ACTION);
    json[JsonHelper::PROJECT_ID_KEY] = idProject;

    return json;
}


Json::Value JsonHelper::buildProjectListMessage(const std::vector<Json::Value>& projects){
    Json::Value json;
    addAction(json, JsonHelper::PROJECT_LIST_ACTION);

    json[JsonHelper::PROJECTS_KEY] = Json::Value(Json::arrayValue);

    for (const auto& project : projects) {
        json[JsonHelper::PROJECTS_KEY].append(project);
    }

    return json;
}
Json::Value JsonHelper::buildProjectInfo(const int& idProject, const std::string& projectName, bool isWriteable){
    Json::Value json;
    json[JsonHelper::PROJECT_ID_KEY] = idProject;
    json[JsonHelper::PROJECT_NAME_KEY] = projectName;
    json[JsonHelper::PROJECT_WRITEABLE_KEY] = isWriteable;
    return json;
}

void JsonHelper::addAction(Json::Value & json, std::string const & action){
    json[JsonHelper::ACTION_KEY] = action;
    // return json;
}
