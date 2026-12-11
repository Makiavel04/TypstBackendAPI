#include "AuthController.h"
#include "utils/Argon2Helper.h"
#include <drogon/drogon.h>
#include <filesystem>
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"
#include "utils/HttpReqReader.h"
#include "utils/SessionHelper.h"

void AuthController::registerUser(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    if(SessionHelper::getUserIdFromSession(req) != -1){
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User already authenticated."));
        LOG_ERROR << "[REGISTER] User already authenticated.";
        return;
    }

    LOG_INFO << "[REGISTER] New register request.";
    const std::string insertUserRequest = "INSERT INTO users (username, password_hash) VALUES ($1, $2)";

    HttpReqReader reader(req);
    std::string username = reader.getString("username", HttpReqReader::Source::Body);
    std::string password = reader.getString("password", HttpReqReader::Source::Body);
    if (reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[REGISTER] Invalid request parameters.";
        return;
    }
    LOG_INFO << "[REGISTER] Registering user : " << username;
    
    try
    {
        std::string hashedPassword = Argon2Helper::hashPassword(password);

        auto dbClient = drogon::app().getDbClient();

        dbClient->execSqlAsync(
            insertUserRequest,
            [callback, username, req](const drogon::orm::Result &result)
            {
                if(result.affectedRows() == 0){
                    ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database insert failed (e.g. user already exists)"));
                    return;
                }

                int id = static_cast<int>(result.insertId());
                req->session()->insert("userId", id);
                ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildLoginMessage("Register successful"));
                LOG_INFO << "[REGISTER] Registering successful : " << username;
                return;
            },
            [callback](const drogon::orm::DrogonDbException &e)
            {
                LOG_ERROR << "[REGISTER] DB Exception: " << e.base().what();
                ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Database insert failed (e.g. user already exists)"));
            },
            username, hashedPassword);
    }
    catch (const std::exception &e)
    {
        LOG_ERROR << "[REGISTER] Hashing Exception: " << e.what();
        ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error during hashing"));
    }
}

void AuthController::loginUser(
    const drogon::HttpRequestPtr &req,
    std::function<void(const drogon::HttpResponsePtr &)> &&callback)
{
    if(SessionHelper::getUserIdFromSession(req) != -1){
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User already authenticated."));
        LOG_ERROR << "[LOGIN] User already authenticated.";
        return;
    }
    LOG_INFO << "[LOGIN] New login request.";
    const std::string fetchUserRequest = "SELECT id, password_hash FROM users WHERE username = $1";
    
    HttpReqReader reader(req);
    std::string username = reader.getString("username", HttpReqReader::Source::Body);
    std::string password = reader.getString("password", HttpReqReader::Source::Body);
    if (reader.rejectIfInvalid(callback)) {
        LOG_ERROR << "[LOGIN] Invalid request parameters.";
        return;
    }
    LOG_INFO << "[LOGIN] Logging in user : " << username;
    auto dbClient = drogon::app().getDbClient();

    dbClient->execSqlAsync(
        fetchUserRequest,
        [callback, password, req](const drogon::orm::Result &result)
        {
            if (result.size() == 0)
            {
                ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("Invalid username or password"));
                LOG_ERROR << "[LOGIN] User not found.";
                return;
            }

            int storedId = result[0]["id"].as<int>();
            std::string storedHash = result[0]["password_hash"].as<std::string>();

            if (Argon2Helper::verifyPassword(password, storedHash))
            {
                req->session()->insert("userId", storedId);
                ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildLoginMessage("Login successful"));
                LOG_INFO << "[LOGIN] Login successful for user ID: " << storedId;
                return;
            }
            else
            {
                ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("Invalid username or password"));
                LOG_ERROR << "[LOGIN] Invalid password for user ID: " << storedId;
                return;
            }
        },
        [callback](const drogon::orm::DrogonDbException &e)
        {
            LOG_ERROR << "DB Exception during login: " << e.base().what();
            ResponseHelper::sendJson(callback, drogon::k500InternalServerError, JsonHelper::buildErrorMessage("Internal server error during login"));
            return;
        },
        username);
}

void AuthController::logoutUser(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return;
    }
    LOG_INFO << "[LOGOUT] Logout request from " << userId;
    
    auto session = req->session();
    if (session){
        session->clear();
        LOG_INFO << "[LOGOUT] Session cleared.";
    }

    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildLogoutMessage("Logout successful."));
}


void AuthController::isUserAuthenticated(const drogon::HttpRequestPtr &req, std::function<void(const drogon::HttpResponsePtr &)> &&callback){
    int userId = SessionHelper::getUserIdFromSession(req);
    if (userId == -1) {
        ResponseHelper::sendJson(callback, drogon::k401Unauthorized, JsonHelper::buildErrorMessage("User not authenticated."));
        return; 
    }

    ResponseHelper::sendJson(callback, drogon::k200OK, JsonHelper::buildLoginMessage("User is authenticated."));
}