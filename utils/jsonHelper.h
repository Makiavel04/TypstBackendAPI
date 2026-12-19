#pragma once
#include <string>
#include <json/json.h>

class JsonHelper
{
public:
    static Json::Value parseJson(const std::string &jsonString);
    static std::string jsonToString(const Json::Value &json);

    static Json::Value buildDiffMessage(const std::string &diff);
    static Json::Value buildTreeChangeNotif();
    static Json::Value buildTreeMessage(const Json::Value &tree);
    static Json::Value buildErrorMessage(const std::string &message);
    static Json::Value buildLoginMessage(const std::string &message);
    static Json::Value buildLogoutMessage(const std::string &message);

    static Json::Value buildAccessUpdatedMessage(const int &targetUser, const int &idProject, bool canWrite);
    static Json::Value buildAccessRevokedMessage(const int &targetUser, const int &idProject);

    static Json::Value buildCreateProjectMessage(const std::string &projectName, const int &idProject);
    static Json::Value buildDeleteProjectMessage(const int &idProject);
    static Json::Value buildProjectListMessage(const std::vector<Json::Value> &projects);

    /**
     * @brief Builds a JSON object containing information about a project.
     *
     * @param idProject The ID of the project.
     * @param projectName The name of the project.
     * @param canWrite A boolean indicating whether the user has write access to the project.
     * @param idOwner The ID of the owner of the project.
     * @param ownerName The username of the owner of the project.
     * @param tagIds A vector of the tag_id of the project.
     * @return A Json object.
     */
    static Json::Value buildProjectInfo(const int &idProject, const std::string &projectName, bool canWrite, int idOwner, const std::string &ownerName, const std::vector<int> &tagIds = {});

    /**
     * @brief Builds a JSON message for creating a new tag.
     *
     * @param tagName The name of the new tag.
     * @param idTag The ID of the new tag.
     * @param idOwner The ID of the owner of the tag.
     * @return A Json object.
     */
    static Json::Value buildCreateTagMessage(const std::string &tagName, const int &idTag, const int &idOwner);

    /**
     * @brief Builds a JSON message for deleting a tag.
     *
     * @param idTag The ID of the tag to delete.
     * @return A Json object.
     */
    static Json::Value buildDeleteTagMessage(const int &idTag);

    /**
     * @brief Builds a JSON message containing a list of tags.
     *
     * @param tags A vector of Json::Value objects representing the tags.
     * @return A Json object.
     */
    static Json::Value buildTagListMessage(const std::vector<Json::Value> &tags);

    /**
     * @brief Builds a JSON object containing information about a tag.
     *
     * @param idTag The ID of the tag.
     * @param tagName The name of the tag.
     * @return A Json object.
     */
    static Json::Value buildTagSumInfo(const int &idTag, const std::string &tagName);

    /**
     * @brief Builds a JSON message for adding a tag to a project.
     *
     * @param idProject The ID of the project.
     * @param idTag The ID of the tag.
     * @return A Json object.
     */
    static Json::Value buildProjectTagAddedMessage(const int &idProject, const int &idTag);

    /**
     * @brief Builds a JSON message for removing a tag of a project.
     *
     * @param idProject The ID of the project.
     * @param idTag The ID of the tag.
     * @return A Json object.
     */
    static Json::Value buildProjectTagRemovedMessage(const int &idProject, const int &idTag);

    static Json::Value buildUsersListMessage(const std::vector<Json::Value> &users);
    static Json::Value buildUserInfo(const int &idUser, const std::string &username, bool canWrite);
    static Json::Value buildUserSumListMessage(const std::vector<Json::Value> &users);
    static Json::Value buildUserSumInfo(const int &idUser, const std::string &username);

    static Json::Value buildChangeMainFileMessage(int idProject, const std::string &filename);
/**
 * @brief Helper class for JSON operations.
 * It contains static methods to parse JSON strings, convert JSON values to strings, and build various JSON messages for different actions.
 * It also defines constants for action types and keys used in the JSON messages.
 */
class JsonHelper {
public:
    /**
     * @brief Converts a JSON string to a Json::Value object.
     * 
     * @param jsonString The JSON string to parse.
     * @return A Json::Value object representing the parsed JSON.
     */
    static Json::Value parseJson(const std::string& jsonString);

    /**
     * @brief Converts a Json::Value object to a string.
     * 
     * @param json The Json::Value object to convert.
     * @return A string representing the Json object.
     */
    static std::string jsonToString(const Json::Value& json);

    /**
     * @brief Builds a JSON message for a diff action.
     * 
     * @param diff The diff string to include in the message.
     * @return A Json object.
     */
    static Json::Value buildDiffMessage(const std::string& diff);

    /**
     * @brief Builds a JSON message to notify a change in the file tree.
     */
    static Json::Value buildTreeChangeNotif();

    /**
     * @brief Builds a JSON message containing the file tree.
     * 
     * @param tree The JSON representation of the file tree.
     * @return A Json object.
     */
    static Json::Value buildTreeMessage(const Json::Value& tree);

    /**
     * @brief Builds a JSON message for an error.
     * 
     * @param message The error message to include.
     * @return A Json object.
     */
    static Json::Value buildErrorMessage(const std::string& message);
    
    /**
     * @brief Builds a JSON message for a login action.
     * 
     * @param message The login message to include.
     * @return A Json object.
     */
    static Json::Value buildLoginMessage(const std::string& message);
    
    /**
     * @brief Builds a JSON message for a logout action.
     * 
     * @param message The logout message to include.
     * @return A Json object.
     */
    static Json::Value buildLogoutMessage(const std::string& message);

    /**
     * @brief Builds a JSON message indicating that a user's access has been updated.
     * 
     * @param targetUser The ID of the user whose access has been updated.
     * @param idProject The ID of the project for which access has been updated.
     * @param canWrite A boolean indicating whether the user has write access.
     * @return A Json object.
     */
    static Json::Value buildAccessUpdatedMessage(const int& targetUser, const int& idProject, bool canWrite);
    
    /**
     * @brief Builds a JSON message indicating that a user's access has been revoked.
     * 
     * @param targetUser The ID of the user whose access has been revoked.
     * @param idProject The ID of the project for which access has been revoked.
     * @return A Json object.
     */
    static Json::Value buildAccessRevokedMessage(const int& targetUser, const int& idProject);

    /**
     * @brief Builds a JSON message for creating a new project.
     * 
     * @param projectName The name of the new project.
     * @param idProject The ID of the new project.
     * @return A Json object.
     */
    static Json::Value buildCreateProjectMessage(const std::string& projectName, const int& idProject);
    
    /**
     * @brief Builds a JSON message for deleting a project.
     * 
     * @param idProject The ID of the project to delete.
     * @return A Json object.
     */
    static Json::Value buildDeleteProjectMessage(const int& idProject);

    /**
     * @brief Builds a JSON message containing a list of projects.
     * 
     * @param projects A vector of Json::Value objects representing the projects.
     * @return A Json object.
     */
    static Json::Value buildProjectListMessage(const std::vector<Json::Value>& projects);
    
    /**
     * @brief Builds a JSON object containing information about a project.
     * 
     * @param idProject The ID of the project.
     * @param projectName The name of the project.
     * @param canWrite A boolean indicating whether the user has write access to the project.
     * @param idOwner The ID of the owner of the project.
     * @param ownerName The username of the owner of the project.
     * @return A Json object.
     */
    static Json::Value buildProjectInfo(const int& idProject, const std::string& projectName, bool canWrite, int idOwner, const std::string& ownerName);
    
    /**
     * @brief Builds a JSON message containing a list of users.
     * 
     * @param users A vector of Json::Value objects representing the users.
     * @return A Json object.   
     */
    static Json::Value buildUsersListMessage(const std::vector<Json::Value>& users);

    /**
     * @brief Builds a JSON object containing information about a user.
     * 
     * @param idUser The ID of the user.
     * @param username The username of the user.
     * @param canWrite A boolean indicating whether the user has write access.
     * @return A Json object.
     */
    static Json::Value buildUserInfo(const int& idUser, const std::string& username, bool canWrite);
    
    /**
     * @brief Builds a JSON message containing a summary list of users.
     * 
     * @param users A vector of Json::Value objects representing the users.
     * @return A Json object.
     */
    static Json::Value buildUserSumListMessage(const std::vector<Json::Value>& users);
    
    /**
     * @brief Builds a JSON object containing summary information about a user.
     *  
     * @param idUser The ID of the user.
     * @param username The username of the user.
     * @return A Json object.
     */
    static Json::Value buildUserSumInfo(const int& idUser, const std::string& username);

    /**
     * @brief Builds a JSON message indicating that the main file of a project has changed.
     * 
     * @param idProject The ID of the project.
     * @param filename The new main file name.
     * @return A Json object.
     */
    static Json::Value buildChangeMainFileMessage(int idProject, const std::string& filename);

    /**
     * @brief Builds a JSON message indicating that there is a new render available.
     * 
     * @param hasNewer A boolean indicating whether there is a newer render available.
     * @param renderTimestampMs The timestamp of the new render in milliseconds.
     * @return A Json object.
     */
    static Json::Value buildNewRenderRespMessage(bool hasNewer, int64_t renderTimestampMs);

    /**
     * @brief Builds a JSON message indicating that there is a new log available.
     * 
     * @param hasNewer A boolean indicating whether there is a newer log available.
     * @return A Json object.
     */
    static Json::Value buildNewLogWSMessage(bool hasNewer);
    
    /**
     * @brief Builds a JSON message containing new log content for an HTTP response.
     * 
     * @param content The new log content.
     * @param actualCursor The current cursor position in the log.
     * @param reset A boolean indicating whether to reset the log.
     * @return A Json object.
     */
    static Json::Value buildNewLogHttpMessage(const std::string & content, const std::uint64_t & actualCursor, bool reset);

    /**
     * @brief Builds a JSON message indicating that a WebSocket connection has been established.
     * 
     * @return A Json object.
     */
    static Json::Value buildWsConnectedMessage();

    /// @brief Key for the "action" field in JSON messages.
    inline static const std::string ACTION_KEY = "action";

    /// @brief Key for the "error" action type in JSON messages.
    inline static const std::string ERROR_ACTION = "error";
    /// @brief Key for the "message" field in JSON messages.
    inline static const std::string MSG_KEY = "message";

    
    /// @brief Key for the "diff" action type in JSON messages.
    inline static const std::string DIFF_ACTION = "diff";

    /// @brief Key for the "patch" field in JSON messages related to diffs.
    inline static const std::string DIFF_PATCH_KEY = "patch";

    /// @brief Key for the "switch_file" action type in JSON messages.
    inline static const std::string SWITCH_FILE_ACTION = "switch_file";
    /// @brief Key for the "filename" field in JSON messages related to switching files.
    inline static const std::string SWITCH_FILENAME_KEY = "filename";

    /// @brief Key for the "notify tree change" action type in JSON messages.
    inline static const std::string TREE_CHANGE_ACTION = "tree";
    /// @brief Key for the "tree" action type in JSON messages.
    inline static const std::string TREE_ACTION = "tree";

    /// @brief Key for the "content" field in JSON messages related to trees.
    inline static const std::string TREE_CONTENT_KEY = "content";

    /// @brief Key for the "login" action type in JSON messages.
    inline static const std::string LOGIN_ACTION = "login";

    /// @brief Key for the "logout" action type in JSON messages.
    inline static const std::string LOGOUT_ACTION = "logout";

    /// @brief Key for the "access updated" action type in JSON messages.
    inline static const std::string ACCESS_UPDATED_ACTION = "access_updated";
    /// @brief Key for the "access revoked" action type in JSON messages.
    inline static const std::string ACCESS_REVOKED_ACTION = "access_revoked";
    /// @brief Key for the "user" field in JSON messages related to access updates.
    inline static const std::string ACCESS_TARGET_KEY = "user";
    /// @brief Key for the "project" field in JSON messages related to access updates.
    inline static const std::string ACCESS_PROJECT_KEY = "project";
    /// @brief Key for the "canWrite" field in JSON messages related to access updates.
    inline static const std::string ACCESS_WRITEABLE_KEY = "canWrite";

    /// @brief Key for the "create project" action type in JSON messages.
    inline static const std::string CREATE_PROJECT_ACTION = "create_project";
    /// @brief Key for the "delete project" action type in JSON messages.
    inline static const std::string DELETE_PROJECT_ACTION = "delete_project";
    /// @brief Key for the "project_name" field in JSON messages related to projects.
    inline static const std::string PROJECT_NAME_KEY = "project_name";
    /// @brief Key for the "id" field in JSON messages related to projects.
    inline static const std::string PROJECT_ID_KEY = "id";
    /// @brief Key for the "owner_id" field in JSON messages related to projects.
    inline static const std::string PROJECT_OWNER_ID_KEY = "owner_id";
    /// @brief Key for the "owner_name" field in JSON messages related to projects.
    inline static const std::string PROJECT_OWNER_USERNAME_KEY = "owner_name";

    /// @brief Key for the "project_list" action type in JSON messages.
    inline static const std::string PROJECT_LIST_ACTION = "project_list";
    /// @brief Key for the "projects" field in JSON messages related to project lists.
    inline static const std::string PROJECTS_KEY = "projects";
    /// @brief Key for the "canWrite" field in JSON messages related to projects.
    inline static const std::string PROJECT_WRITEABLE_KEY = "canWrite";

    /// @brief Key for the "create_tag" action type in JSON messages.
    inline static const std::string CREATE_TAG_ACTION = "create_tag";
    /// @brief Key for the "delete_tag" action type in JSON messages.
    inline static const std::string DELETE_TAG_ACTION = "delete_tag";
    /// @brief Key for the "tag_name" field in JSON messages related to tags.
    inline static const std::string TAG_NAME_KEY = "tag_name";
    /// @brief Key for the "id" field in JSON messages related to tags.
    inline static const std::string TAG_ID_KEY = "id";
    /// @brief Key for the "owner_id" field in JSON messages related to tags.
    inline static const std::string TAG_OWNER_ID_KEY = "owner_id";
    /// @brief Key for the "tags_list" action type in JSON messages.
    inline static const std::string TAGS_LIST_ACTION = "tags_list";
    /// @brief Key for the "tags" field in JSON messages related to tag lists.
    inline static const std::string TAGS_KEY = "tags";
    /// @brief Key for the "tags_list" action type in JSON messages.
    inline static const std::string ADD_PROJECT_TAG_ACTION = "add_project_tag";
    /// @brief Key for the "tags_list" action type in JSON messages.
    inline static const std::string REMOVE_PROJECT_TAG_ACTION = "remove_project_tag";
    /// @brief Key for the "project" field in JSON messages related to project tags.
    inline static const std::string PROJECT_TAG_PROJECT_KEY = "project";
    /// @brief Key for the "tag" field in JSON messages related to project tags.
    inline static const std::string PROJECT_TAG_TAG_KEY = "tag";

    /// @brief Key for the "users_list" action type in JSON messages.
    inline static const std::string USERS_LIST_ACTION = "users_list";
    /// @brief Key for the "users" field in JSON messages related to user lists.
    inline static const std::string USERS_KEY = "users";
    /// @brief Key for the "username" field in JSON messages related to users.
    inline static const std::string USERNAME_KEY = "username";
    /// @brief Key for the "id" field in JSON messages related to users.
    inline static const std::string USER_ID_KEY = "id";
    /// @brief Key for the "canWrite" field in JSON messages related to users.
    inline static const std::string USER_WRITEABLE_KEY = "canWrite";

    /// @brief Key for the "change_main_file" action type in JSON messages.
    inline static const std::string CHANGE_MAIN_FILE_ACTION = "change_main_file";

    /// @brief Key for the "new_render" action type in JSON messages.
    inline static const std::string NEW_RENDER_ACTION = "new_render";
    /// @brief Key for the "has_newer" field in JSON messages related to new renders.
    inline static const std::string HAS_NEWER_KEY = "has_newer";
    /// @brief Key for the "timestamp" field in JSON messages related to new renders.
    inline static const std::string TIMESTAMP_KEY = "timestamp";

    /// @brief Key for the "new_log" action type in JSON messages.
    inline static const std::string NEW_LOG_ACTION = "new_log";
    /// @brief Key for the "cursor" field in JSON messages related to new logs.
    inline static const std::string CURSOR_KEY = "cursor";
    /// @brief Key for the "reset" field in JSON messages related to new logs.
    inline static const std::string RESET_KEY = "reset";
    /// @brief Key for the "content" field in JSON messages related to new logs.
    inline static const std::string CONTENT_KEY = "content";

    /// @brief Key for the "ws_connected" action type in JSON messages.
    inline static const std::string WS_CONNECTED_ACTION = "ws_connected";

private:
    static void addAction(Json::Value &json, const std::string &action);
};