/**
 *
 *  AuthFilter.cc
 *
 */

#include "filters/AuthFilter.h"
#include "utils/ResponseHelper.h"
#include "utils/jsonHelper.h"

using namespace drogon;


void AuthFilter::doFilter(const HttpRequestPtr &req,
                         FilterCallback &&fcb, // Callback de refus
                         FilterChainCallback &&fccb) // chaine pour la validation
{
    auto session = req->session();
    if (!session)
    {
        ResponseHelper::sendJson(
            fcb,
            drogon::k401Unauthorized,
            JsonHelper::buildErrorMessage("Authentication required"));
        return;
    }

    auto userIdOpt = session->getOptional<int>("userId");
    if (!userIdOpt.has_value())
    {
        ResponseHelper::sendJson(
            fcb,
            drogon::k401Unauthorized,
            JsonHelper::buildErrorMessage("Authentication required"));
        return;
    }

    // L'utilisateur est authentifié : on laisse passer vers le filtre suivant ou le contrôleur
    fccb();
}
