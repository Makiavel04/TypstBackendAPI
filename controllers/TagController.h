#pragma once
#include <drogon/HttpController.h>
#include <string>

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

    void createTag(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void deleteTag(const drogon::HttpRequestPtr &req,
                   std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                   int idTag);

    void getTagsFromPattern(const drogon::HttpRequestPtr &req,
                            std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void getUserTags(const drogon::HttpRequestPtr &req,
                     std::function<void(const drogon::HttpResponsePtr &)> &&callback);

    void addTagToProject(const drogon::HttpRequestPtr &req,
                         std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                         int idProject);

    void removeTagFromProject(const drogon::HttpRequestPtr &req,
                              std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                              int idProject, int idTag);

    void getProjectTags(const drogon::HttpRequestPtr &req,
                        std::function<void(const drogon::HttpResponsePtr &)> &&callback,
                        int idProject);
};
