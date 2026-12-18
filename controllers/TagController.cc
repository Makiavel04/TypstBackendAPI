#include "TagController.h"
#include <drogon/drogon.h>
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/SessionHelper.h"
#include "utils/HttpReqReader.h"

void TagController::createTag(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = tagName, $2 = userId
    const std::string insertTag = "INSERT INTO tag (name, id_owner) "
                                  "SELECT $1, u.id FROM users u "
                                  "WHERE u.id = $2;";

    HttpReqReader reader(req);
    std::string tagName = reader.getString("tagName", HttpReqReader::Source::Body);
    LOG_INFO << "[TAG] Create tag request for user ID: " << userId << " with tag name: " << tagName;
    if (reader.rejectIfInvalid(callback))
    {
        LOG_ERROR << "[TAG] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        insertTag,
        [callback, userId, tagName](const drogon::orm::Result &result)
        {
            if (result.affectedRows() == 0)
            {
                ResponseHelper::sendJson(callback, drogon::k409Conflict, JsonHelper::buildErrorMessage("Tag creation failed : this tag already exists."));
                LOG_ERROR << "[TAG] Tag creation failed for user ID: " << userId << " with tag name: " << tagName << " : tag already exists.";
                return;
            }
            int idTag = static_cast<int>(result.insertId()); // Récupère l'ID du tag nouvellement créé

            ResponseHelper::sendJson(callback, drogon::k201Created, JsonHelper::buildCreateTagMessage(tagName, idTag, userId));
            LOG_INFO << "[TAG] Tag created successfully (ID: " << idTag << ") for user ID: " << userId;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during tag creation: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during tag creation."));
            return;
        },
        tagName, userId);
}

void TagController::deleteTag(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idTag)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = idTag, $2 = userId
    const std::string deleteTag = "DELETE FROM tag "
                                  "WHERE id = $1 "
                                  "AND id_owner = $2;";

    LOG_INFO << "[TAG] Delete tag request for tag ID: " << idTag;

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        deleteTag,
        [callback, idTag, userId](const drogon::orm::Result &result)
        {
            if (result.affectedRows() == 0)
            {
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Tag deletion failed : tag not found or user is not the owner."));
                LOG_ERROR << "[TAG] Tag deletion failed for (tag: " << idTag << ", user: " << userId << ") : tag not found or user is not the owner.";
                return;
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildDeleteTagMessage(idTag));
            LOG_INFO << "[TAG] Tag deleted successfully for tag ID: " << idTag;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during tag deletion: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error during tag deletion."));
            return;
        },
        idTag, userId);
}

void TagController::getTagsFromPattern(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = pattern, $2 = userId, $3 = limit
    const std::string getTags = "SELECT id, name "
                                "FROM tag "
                                "WHERE LOWER(name) LIKE LOWER($1) "
                                "AND id_owner = $2 "
                                "ORDER BY name ASC "
                                "LIMIT $3;";

    HttpReqReader reader(req);
    std::string pattern = reader.getString("pattern", HttpReqReader::Source::Query);
    LOG_INFO << "[TAG] Fetching tags on pattern: " << pattern << " for user ID: " << userId;
    if (reader.rejectIfInvalid(callback))
    {
        LOG_ERROR << "[TAG] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getTags,
        [callback, pattern](const drogon::orm::Result &result)
        {
            std::vector<Json::Value> tagsList;

            for (auto const &row : result)
            {
                tagsList.push_back(JsonHelper::buildTagSumInfo(
                    row["id"].as<int>(),
                    row["name"].as<std::string>()));
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildTagListMessage(tagsList));
            LOG_INFO << "[TAG] Successfully fetched tags on pattern: " << pattern;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during tags fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
            return;
        },
        "%" + pattern + "%",
        userId,
        10 // Limite à 10 résultats pour éviter de surcharger la réponse
    );
}

void TagController::getUserTags(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = userId
    const std::string getTags = "SELECT id, name "
                                "FROM tag "
                                "WHERE id_owner = $1 "
                                "ORDER BY name COLLATE NOCASE ASC;";

    LOG_INFO << "[TAG] Fetching all tags of user ID: " << userId;

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getTags,
        [callback, userId](const drogon::orm::Result &result)
        {
            std::vector<Json::Value> tagsList;

            for (auto const &row : result)
            {
                tagsList.push_back(JsonHelper::buildTagSumInfo(
                    row["id"].as<int>(),
                    row["name"].as<std::string>()));
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildTagListMessage(tagsList));
            LOG_INFO << "[TAG] Successfully fetched all tags of user ID: " << userId;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during user tags fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
            return;
        },
        userId);
}

void TagController::addTagToProject(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = idProject, $2 = userId, $3 = idTag
    const std::string insertProjectTag = "INSERT INTO projectTag (projectId, tagId) "
                                         "SELECT a.id_project, t.id "
                                         "FROM access a "
                                         "JOIN tag t ON t.id_owner = a.id_user "
                                         "WHERE a.id_project = $1 AND a.id_user = $2 AND t.id = $3 "
                                         "ON CONFLICT(projectId, tagId) DO UPDATE SET tagId = excluded.tagId;";

    HttpReqReader reader(req);
    int idTag = reader.getInt("tagId", HttpReqReader::Source::Body);
    LOG_INFO << "[TAG] Add tag " << idTag << " to project ID: " << idProject << " from user ID: " << userId;
    if (reader.rejectIfInvalid(callback))
    {
        LOG_ERROR << "[TAG] Invalid request parameters.";
        return;
    }

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        insertProjectTag,
        [callback, idProject, idTag, userId](const drogon::orm::Result &result)
        {
            if (result.affectedRows() == 0)
            {
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Adding tag failed : project or tag not found, or no access to the project, or user is not the tag owner."));
                LOG_ERROR << "[TAG] Adding tag " << idTag << " to project " << idProject << " failed for user ID: " << userId;
                return;
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildProjectTagAddedMessage(idProject, idTag));
            LOG_INFO << "[TAG] Tag " << idTag << " added to project ID: " << idProject;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during project tag insert: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error while adding the tag."));
            return;
        },
        idProject, userId, idTag);
}

void TagController::removeTagFromProject(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject, int idTag)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = idProject, $2 = idTag, $3 = userId
    const std::string deleteProjectTag = "DELETE FROM projectTag "
                                         "WHERE projectId = $1 AND tagId = $2 "
                                         "AND EXISTS (SELECT 1 FROM tag WHERE id = $2 AND id_owner = $3);";

    LOG_INFO << "[TAG] Remove tag " << idTag << " from project ID: " << idProject << " from user ID: " << userId;

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        deleteProjectTag,
        [callback, idProject, idTag, userId](const drogon::orm::Result &result)
        {
            if (result.affectedRows() == 0)
            {
                ResponseHelper::sendJson(callback, drogon::k404NotFound, JsonHelper::buildErrorMessage("Removing tag failed : this tag is not on the project or user is not the tag owner."));
                LOG_ERROR << "[TAG] Removing tag " << idTag << " from project " << idProject << " failed for user ID: " << userId;
                return;
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildProjectTagRemovedMessage(idProject, idTag));
            LOG_INFO << "[TAG] Tag " << idTag << " removed from project ID: " << idProject;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during project tag deletion: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database error while removing the tag."));
            return;
        },
        idProject, idTag, userId);
}

void TagController::getProjectTags(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback, int idProject)
{
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1)
    {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }

    // $1 = idProject, $2 = userId
    const std::string getTags = "SELECT t.id, t.name "
                                "FROM projectTag pt "
                                "JOIN tag t ON t.id = pt.tagId "
                                "WHERE pt.projectId = $1 AND t.id_owner = $2 "
                                "ORDER BY t.name ASC;";

    LOG_INFO << "[TAG] Fetching tags of project ID: " << idProject << " for user ID: " << userId;

    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        getTags,
        [callback, idProject](const drogon::orm::Result &result)
        {
            std::vector<Json::Value> tagsList;

            for (auto const &row : result)
            {
                tagsList.push_back(JsonHelper::buildTagSumInfo(
                    row["id"].as<int>(),
                    row["name"].as<std::string>()));
            }

            ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildTagListMessage(tagsList));
            LOG_INFO << "[TAG] Successfully fetched tags of project ID: " << idProject;
            return;
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "[TAG] DB Exception during project tags fetch: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error"));
            return;
        },
        idProject, userId);
}