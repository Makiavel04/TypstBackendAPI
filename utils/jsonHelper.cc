#include "jsonHelper.h"

Json::Value JsonHelper::parseJson(const std::string &jsonString)
{
    Json::Value json;
    Json::Reader reader;
    if (!reader.parse(jsonString, json))
    {
        throw std::runtime_error(reader.getFormattedErrorMessages());
    }
    return json;
}
std::string JsonHelper::jsonToString(const Json::Value &json)
{
    Json::StreamWriterBuilder writer;
    // writer["indentation"] = ""; // pour supprimer les sauts de ligne
    return Json::writeString(writer, json);
}

Json::Value JsonHelper::buildDiffMessage(const std::string &diff)
{
    Json::Value json;
    addAction(json, JsonHelper::DIFF_ACTION);
    json[JsonHelper::DIFF_PATCH_KEY] = diff;

    return json;
}

Json::Value JsonHelper::buildTreeChangeNotif()
{
    Json::Value json;
    addAction(json, JsonHelper::TREE_CHANGE_ACTION);
    return json;
}

Json::Value JsonHelper::buildTreeMessage(const Json::Value &tree)
{
    Json::Value json;
    addAction(json, JsonHelper::TREE_ACTION);
    json[JsonHelper::TREE_CONTENT_KEY] = tree;

    return json;
}

Json::Value JsonHelper::buildErrorMessage(const std::string &message)
{
    Json::Value json;
    addAction(json, JsonHelper::ERROR_ACTION);
    json[JsonHelper::MSG_KEY] = message;

    return json;
}

Json::Value JsonHelper::buildLoginMessage(const std::string &message)
{
    Json::Value json;
    addAction(json, JsonHelper::LOGIN_ACTION);
    json[JsonHelper::MSG_KEY] = message;

    return json;
}

Json::Value JsonHelper::buildLogoutMessage(const std::string &message)
{
    Json::Value json;
    addAction(json, JsonHelper::LOGOUT_ACTION);
    json[JsonHelper::MSG_KEY] = message;

    return json;
}

Json::Value JsonHelper::buildAccessUpdatedMessage(const int &targetUser, const int &idProject, bool canWrite)
{
    Json::Value json;
    addAction(json, JsonHelper::ACCESS_UPDATED_ACTION);
    json[JsonHelper::ACCESS_TARGET_KEY] = targetUser;
    json[JsonHelper::ACCESS_PROJECT_KEY] = idProject;
    json[JsonHelper::ACCESS_WRITEABLE_KEY] = canWrite;

    return json;
}
Json::Value JsonHelper::buildAccessRevokedMessage(const int &targetUser, const int &idProject)
{
    Json::Value json;
    addAction(json, JsonHelper::ACCESS_REVOKED_ACTION);
    json[JsonHelper::ACCESS_TARGET_KEY] = targetUser;
    json[JsonHelper::ACCESS_PROJECT_KEY] = idProject;

    return json;
}

Json::Value JsonHelper::buildCreateProjectMessage(const std::string &projectName, const int &idProject)
{
    Json::Value json;
    addAction(json, JsonHelper::CREATE_PROJECT_ACTION);
    json[JsonHelper::PROJECT_NAME_KEY] = projectName;
    json[JsonHelper::PROJECT_ID_KEY] = idProject;

    return json;
}
Json::Value JsonHelper::buildDeleteProjectMessage(const int &idProject)
{
    Json::Value json;
    addAction(json, JsonHelper::DELETE_PROJECT_ACTION);
    json[JsonHelper::PROJECT_ID_KEY] = idProject;

    return json;
}

Json::Value JsonHelper::buildProjectListMessage(const std::vector<Json::Value> &projects)
{
    Json::Value json;
    addAction(json, JsonHelper::PROJECT_LIST_ACTION);

    json[JsonHelper::PROJECTS_KEY] = Json::Value(Json::arrayValue);

    for (const auto &project : projects)
    {
        json[JsonHelper::PROJECTS_KEY].append(project);
    }

    return json;
}
Json::Value JsonHelper::buildProjectInfo(const int &idProject, const std::string &projectName, bool canWrite, int idOwner, const std::string &ownerName, const std::vector<int> &tagIds)
{
    Json::Value json;
    json[JsonHelper::PROJECT_ID_KEY] = idProject;
    json[JsonHelper::PROJECT_NAME_KEY] = projectName;
    json[JsonHelper::PROJECT_WRITEABLE_KEY] = canWrite;
    json[JsonHelper::PROJECT_OWNER_ID_KEY] = idOwner;
    json[JsonHelper::PROJECT_OWNER_USERNAME_KEY] = ownerName;

    Json::Value tagsArray(Json::arrayValue);
    for (int tagId : tagIds)
    {
        tagsArray.append(tagId);
    }
    json[JsonHelper::TAGS_KEY] = tagsArray;

    return json;
}

Json::Value JsonHelper::buildCreateTagMessage(const std::string &tagName, const int &idTag, const int &idOwner)
{
    Json::Value json;
    addAction(json, JsonHelper::CREATE_TAG_ACTION);
    json[JsonHelper::TAG_NAME_KEY] = tagName;
    json[JsonHelper::TAG_ID_KEY] = idTag;
    json[JsonHelper::TAG_OWNER_ID_KEY] = idOwner;
    return json;
}

Json::Value JsonHelper::buildDeleteTagMessage(const int &idTag)
{
    Json::Value json;
    addAction(json, JsonHelper::DELETE_TAG_ACTION);
    json[JsonHelper::TAG_ID_KEY] = idTag;
    return json;
}

Json::Value JsonHelper::buildTagListMessage(const std::vector<Json::Value> &tags)
{
    Json::Value json;
    addAction(json, JsonHelper::TAGS_LIST_ACTION);

    json[JsonHelper::TAGS_KEY] = Json::Value(Json::arrayValue);

    for (const auto &tag : tags)
    {
        json[JsonHelper::TAGS_KEY].append(tag);
    }

    return json;
}

Json::Value JsonHelper::buildTagSumInfo(const int &idTag, const std::string &tagName)
{
    Json::Value json;
    json[JsonHelper::TAG_ID_KEY] = idTag;
    json[JsonHelper::TAG_NAME_KEY] = tagName;
    return json;
}

Json::Value JsonHelper::buildProjectTagAddedMessage(const int &idProject, const int &idTag)
{
    Json::Value json;
    addAction(json, JsonHelper::ADD_PROJECT_TAG_ACTION);
    json[JsonHelper::PROJECT_TAG_PROJECT_KEY] = idProject;
    json[JsonHelper::PROJECT_TAG_TAG_KEY] = idTag;
    return json;
}

Json::Value JsonHelper::buildProjectTagRemovedMessage(const int &idProject, const int &idTag)
{
    Json::Value json;
    addAction(json, JsonHelper::REMOVE_PROJECT_TAG_ACTION);
    json[JsonHelper::PROJECT_TAG_PROJECT_KEY] = idProject;
    json[JsonHelper::PROJECT_TAG_TAG_KEY] = idTag;
    return json;
}

Json::Value JsonHelper::buildUsersListMessage(const std::vector<Json::Value> &users)
{
    Json::Value json;
    addAction(json, JsonHelper::USERS_LIST_ACTION);

    json[JsonHelper::USERS_KEY] = Json::Value(Json::arrayValue);

    for (const auto &user : users)
    {
        json[JsonHelper::USERS_KEY].append(user);
    }

    return json;
}

Json::Value JsonHelper::buildUserSumListMessage(const std::vector<Json::Value> &users)
{
    Json::Value json;
    addAction(json, JsonHelper::USERS_LIST_ACTION);

    json[JsonHelper::USERS_KEY] = Json::Value(Json::arrayValue);

    for (const auto &user : users)
    {
        json[JsonHelper::USERS_KEY].append(user);
    }

    return json;
}
Json::Value JsonHelper::buildUserSumInfo(const int &idUser, const std::string &username)
{
    Json::Value json;
    json[JsonHelper::USER_ID_KEY] = idUser;
    json[JsonHelper::USERNAME_KEY] = username;
    return json;
}

Json::Value JsonHelper::buildChangeMainFileMessage(int idProject, const std::string &filename)
{
    Json::Value json;
    addAction(json, JsonHelper::CHANGE_MAIN_FILE_ACTION);
    json[JsonHelper::PROJECT_ID_KEY] = idProject;
    json[JsonHelper::SWITCH_FILENAME_KEY] = filename;
    return json;
}

Json::Value JsonHelper::buildUserInfo(const int &idUser, const std::string &username, bool canWrite)
{
    Json::Value json;
    json[JsonHelper::USER_ID_KEY] = idUser;
    json[JsonHelper::USERNAME_KEY] = username;
    json[JsonHelper::USER_WRITEABLE_KEY] = canWrite;
    return json;
}

Json::Value JsonHelper::buildNewRenderRespMessage(bool hasNewer, int64_t renderTimestampMs)
{
    Json::Value json;
    addAction(json, JsonHelper::NEW_RENDER_ACTION);
    json[JsonHelper::HAS_NEWER_KEY] = hasNewer;
    json[JsonHelper::TIMESTAMP_KEY] = renderTimestampMs;
    return json;
}


Json::Value JsonHelper::buildNewLogWSMessage(bool hasNewer){
    Json::Value json;
    addAction(json, JsonHelper::NEW_LOG_ACTION);
    json[JsonHelper::HAS_NEWER_KEY] = hasNewer;
    return json;
}

Json::Value JsonHelper::buildNewLogHttpMessage(const std::string & content, const std::uint64_t & actualCursor, bool reset){
    Json::Value json;
    addAction(json, JsonHelper::NEW_LOG_ACTION);
    json[JsonHelper::CONTENT_KEY] = content;
    json[JsonHelper::CURSOR_KEY] = actualCursor;
    json[JsonHelper::RESET_KEY] = reset;
    return json;
}

Json::Value JsonHelper::buildWsConnectedMessage(){
    Json::Value json;
    addAction(json, JsonHelper::WS_CONNECTED_ACTION);
    return json;
}

void JsonHelper::addAction(Json::Value & json, std::string const & action){
    json[JsonHelper::ACTION_KEY] = action;
    // return json;
}
