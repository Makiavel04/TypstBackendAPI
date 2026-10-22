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


    inline static const std::string ACTION_KEY = "action";

    inline static const std::string ERROR_ACTION = "error";
    inline static const std::string ERROR_MSG_KEY = "message";
    
    inline static const std::string DIFF_ACTION = "diff";
    inline static const std::string DIFF_PATCH_KEY = "patch";

    inline static const std::string SWITCH_FILE_ACTION = "switch_file";
    inline static const std::string SWITCH_FILENAME_KEY = "filename";

    inline static const std::string TREE_CHANGE_ACTION = "tree";
    inline static const std::string TREE_ACTION = "tree";
    inline static const std::string TREE_CONTENT_KEY = "content";
private:
    static void addAction(Json::Value & json, const std::string & action);
};