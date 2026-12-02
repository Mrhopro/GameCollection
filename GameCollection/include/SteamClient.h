#pragma once

#include "Collection.h"
#include <string>

class SteamClient
{
private:
    std::string apiKey;
    std::string resolveSteamId(
        const std::string& input,
        std::string& message);
    std::string getSteamGenre(unsigned int appId);

public:
    SteamClient();

    bool connectBySteamId(
        const std::string& input,
        Collection& collection,
        std::string& message);
    bool connectWithOpenId(
        const std::string& callbackQuery,
        const std::string& expectedCallbackUrl,
        Collection& collection,
        std::string& message);
    bool importLibrary(Collection& collection, std::string& message);
    int scanInstalledGames(Collection& collection, std::string& message);
    bool launchInstalledGame(const Game& game, std::string& message);
};
