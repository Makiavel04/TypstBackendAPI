#pragma once
#include <string>
#include <json/json.h>

class JsonHelper {
public:
    static Json::Value parseJson(const std::string& jsonString);
    static std::string jsonToString(const Json::Value& json);

    static Json::Value buildDiffMessage(const std::string& diff);
    static Json::Value buildTreeChangeNotif();
    static Json::Value buildTreeMessage(const Json::Value& tree);
    static Json::Value buildErrorMessage(const std::string& message);
    static Json::Value buildLoginMessage(const std::string& message);
    static Json::Value buildLogoutMessage(const std::string& message);

    static Json::Value buildAccessUpdatedMessage(const int& targetUser, const int& idProject, bool canWrite);
    static Json::Value buildAccessRevokedMessage(const int& targetUser, const int& idProject);

    static Json::Value buildCreateProjectMessage(const std::string& projectName, const int& idProject);
    static Json::Value buildDeleteProjectMessage(const int& idProject);
    static Json::Value buildProjectListMessage(const std::vector<Json::Value>& projects);
    static Json::Value buildProjectInfo(const int& idProject, const std::string& projectName, bool canWrite, int idOwner, const std::string& ownerName);
    
    static Json::Value buildUsersListMessage(const std::vector<Json::Value>& users);
    static Json::Value buildUserInfo(const int& idUser, const std::string& username, bool canWrite);
    static Json::Value buildUserSumListMessage(const std::vector<Json::Value>& users);
    static Json::Value buildUserSumInfo(const int& idUser, const std::string& username);

    static Json::Value buildChangeMainFileMessage(int idProject, const std::string& filename);

    static Json::Value buildNewRenderRespMessage(bool hasNewer, int64_t renderTimestampMs);

    static Json::Value buildNewLogWSMessage(bool hasNewer);
    static Json::Value buildNewLogHttpMessage(const std::string & content, const std::uint64_t & actualCursor, bool reset);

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

    inline static const std::string USERS_LIST_ACTION = "users_list";
    inline static const std::string USERS_KEY = "users";
    inline static const std::string USERNAME_KEY = "username";
    inline static const std::string USER_ID_KEY = "id";
    inline static const std::string USER_WRITEABLE_KEY = "canWrite";

    inline static const std::string CHANGE_MAIN_FILE_ACTION = "change_main_file";

    inline static const std::string NEW_RENDER_ACTION = "new_render";
    inline static const std::string HAS_NEWER_KEY = "has_newer";
    inline static const std::string TIMESTAMP_KEY = "timestamp";

    inline static const std::string NEW_LOG_ACTION = "new_log";
    inline static const std::string CURSOR_KEY = "cursor";
    inline static const std::string RESET_KEY = "reset";
    inline static const std::string CONTENT_KEY = "content";

private:
    static void addAction(Json::Value & json, const std::string & action);
};