#include <string>
#include <json/json.h>

class JsonHelper {
public:
    static Json::Value parseJson(const std::string& jsonString);

    static std::string buildDiffMessage(const std::string& diff);
    static std::string makeErrorMessage(const std::string& message);


    inline static const std::string ACTION_KEY = "action";

    inline static const std::string ERROR_ACTION = "error";
    inline static const std::string ERROR_MSG_KEY = "message";
    
    inline static const std::string DIFF_ACTION = "diff";
    inline static const std::string DIFF_PATCH_KEY = "patch";

    inline static const std::string SWITCH_FILE_ACTION = "switch_file";
    inline static const std::string SWITCH_FILENAME_KEY = "filename";
private:
    static void addAction(Json::Value & json, const std::string & action);
    static std::string jsonToString(const Json::Value& json);
};