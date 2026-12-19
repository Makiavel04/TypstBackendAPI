#pragma once
#include <drogon/drogon.h>
#include <string>
#include <functional>
#include <json/json.h>

/**
 * @brief Helper class for sending HTTP responses.
 * 
 * It contains static methods to send JSON responses, simple messages, empty responses, and files as responses.
 */
class ResponseHelper
{
public:
    /**
     * @brief Sends a simple JSON response with a status and message.
     * 
     * @param callback The callback function to send the response.
     * @param statusCode The HTTP status code for the response.
     * @param status The status string to include in the response.
     * @param message The message string to include in the response.
     */
    static void sendSimpleMessage(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const std::string &status, const std::string &message);

    /**
     * @brief Sends a JSON response with the provided Json object.
     * 
     * @param callback The callback function to send the response.
     * @param statusCode The HTTP status code for the response.
     * @param respJson The Json object to include in the response.
     */
    static void sendJson(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const Json::Value &respJson);
    
    /**
     * @brief Sends an empty response with the specified HTTP status code.
     * 
     * @param callback The callback function to send the response.
     * @param statusCode The HTTP status code for the response.
     */
    static void sendEmpty(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode);
    
    /**
     * @brief Sends a file as a response with the specified HTTP status code.
     * 
     * @param callback The callback function to send the response.
     * @param statusCode The HTTP status code for the response.
     * @param filePath The path to the file to send.
     */
    static void sendFile(std::function<void(const drogon::HttpResponsePtr &)> callback, drogon::HttpStatusCode statusCode, const std::filesystem::path &filePath);
};