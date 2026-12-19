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

    static Json::Value buildNewRenderRespMessage(bool hasNewer, int64_t renderTimestampMs);

    inline static const std::string ACTION_KEY = "action";

    inline static const std::string ERROR_ACTION = "error";
    inline static const std::string MSG_KEY = "message";

    inline static const std::string DIFF_ACTION = "diff";
    inline static const std::string DIFF_PATCH_KEY = "patch";

    inline static const std::string SWITCH_FILE_ACTION = "switch_file";
    inline static const std::string SWITCH_FILENAME_KEY = "filename";

    inline static const std::string TREE_CHANGE_ACTION = "tree";
    inline static const std::string TREE_ACTION = "tree";
    inline static const std::string TREE_CONTENT_KEY = "content";

    inline static const std::string LOGIN_ACTION = "login";
    inline static const std::string LOGOUT_ACTION = "logout";

    inline static const std::string ACCESS_UPDATED_ACTION = "access_updated";
    inline static const std::string ACCESS_REVOKED_ACTION = "access_revoked";
    inline static const std::string ACCESS_TARGET_KEY = "user";
    inline static const std::string ACCESS_PROJECT_KEY = "project";
    inline static const std::string ACCESS_WRITEABLE_KEY = "canWrite";

    inline static const std::string CREATE_PROJECT_ACTION = "create_project";
    inline static const std::string DELETE_PROJECT_ACTION = "delete_project";
    inline static const std::string PROJECT_NAME_KEY = "project_name";
    inline static const std::string PROJECT_ID_KEY = "id";
    inline static const std::string PROJECT_OWNER_ID_KEY = "owner_id";
    inline static const std::string PROJECT_OWNER_USERNAME_KEY = "owner_name";

    inline static const std::string PROJECT_LIST_ACTION = "project_list";
    inline static const std::string PROJECTS_KEY = "projects";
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

    inline static const std::string USERS_LIST_ACTION = "users_list";
    inline static const std::string USERS_KEY = "users";
    inline static const std::string USERNAME_KEY = "username";
    inline static const std::string USER_ID_KEY = "id";
    inline static const std::string USER_WRITEABLE_KEY = "canWrite";

    inline static const std::string CHANGE_MAIN_FILE_ACTION = "change_main_file";

    inline static const std::string NEW_RENDER_ASK_ACTION = "new_render_ask";
    inline static const std::string NEW_RENDER_RESP_ACTION = "new_render_resp";
    inline static const std::string HAS_NEWER_KEY = "has_newer";
    inline static const std::string TIMESTAMP_KEY = "timestamp";

private:
    static void addAction(Json::Value &json, const std::string &action);
};