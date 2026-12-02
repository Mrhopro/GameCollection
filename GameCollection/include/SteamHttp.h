#pragma once

#include <string>

namespace SteamHttp
{
    bool initialize(std::string& message);
    void cleanup();
    bool get(
        const std::string& url,
        std::string& response,
        std::string& message);
    bool post(
        const std::string& url,
        const std::string& postData,
        std::string& response,
        std::string& message);
    bool encodeValue(
        const std::string& value,
        std::string& encodedValue,
        std::string& message);
}
