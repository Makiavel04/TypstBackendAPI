#include <drogon/drogon.h>
int main() {

    std::cout << "Configuring server..." << std::endl;
    drogon::app().loadConfigFile("./config.json");
    //drogon::app().loadConfigFile("../config.yaml");
    //Run HTTP framework,the method will block in the internal event loop
    drogon::app().registerPostHandlingAdvice(
        [](const drogon::HttpRequestPtr &req, const drogon::HttpResponsePtr &resp) {
            resp->addHeader("Access-Control-Allow-Origin", "*");
            resp->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
            resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, X-Requested-With");
        }
    );

    // Prise en charge des requêtes pré-vol CORS (Preflight OPTIONS)
    drogon::app().registerPreHandlingAdvice(
        [](const drogon::HttpRequestPtr &req,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback,
           std::function<void()> &&next) {
            if (req->getMethod() == drogon::Options) {
                auto resp = drogon::HttpResponse::newHttpResponse();
                resp->addHeader("Access-Control-Allow-Origin", "*");
                resp->addHeader("Access-Control-Allow-Methods", "GET, POST, PUT, DELETE, OPTIONS");
                resp->addHeader("Access-Control-Allow-Headers", "Content-Type, Authorization, X-Requested-With");
                resp->setStatusCode(drogon::k200OK);
                callback(resp);
                return;
            }
            next();
        }
    );

    drogon::app().registerBeginningAdvice([]() {
    drogon::app().getDbClient()->execSqlAsync("PRAGMA foreign_keys = ON;",
        [](const drogon::orm::Result&) {},
        [](const drogon::orm::DrogonDbException& e) { LOG_ERROR << e.base().what(); });
    });
    
    std::cout << "Running server..." << std::endl;
    drogon::app().run();
    return 0;
}
