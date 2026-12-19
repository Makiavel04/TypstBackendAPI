#include "UserController.h"
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/SessionHelper.h"
#include "utils/HttpReqReader.h"
void UserController::getUsersFromPattern(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int requestingUserId = SessionHelper::getUserIdFromSession(req);
    if (requestingUserId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    std::string getUsers = "SELECT id, username "
        "FROM users "
        "WHERE LOWER(username) LIKE LOWER($1) "
        "ORDER BY username ASC "
        "LIMIT $2;";

    HttpReqReader reader(req);
    std::string pattern = reader.getString("pattern", HttpReqReader::Source::Query);
    LOG_INFO << "[USERS] Fetching users on pattern: " << pattern;
    if(reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[USERS] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getUsers,
        [callback, pattern](const drogon::orm::Result &result)
        {
            std::vector<Json::Value> usersList;

            for (auto const &row : result)
            {
                Json::Value userObj = JsonHelper::buildUserSumInfo(
                    row["id"].as<int>(),
                    row["username"].as<std::string>());
                usersList.push_back(userObj);
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildUserSumListMessage(usersList));
            LOG_INFO << "[USERS] Successfully fetched users on pattern: " << pattern;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[USERS] DB Exception during users fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
            return;
        },
        "%" + pattern + "%", 
        10 // Limite à 10 résultats pour éviter de surcharger la réponse
    );
}