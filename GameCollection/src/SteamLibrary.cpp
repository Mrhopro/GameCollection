#include "SteamClient.h"
#include "SteamHttp.h"
#include <nlohmann/json.hpp>

using namespace std;
using json = nlohmann::json;

string SteamClient::getSteamGenre(unsigned int appId)
{
    string url =
        "https://store.steampowered.com/api/appdetails?appids=" +
        to_string(appId) + "&l=uk";

    string response;
    string requestMessage;
    if (!SteamHttp::get(url, response, requestMessage))
    {
        return "";
    }

    json data = json::parse(response, nullptr, false);
    string key = to_string(appId);
    if (data.is_discarded() ||
        !data.contains(key) ||
        !data[key].value("success", false) ||
        !data[key].contains("data") ||
        !data[key]["data"].contains("genres"))
    {
        return "";
    }

    string genre;
    for (const auto& item : data[key]["data"]["genres"])
    {
        string name = item.value("description", "");
        if (!name.empty())
        {
            if (!genre.empty())
            {
                genre += ", ";
            }

            genre += name;
        }
    }

    return genre;
}

bool SteamClient::importLibrary(Collection& collection, string& message)
{
    message.clear();
    if (apiKey.empty())
    {
        message = "Для Steam Web API задайте змінну STEAM_WEB_API_KEY.";
        return false;
    }

    if (collection.getSteamId().empty())
    {
        message = "Спочатку підключіть профіль Steam.";
        return false;
    }

    string url =
        "https://api.steampowered.com/IPlayerService/GetOwnedGames/v1/?key=" +
        apiKey + "&steamid=" + collection.getSteamId() +
        "&include_appinfo=1&include_played_free_games=1";

    string response;
    if (!SteamHttp::get(url, response, message))
    {
        return false;
    }

    json data = json::parse(response, nullptr, false);
    if (data.is_discarded() ||
        !data.contains("response") ||
        !data["response"].contains("games"))
    {
        message = "Бібліотека недоступна. Перевірте приватність профілю Steam.";
        return false;
    }

    int added = 0;
    int updated = 0;
    for (const auto& steamGame : data["response"]["games"])
    {
        unsigned int appId = steamGame.value("appid", 0u);
        string name = steamGame.value("name", "Невідома гра");
        Game* existing = nullptr;

        for (Game& game : collection.getGames())
        {
            if (game.getAppId() == appId && appId != 0)
            {
                existing = &game;
                break;
            }
        }

        if (existing != nullptr)
        {
            existing->setTitle(name);
            existing->setPlatform("Steam");
            if (existing->getGenre().empty())
            {
                existing->setGenre(getSteamGenre(appId));
            }
            ++updated;
        }
        else
        {
            Game game(0, appId, name);
            game.setPlatform("Steam");
            game.setStatus("Не розпочато");
            game.setGenre(getSteamGenre(appId));
            collection.addGame(game);
            ++added;
        }
    }

    int achievementGames = 0;
    for (Game& game : collection.getGames())
    {
        if (game.getAppId() == 0)
        {
            continue;
        }

        string achievementUrl =
            "https://api.steampowered.com/ISteamUserStats/GetPlayerAchievements/v1/?key=" +
            apiKey + "&steamid=" + collection.getSteamId() +
            "&appid=" + to_string(game.getAppId());

        string achievementResponse;
        string achievementMessage;
        if (!SteamHttp::get(
            achievementUrl,
            achievementResponse,
            achievementMessage))
        {
            continue;
        }

        json achievementData = json::parse(
            achievementResponse,
            nullptr,
            false);
        if (achievementData.is_discarded() ||
            !achievementData.contains("playerstats") ||
            !achievementData["playerstats"].value("success", false) ||
            !achievementData["playerstats"].contains("achievements"))
        {
            continue;
        }

        vector<Achievement> achievements;
        for (const auto& item : achievementData["playerstats"]["achievements"])
        {
            Achievement achievement;
            achievement.name = item.value("apiname", "Досягнення");
            achievement.description = item.value("name", "");
            achievement.unlocked = item.value("achieved", 0) != 0;
            achievements.push_back(achievement);
        }

        game.setAchievements(achievements);
        ++achievementGames;
    }

    message =
        "Імпортовано ігор: " + to_string(added) +
        ", оновлено: " + to_string(updated) +
        ". Отримано досягнення для ігор: " + to_string(achievementGames) +
        ". Інші ігри могли не повернути дані або не підтримувати досягнення.";
    return true;
}
