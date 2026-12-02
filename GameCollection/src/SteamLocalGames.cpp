#include "SteamClient.h"
#include <windows.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <set>
#include <system_error>
#include <string>
#include <vector>

#pragma comment(lib, "Advapi32.lib")
#pragma comment(lib, "Shell32.lib")

using namespace std;

namespace
{
    void addLibraryIfNew(
        vector<filesystem::path>& libraries,
        const filesystem::path& candidate)
    {
        for (const filesystem::path& existing : libraries)
        {
            error_code error;
            if (filesystem::equivalent(existing, candidate, error) && !error)
            {
                return;
            }

            if (existing.lexically_normal() == candidate.lexically_normal())
            {
                return;
            }
        }

        libraries.push_back(candidate);
    }

    vector<string> readQuotedValues(const string& line)
    {
        vector<string> values;
        size_t position = 0;

        while (position < line.size())
        {
            size_t start = line.find('"', position);
            if (start == string::npos)
            {
                break;
            }

            size_t end = start + 1;
            string value;
            while (end < line.size())
            {
                if (line[end] == '\\' && end + 1 < line.size() &&
                    (line[end + 1] == '\\' || line[end + 1] == '"'))
                {
                    value += line[end + 1];
                    end += 2;
                }
                else if (line[end] == '"')
                {
                    break;
                }
                else
                {
                    value += line[end];
                    ++end;
                }
            }

            if (end == line.size())
            {
                break;
            }

            values.push_back(value);
            position = end + 1;
        }

        return values;
    }

    unsigned int readUnsignedNumber(const string& value)
    {
        try
        {
            return static_cast<unsigned int>(stoul(value));
        }
        catch (...)
        {
            return 0;
        }
    }

    void readManifestField(
        const string& line,
        unsigned int& appId,
        unsigned int& stateFlags,
        string& name,
        string& installDir)
    {
        vector<string> values = readQuotedValues(line);
        if (values.size() < 2 || values[0].empty())
        {
            return;
        }

        switch (values[0][0])
        {
        case 'a':
            if (values[0] == "appid")
            {
                appId = readUnsignedNumber(values[1]);
            }
            break;
        case 'n':
            if (values[0] == "name")
            {
                name = values[1];
            }
            break;
        case 'i':
            if (values[0] == "installdir")
            {
                installDir = values[1];
            }
            break;
        case 'S':
            if (values[0] == "StateFlags")
            {
                stateFlags = readUnsignedNumber(values[1]);
            }
            break;
        }
    }
}

int SteamClient::scanInstalledGames(
    Collection& collection,
    string& message)
{
    message.clear();
    vector<filesystem::path> libraries;

    char steamPath[MAX_PATH] = {};
    DWORD pathSize = sizeof(steamPath);
    if (RegGetValueA(
            HKEY_CURRENT_USER,
            "Software\\Valve\\Steam",
            "SteamPath",
            RRF_RT_REG_SZ,
            nullptr,
            steamPath,
            &pathSize) == ERROR_SUCCESS)
    {
        addLibraryIfNew(libraries, filesystem::u8path(steamPath));
    }

    if (libraries.empty())
    {
        char programFiles[MAX_PATH] = {};
        DWORD length = GetEnvironmentVariableA(
            "ProgramFiles(x86)",
            programFiles,
            MAX_PATH);

        if (length > 0 && length < MAX_PATH)
        {
            string defaultPath = string(programFiles) + "\\Steam";
            if (filesystem::exists(filesystem::u8path(defaultPath)))
            {
                addLibraryIfNew(libraries, filesystem::u8path(defaultPath));
            }
        }
    }

    if (libraries.empty())
    {
        message = "Не знайдено шлях до Steam у реєстрі Windows.";
        return -1;
    }

    filesystem::path foldersFile = libraries[0] / "steamapps" / "libraryfolders.vdf";
    ifstream folders(foldersFile);
    if (folders)
    {
        string line;
        while (getline(folders, line))
        {
            vector<string> values = readQuotedValues(line);
            if (values.size() < 2)
            {
                continue;
            }

            if (values[0] == "path" ||
                (!values[0].empty() &&
                    values[0].find_first_not_of("0123456789") == string::npos))
            {
                if (values[1].find(":\\") != string::npos ||
                    values[1].find("\\\\") == 0)
                {
                    addLibraryIfNew(libraries, filesystem::u8path(values[1]));
                }
            }
        }
    }

    struct LocalGameInfo
    {
        unsigned int appId;
        string name;
    };

    vector<LocalGameInfo> installedGames;
    bool libraryFound = false;

    try
    {
        set<unsigned int> foundAppIds;
        for (const filesystem::path& library : libraries)
        {
            filesystem::path steamApps = library / "steamapps";
            if (!filesystem::exists(steamApps))
            {
                continue;
            }

            libraryFound = true;
            for (const auto& entry : filesystem::directory_iterator(steamApps))
            {
                string fileName = entry.path().filename().string();
                if (fileName.find("appmanifest_") != 0 ||
                    entry.path().extension() != ".acf")
                {
                    continue;
                }

                ifstream manifest(entry.path());
                if (!manifest)
                {
                    continue;
                }

                string line;
                string name;
                string installDir;
                unsigned int appId = 0;
                unsigned int stateFlags = 0;

                while (getline(manifest, line))
                {
                    readManifestField(line, appId, stateFlags, name, installDir);
                }

                if (appId == 0 || (stateFlags & 4) == 0 || installDir.empty())
                {
                    continue;
                }

                filesystem::path installedPath =
                    steamApps / "common" / filesystem::u8path(installDir);
                if (!filesystem::exists(installedPath))
                {
                    continue;
                }

                if (foundAppIds.insert(appId).second)
                {
                    installedGames.push_back({ appId, name });
                }
            }
        }
    }
    catch (const filesystem::filesystem_error&)
    {
        message = "Помилка під час читання папок Steam.";
        return -1;
    }

    if (!libraryFound)
    {
        message = "Не вдалося знайти папки steamapps у бібліотеках Steam.";
        return -1;
    }

    for (Game& game : collection.getGames())
    {
        if (game.getAppId() != 0)
        {
            game.setInstalled(false);
        }
    }

    for (const LocalGameInfo& localGame : installedGames)
    {
        Game* game = nullptr;

        for (Game& item : collection.getGames())
        {
            if (item.getAppId() == localGame.appId)
            {
                game = &item;
                break;
            }
        }

        if (game != nullptr)
        {
            game->setPlatform("Steam");
            game->setInstalled(true);
            if (!localGame.name.empty())
            {
                game->setTitle(localGame.name);
            }
        }
        else
        {
            string title = localGame.name.empty()
                ? "Невідома гра"
                : localGame.name;
            Game newGame(0, localGame.appId, title);
            newGame.setPlatform("Steam");
            newGame.setStatus("Не розпочато");
            newGame.setInstalled(true);
            collection.addGame(newGame);
        }
    }

    message = "Знайдено встановлених ігор Steam: " +
        to_string(installedGames.size()) + ".";
    return static_cast<int>(installedGames.size());
}

bool SteamClient::launchInstalledGame(const Game& game, string& message)
{
    message.clear();
    if (!game.isInstalled() || game.getAppId() == 0)
    {
        message =
            "Цю гру не позначено як встановлену. Спочатку перевірте бібліотеку Steam.";
        return false;
    }

    string command = "steam://run/" + to_string(game.getAppId());
    if (reinterpret_cast<INT_PTR>(ShellExecuteA(
            nullptr,
            "open",
            command.c_str(),
            nullptr,
            nullptr,
            SW_SHOWNORMAL)) <= 32)
    {
        message = "Не вдалося відкрити Steam для запуску гри.";
        return false;
    }

    return true;
}
