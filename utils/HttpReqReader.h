#pragma once
#include <drogon/drogon.h>

/**
 * @brief Helper class for reading HTTP request parameters.
 * 
 * Can read parameters from both query strings and JSON bodies, and verify if the parameters are valid and not missing.
 * If any parameter is missing or invalid, it rejects the request and calls the provided callback.
 */
class HttpReqReader
{
public:
    using Callback = std::function<void(const drogon::HttpResponsePtr &)>;

    // Où chercher le paramètre. Any = la query d'abord, puis le body JSON.
    enum class Source { Query, Body, Any };

    explicit HttpReqReader(const drogon::HttpRequestPtr &req);

    std::string getString(const std::string &name, Source source = Source::Any);
    int getInt(const std::string &name, Source source = Source::Any);
    bool getBool(const std::string &name, Source source = Source::Any);
    
    bool rejectIfInvalid(const std::function<void(const drogon::HttpResponsePtr &)> &callback);

private:
    std::optional<std::string> find(const std::string &name, Source source) const;

    drogon::HttpRequestPtr _req;
    std::shared_ptr<Json::Value> _json;   // null si le body n'est pas du JSON
    std::vector<std::string> _missing;
    std::vector<std::string> _invalid;
    bool _requireBody = false;
};