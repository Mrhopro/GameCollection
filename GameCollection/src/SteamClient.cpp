#include "SteamClient.h"
#include "SteamHttp.h"
#include "SteamOpenId.h"
#include <nlohmann/json.hpp>
#include <cstdlib>
#include <cctype>

using namespace std;
using json = nlohmann::json;

SteamClient::SteamClient()
{
    char* key = nullptr;
    size_t keySize = 0;

    if (_dupenv_s(&key, &keySize, "STEAM_WEB_API_KEY") == 0 && key != nullptr)
    {
        apiKey = key;
    }

    free(key);
}

string SteamClient::resolveSteamId(const string& input, string& message)
{

    string name = input;
    while (!name.empty() && isspace(static_cast<unsigned char>(name.front())))
    {
        name.erase(name.begin());
    }
    while (!name.empty() && (isspace(static_cast<unsigned char>(name.back())) || name.back() == '/'))
    {
        name.pop_back();
    } // https://steamcommunity.com/profiles/76561199231911456/

    size_t slash = name.find_last_of('/');
    if (slash != string::npos)
    {
        name = name.substr(slash + 1);
    }

    if (name.size() == 17 &&
        name.find_first_not_of("0123456789") == string::npos)
    {
        return name;
    }

    if (name.empty())
    {
        message = "Перевірте посилання або SteamID.";
        return "";
    }

    if (apiKey.empty())
    {
        message =
            "Для пошуку vanity-посилання потрібна змінна STEAM_WEB_API_KEY; "
            "введіть 64-бітний SteamID або скористайтеся OpenID.";
        return "";
    }

    string encodedName;
    if (!SteamHttp::encodeValue(name, encodedName, message))
    {
        return "";
    }

    string url =
        "https://api.steampowered.com/ISteamUser/ResolveVanityURL/v1/?key=" +
        apiKey + "&vanityurl=" + encodedName;

    string response;
    if (!SteamHttp::get(url, response, message))
    {
        return "";
    }

    json data = json::parse(response, nullptr, false);
    if (data.is_discarded() ||
        !data.contains("response") ||
        data["response"].value("success", 0) != 1)
    {
        message = "Steam не зміг визначити SteamID за введеним посиланням.";
        return "";
    }

    string steamId = data["response"].value("steamid", "");
    if (steamId.empty())
    {
        message = "Steam не повернув SteamID для цього профілю.";
        return "";
    }

    return steamId;
}

bool SteamClient::connectBySteamId(
    const string& input,
    Collection& collection,
    string& message)
{
    message.clear();
    string id = resolveSteamId(input, message);
    if (id.empty())
    {
        return false;
    }

    if (apiKey.empty())
    {
        collection.setSteamProfile(id, "");
        message =
            "SteamID збережено. Для профілю та імпорту бібліотеки "
            "потрібен STEAM_WEB_API_KEY.";
        return true;
    }

    string url =
        "https://api.steampowered.com/ISteamUser/GetPlayerSummaries/v2/?key=" +
        apiKey + "&steamids=" + id;

    string response;
    if (!SteamHttp::get(url, response, message))
    {
        return false;
    }

	json data = json::parse(response, nullptr, false); // = { "response": { "players": [ { "steamid": "76561198000000000", "personaname": "ExampleUser" } ] } } 
    if (data.is_discarded() ||
        !data.contains("response") ||
        !data["response"].contains("players") ||
        !data["response"]["players"].is_array() ||
        data["response"]["players"].empty())
    {
        message = "Профіль Steam недоступний або не знайдений.";
        return false;
    }

    string name = data["response"]["players"][0].value(
        "personaname",
        "Steam користувач");
    collection.setSteamProfile(id, name);
    return true;
}

bool SteamClient::connectWithOpenId(
    const string& callbackQuery,
    const string& expectedCallbackUrl,
    Collection& collection,
    string& message)
{
    message.clear();
    string steamId;
    string postData;

    if (!SteamOpenId::parseResponse(
            callbackQuery,
            expectedCallbackUrl,
            steamId,
            postData,
            message))
    {
        return false;
    }

    if (!SteamOpenId::verifyResponse(postData, message))
    {
        return false;
    }

    collection.setSteamProfile(steamId, "");
    if (apiKey.empty())
    {
        message =
            "Вхід OpenID підтверджено. Для отримання назви профілю "
            "та імпорту потрібен STEAM_WEB_API_KEY.";
        return true;
    }

    return connectBySteamId(steamId, collection, message);
}
