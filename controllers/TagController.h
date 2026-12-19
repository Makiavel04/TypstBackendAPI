#pragma once
#include <drogon/HttpController.h>
#include <string>

/**
 * @brief Controller for handling tag-related HTTP requests.
 */
class TagController : public drogon::HttpController<TagController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(TagController::createTag, "/back/tags/create", drogon::Post, "AuthFilter");
    ADD_METHOD_TO(TagController::deleteTag, "/back/tags/{idTag}/delete", drogon::Delete, "AuthFilter");
    ADD_METHOD_TO(TagController::getTagsFromPattern, "/back/tags/search", drogon::Get, "AuthFilter");
    ADD_METHOD_TO(TagController::getUserTags, "/back/tags/list", drogon::Get, "AuthFilter");
    ADD_METHOD_TO(TagController::addTagToProject, "/back/projects/{idProject}/tags/add", drogon::Post, "AuthFilter");
    ADD_METHOD_TO(TagController::removeTagFromProject, "/back/projects/{idProject}/tags/{idTag}/remove", drogon::Delete, "AuthFilter");
    ADD_METHOD_TO(TagController::getProjectTags, "/back/projects/{idProject}/tags", drogon::Get, "AuthFilter");
    METHOD_LIST_END

    /**
     * @brief Creates a new tag.
     *
     * Route: POST /back/tags/create (filter: `AuthFilter`).
     *
     * @par Body parameters:
     * - tagName (string): The name of the new tag.
     */
    void createTag(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Deletes a tag.
     *
     * Route: DELETE /back/tags/{idTag}/delete (filter: `AuthFilter`).
     *
     * @par Route parameters:
     * - idTag (int): The ID of the tag to delete.
     */
    void deleteTag(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                   int idTag);

    /**
     * @brief Handles the HTTP GET request to search for tags based on a pattern.
     *
     * Route: GET /back/tags/search (filter: `AuthFilter`).
     *
     * @par Query parameters:
     * - pattern (string, required): pattern to search tags names.
     */
    void getTagsFromPattern(const drogon::HttpRequestPtr &req,
                            std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Retrieves the list of tags for the authenticated user.
     *
     * Route: GET /back/tags/list (filter: `AuthFilter`).
     */
    void getUserTags(const drogon::HttpRequestPtr &req,
                     std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    /**
     * @brief Adds a new tag to the project.
     *
     * Route: POST /back/projects/{idProject}/tags/add (filter: `AuthFilter`).
     *
     * @par Body parameters:
     * - idProject (int): The ID of the project where the tag will be added.
     * - userId (int): The ID of the tag to add.
     */
    void addTagToProject(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                         int idProject);

    /**
     * @brief Removes a tag from a project.
     *
     * Route: DELETE /back/projects/{idProject}/tags/{idTag}/remove (filter: `AuthFilter`).
     *
     * @par Body parameters:
     * - idProject (int): The ID of the project where the tag will be removed.
     * - userId (int): The ID of the tag to remove.
     */
    void removeTagFromProject(const drogon::HttpRequestPtr &req,
                              std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                              int idProject, int idTag);

    /**
     * @brief Retrieves the list of tags for the selected project.
     *
     * Route: GET /back/projects/{idProject}/tags (filter: `AuthFilter`).
     *
     * @par Body parameters:
     * - idProject (int): The ID of the project where the tag will be removed.
     */
    void getProjectTags(const drogon::HttpRequestPtr &req,
                        std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                        int idProject);
};
