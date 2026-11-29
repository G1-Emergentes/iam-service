#pragma once
#include "../application/ApiResult.h"
#include <drogon/HttpTypes.h>
namespace mirage
{
class SupabaseClient
{
  public:
    static void request(drogon::HttpMethod method, const std::string &path, const Json::Value &body,
                        const std::string &bearer, Completion done);
    // Configured project URL, to complete the relative links Storage signs.
    static std::string baseUrl();
};
} // namespace mirage
