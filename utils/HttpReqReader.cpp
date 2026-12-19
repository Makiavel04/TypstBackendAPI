#include "utils/HttpReqReader.h"
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"

HttpReqReader::HttpReqReader(const drogon::HttpRequestPtr &req)
    : _req(req), _json(req->getJsonObject()) {
        if (_json && !_json->isObject()) _json.reset();
    }

std::optional<std::string> HttpReqReader::find(const std::string &name, Source source) const
{
    if (source == Source::Query || source == Source::Any) {
        std::string v = _req->getParameter(name);
        if (!v.empty()) return v;
    }

    if ((source == Source::Body || source == Source::Any) && _json && _json->isMember(name)) {
        const Json::Value &v = (*_json)[name];
        if (v.isNull() || v.isArray() || v.isObject()) return std::nullopt; // Si v n'est pas une valeur simple

        std::string s = v.asString();          
        if (!s.empty()) return s;
    }

    return std::nullopt;
}

std::string HttpReqReader::getString(const std::string &name, Source source)
{
    if(source == Source::Body) _requireBody = true;

    auto v = find(name, source);
    if (!v) {
        _missing.push_back(name);
        return "";
    }
    return *v;
}

int HttpReqReader::getInt(const std::string &name, Source source)
{
    if(source == Source::Body) _requireBody = true;

    auto v = find(name, source);
    if (!v) {
        _missing.push_back(name);
        return 0;
    }
    try {
        size_t pos = 0;
        int value = std::stoi(*v, &pos);
        if (pos != v->size()) // "12abc" : tout n'a pas été lu
            throw std::invalid_argument("caractères dans le nombre");
        return value;
    } catch (const std::exception &) {
        _invalid.push_back(name + " (entier attendu)");
        return 0;
    }
}

bool HttpReqReader::getBool(const std::string &name, Source source)
{
    if(source == Source::Body) _requireBody = true;

    auto v = find(name, source);
    if (!v) {
        _missing.push_back(name);
        return false;
    }
    std::string s = *v;
    std::transform(s.begin(), s.end(), s.begin(), ::tolower); // transforme la valeur extraite en quelque chose d'uniforme
    if (s == "true" || s == "1") return true;
    if (s == "false" || s == "0") return false;

    _invalid.push_back(name + " (booléen attendu)");
    return false;
}

bool HttpReqReader::rejectIfInvalid(const Callback &callback)
{
    if (_missing.empty() && _invalid.empty()) return false;

    auto join = [](const std::vector<std::string> &v) { // concatène les éléments d'un vecteur en une chaîne, séparés par ", "
        std::string out;
        for (size_t i = 0; i < v.size(); ++i) out += (i ? ", " : "") + v[i];
        return out;
    };

    std::string msg;
    if(_requireBody && !_json) msg += "Corps de la requête JSON manquant ou invalide. ";
    if (!_missing.empty()) msg += "Paramètre(s) manquant(s) : " + join(_missing) + ". ";
    if (!_invalid.empty()) msg += "Paramètre(s) invalide(s) : " + join(_invalid) + ".";

    ResponseHelper::sendJson(callback, drogon::k400BadRequest, JsonHelper::buildErrorMessage(msg));
    return true;
}