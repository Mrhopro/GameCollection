#pragma once

#include <string>

namespace SteamOpenId
{
    bool createLoginUrl(
        const std::string& callbackUrl,
        std::string& loginUrl,
        std::string& message);
    bool parseResponse(
        const std::string& query,
        const std::string& expectedCallbackUrl,
        std::string& steamId,
        std::string& postData,
        std::string& message);
    bool verifyResponse(
        const std::string& postData,
        std::string& message);
}
