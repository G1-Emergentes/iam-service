#include "shared/interfaces/ApiDocumentation.h"
#include <charconv>
#include <cstdlib>
#include <drogon/drogon.h>
#include <string_view>

int main(int argc, char *argv[])
{
    unsigned int port = 8080;
    if (const char *configuredPort = std::getenv("PORT"))
    {
        const std::string_view value(configuredPort);
        const auto end = value.data() + value.size();
        const auto parsed = std::from_chars(value.data(), end, port);
        if (parsed.ec != std::errc{} || parsed.ptr != end || port == 0 || port > 65535)
        {
            LOG_ERROR << "PORT must be an integer between 1 and 65535";
            return 1;
        }
    }

    drogon::app().setFileTypes({});
    mirage::http::registerApiDocumentation(std::filesystem::absolute(argv[0]).parent_path() /
                                           "docs");
    LOG_INFO << "IAM listening on 0.0.0.0:" << port;

    drogon::app().registerHandler(
        "/health",
        [](const drogon::HttpRequestPtr &,
           std::function<void(const drogon::HttpResponsePtr &)> &&callback) {
            auto response = drogon::HttpResponse::newHttpResponse();
            response->setContentTypeCode(drogon::CT_TEXT_PLAIN);
            response->setBody("ok");
            callback(response);
        },
        {drogon::Get});

    // Configurar puerto de escucha
    drogon::app().addListener("0.0.0.0", static_cast<uint16_t>(port));

    // Iniciar el motor asíncrono
    drogon::app().run();

    return 0;
}
