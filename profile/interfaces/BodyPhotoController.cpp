#include "BodyPhotoController.h"
#include "../../auth/application/AuthCommandService.h"
#include "../../auth/infrastructure/SupabaseIdentityProvider.h"
#include "../../shared/infrastructure/SupabaseClient.h"
#include "../../shared/interfaces/HttpSupport.h"
using namespace drogon;
namespace mirage::profile
{
namespace
{
const auth::SupabaseIdentityProvider provider;
const auth::AuthQueryService identities(provider);
const std::string kBucket = "mirage-avatar-photos";
using Callback = http::Callback;
// The caller's token (storage policies apply to it), their folder and its files, newest first.
using Listed = std::function<void(const std::string &token, const std::string &folder,
                                  const Json::Value &files)>;

void storageFailed(const Callback &callback)
{
    http::error(callback, k502BadGateway, "photo_storage_unavailable");
}

// Authenticates, then lists the user's own photos. The owner is never read from the request.
void withPhotos(const HttpRequestPtr &req, const Callback &callback, Listed done)
{
    std::string token;
    if (!http::bearer(req, token, callback))
        return;
    identities.handle(auth::GetCurrentUserQuery{token}, [token, callback,
                                                         done = std::move(done)](ApiResult who) {
        if (who.status != 200)
        {
            http::reply(callback, static_cast<HttpStatusCode>(who.status), who.body);
            return;
        }
        const auto id = who.body.get("id", "").asString();
        if (id.empty())
        {
            http::error(callback, k502BadGateway, "invalid_identity_response");
            return;
        }
        const auto folder = id + "/body";
        Json::Value query;
        query["prefix"] = folder;
        query["limit"] = 100;
        query["sortBy"]["column"] = "created_at";
        query["sortBy"]["order"] = "desc";
        SupabaseClient::request(Post, "/storage/v1/object/list/" + kBucket, query, token,
                                [token, folder, callback, done](ApiResult listed) {
                                    if (listed.status >= 400 || !listed.body.isArray())
                                        storageFailed(callback);
                                    else
                                        done(token, folder, listed.body);
                                });
    });
}

// Deletes the files from index `first` on, then continues.
void discard(const std::string &token, const std::string &folder, const Json::Value &files,
             Json::ArrayIndex first, const Callback &callback, std::function<void()> then)
{
    Json::Value body;
    body["prefixes"] = Json::Value(Json::arrayValue);
    for (auto i = first; i < files.size(); ++i)
        body["prefixes"].append(folder + "/" + files[i]["name"].asString());
    if (body["prefixes"].empty())
    {
        then();
        return;
    }
    SupabaseClient::request(Delete, "/storage/v1/object/" + kBucket, body, token,
                            [callback, then = std::move(then)](ApiResult result) {
                                if (result.status >= 400)
                                    storageFailed(callback);
                                else
                                    then();
                            });
}

// Storage answers with a link relative to its own /storage/v1 root.
void sign(const std::string &token, const std::string &path, const Json::Value &body,
          const char *key, const Callback &callback)
{
    SupabaseClient::request(Post, path, body, token, [callback, key](ApiResult result) {
        const auto relative = result.body.get(key, "").asString();
        if (result.status >= 400 || relative.empty() || relative[0] != '/')
        {
            storageFailed(callback);
            return;
        }
        Json::Value json;
        json["url"] = SupabaseClient::baseUrl() + "/storage/v1" + relative;
        http::reply(callback, k200OK, json);
    });
}
} // namespace

void BodyPhotoController::access(const HttpRequestPtr &req, Callback &&callback)
{
    withPhotos(req, callback,
               [callback](const std::string &token, const std::string &folder,
                          const Json::Value &files) {
                   if (files.empty())
                   {
                       http::error(callback, k404NotFound, "body_photo_not_found");
                       return;
                   }
                   Json::Value body;
                   body["expiresIn"] = 300;
                   sign(token,
                        "/storage/v1/object/sign/" + kBucket + "/" + folder + "/" +
                            files[0]["name"].asString(),
                        body, "signedURL", callback);
               });
}

// Returns a link where the client PUTs the new JPEG.
void BodyPhotoController::upload(const HttpRequestPtr &req, Callback &&callback)
{
    withPhotos(req, callback,
               [callback](const std::string &token, const std::string &folder,
                          const Json::Value &files) {
                   // The current photo stays until the next upload, so a failed one loses nothing.
                   discard(token, folder, files, 1, callback, [token, folder, callback] {
                       sign(token,
                            "/storage/v1/object/upload/sign/" + kBucket + "/" + folder + "/" +
                                drogon::utils::getUuid() + ".jpg",
                            Json::Value(Json::objectValue), "url", callback);
                   });
               });
}

void BodyPhotoController::remove(const HttpRequestPtr &req, Callback &&callback)
{
    withPhotos(req, callback,
               [callback](const std::string &token, const std::string &folder,
                          const Json::Value &files) {
                   discard(token, folder, files, 0, callback, [callback] {
                       auto response = HttpResponse::newHttpResponse();
                       response->setStatusCode(k204NoContent);
                       callback(response);
                   });
               });
}
} // namespace mirage::profile
