#pragma once

#include <string>

namespace SteamOpenIdLocal
{
    std::string getCallbackUrl();
    bool openBrowserAndWait(
        const std::string& loginUrl,
        std::string& callbackQuery,
        std::string& message);
}
