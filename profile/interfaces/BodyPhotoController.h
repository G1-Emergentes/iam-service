#pragma once
#include <drogon/HttpController.h>
namespace mirage::profile
{
// The body photo used for outfit previews, without the avatar worker. It lives in the private
// bucket mirage-avatar-photos under {user_id}/body/, protected by the bucket's owner policies,
// so no table is needed.
class BodyPhotoController : public drogon::HttpController<BodyPhotoController>
{
  public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(BodyPhotoController::access, "/api/v1/body-photo", drogon::Get);
    ADD_METHOD_TO(BodyPhotoController::upload, "/api/v1/body-photo/upload", drogon::Post);
    ADD_METHOD_TO(BodyPhotoController::remove, "/api/v1/body-photo", drogon::Delete);
    METHOD_LIST_END
    using Callback = std::function<void(const drogon::HttpResponsePtr &)>;
    void access(const drogon::HttpRequestPtr &, Callback &&);
    void upload(const drogon::HttpRequestPtr &, Callback &&);
    void remove(const drogon::HttpRequestPtr &, Callback &&);
};
} // namespace mirage::profile
