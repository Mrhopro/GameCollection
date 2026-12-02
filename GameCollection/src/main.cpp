#include <windows.h>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "BinaryStorage.h"
#include "Collection.h"
#include "CollectionOperations.h"
#include "SteamClient.h"
#include "SteamHttp.h"
#include "SteamOpenId.h"
#include "SteamOpenIdLocal.h"

using namespace std;

static string formatGame(const Game& game)
{
    ostringstream output;
    output << "\nID: " << game.getId()
        << " | Назва: " << game.getTitle()
        << " | Жанр: " << game.getGenre()
        << " | Платформа: " << game.getPlatform()
        << " | Статус: " << game.getStatus()
        << " | Оцінка: " << game.getRating() << "/10";

    if (game.getAppId() != 0)
    {
        output << " | Steam AppID: " << game.getAppId();
    }

    output << "\nДосягнень: " << game.getAchievements().size() << "\n";
    output << "Встановлення: "
        << (game.isInstalled() ? "встановлено" : "не встановлено")
        << "\n";

    return output.str();
}

static string readLine(const string& prompt)
{
    cout << prompt;

    string value;
    if (!getline(cin, value))
    {
        throw runtime_error("Введення завершено.");
    }
    return value;
}

static int readNumber(const string& prompt, int minimum, int maximum)
{
    while (true)
    {
        string input = readLine(prompt);
        istringstream inputStream(input);
        int value = 0;
        char extraCharacter = '\0';

        if (inputStream >> value &&
            !(inputStream >> extraCharacter) &&
            value >= minimum &&
            value <= maximum)
        {
            return value;
        }

        cout << "Введіть ціле число від " << minimum << " до " << maximum << ".\n";
    }
}

static void addGame(Collection& collection)
{
    string title = readLine("Назва гри: ");
    if (title.empty())
    {
        cout << "Назва не може бути порожньою.\n";
        return;
    }

    Game game(0, 0, title);
    game.setGenre(readLine("Жанр: "));
    game.setPlatform(readLine("Платформа: "));
    game.setStatus(readLine("Статус проходження: "));
    game.setRating(readNumber("Оцінка (0-10): ", 0, 10));

    int id = collection.addGame(game);
    cout << "Гру додано з ID " << id << ".\n";
}

static void showGames(const Collection& collection)
{
    if (collection.getGames().empty())
    {
        cout << "Колекція порожня.\n";
        return;
    }

    for (const Game& game : collection.getGames())
    {
        cout << formatGame(game);
    }
}

static void searchGame(const Collection& collection)
{
    string partOfTitle = readLine("Частина назви: ");
    vector<Game> foundGames = findGamesByTitle(collection, partOfTitle);
    if (foundGames.empty())
    {
        cout << "Ігор не знайдено.\n";
        return;
    }

    for (const Game& game : foundGames)
    {
        cout << formatGame(game);
    }
}

static void editGame(Collection& collection)
{
    int id = readNumber("ID гри: ", 1, 1000000000);
    Game* game = collection.findGame(id);
    if (game == nullptr)
    {
        cout << "Гру не знайдено.\n";
        return;
    }

    string value = readLine("Нова назва (Enter — залишити): ");
    if (!value.empty())
    {
        game->setTitle(value);
    }

    value = readLine("Новий жанр (Enter — залишити): ");
    if (!value.empty())
    {
        game->setGenre(value);
    }

    value = readLine("Нова платформа (Enter — залишити): ");
    if (!value.empty())
    {
        game->setPlatform(value);
    }

    value = readLine("Новий статус (Enter — залишити): ");
    if (!value.empty())
    {
        game->setStatus(value);
    }

    value = readLine("Нова оцінка 0-10 (Enter — залишити): ");
    if (!value.empty())
    {
        istringstream inputStream(value);
        int rating = 0;
        char extraCharacter = '\0';

        if (inputStream >> rating &&
            !(inputStream >> extraCharacter) &&
            rating >= 0 &&
            rating <= 10)
        {
            game->setRating(rating);
        }
        else
        {
            cout << "Оцінка має бути цілим числом від 0 до 10. Стару оцінку залишено.\n";
        }
    }

    cout << "Дані оновлено.\n";
}

static void deleteGame(Collection& collection)
{
    int id = readNumber("ID гри для видалення: ", 1, 1000000000);
    if (collection.deleteGame(id))
    {
        cout << "Гру видалено.\n";
    }
    else
    {
        cout << "Гру не знайдено.\n";
    }
}

static void sortGames(Collection& collection)
{
    sortGamesByTitle(collection);
    cout << "Колекцію відсортовано за назвою.\n";
}

static void filterGames(const Collection& collection)
{
    GameFilter filter;
    filter.genre = readLine("Жанр для фільтра: ");
    filter.platform = readLine("Платформа для фільтра: ");
    filter.status = readLine("Статус для фільтра: ");

    filter.minimumRating = readNumber("Мінімальна оцінка (0-10): ", 0, 10);
    filter.maximumRating = readNumber(
        "Максимальна оцінка (0-10): ",
        filter.minimumRating,
        10);
    filter.installStatus = readNumber(
        "Встановлення: 0 — будь-яке, 1 — встановлено, 2 — не встановлено: ",
        0,
        2);

    vector<Game> matchingGames = findGamesMatchingFilter(collection, filter);
    if (matchingGames.empty())
    {
        cout << "За фільтром ігор немає.\n";
        return;
    }

    for (const Game& game : matchingGames)
    {
        cout << formatGame(game);
    }
}

static void launchGame(Collection& collection, SteamClient& steam)
{
    int id = readNumber("ID встановленої гри: ", 1, 1000000000);
    Game* game = collection.findGame(id);
    if (game == nullptr)
    {
        cout << "Гру не знайдено.\n";
        return;
    }

    string message;
    if (steam.launchInstalledGame(*game, message))
    {
        cout << "Команду запуску передано Steam.\n";
    }
    else
    {
        cout << message << "\n";
    }
}

static void showStatistics(const Collection& collection)
{
    CollectionStatistics statistics = calculateStatistics(collection);
    cout << "Ігор: " << statistics.totalGames
        << ", пройдено: " << statistics.completedGames
        << ", розблоковано досягнень: " << statistics.unlockedAchievements;

    if (statistics.hasRatedGames)
    {
        cout << ", середня оцінка: " << statistics.averageRating;
    }

    cout << "\n";
}

static void connectSteamById(SteamClient& steam, Collection& collection)
{
    string input = readLine("Введіть 64-бітний SteamID або посилання на профіль: ");
    string message;
    if (!steam.connectBySteamId(input, collection, message))
    {
        cout << message << "\n";
        return;
    }

    cout << "Профіль SteamID підключено: " << collection.getSteamId();
    if (!collection.getSteamName().empty())
    {
        cout << " (" << collection.getSteamName() << ")";
    }

    if (!message.empty())
    {
        cout << "\n" << message << "\n";
    }
}

static void connectSteamWithOpenId(SteamClient& steam, Collection& collection)
{
    string message;
    string loginUrl;
    if (!SteamOpenId::createLoginUrl(
        SteamOpenIdLocal::getCallbackUrl(),
        loginUrl,
        message))
    {
        cout << message << "\n";
        return;
    }

    cout << "Підтвердіть вхід Steam у браузері. Очікується відповідь...\n";
    string callbackQuery;
    if (!SteamOpenIdLocal::openBrowserAndWait(loginUrl, callbackQuery, message))
    {
        cout << message << "\n";
        return;
    }

    if (!steam.connectWithOpenId(
            callbackQuery,
            SteamOpenIdLocal::getCallbackUrl(),
            collection,
            message))
    {
        cout << message << "\n";
        return;
    }

    cout << "Профіль Steam підключено: " << collection.getSteamId() << "\n";
    if (!message.empty())
    {
        cout << message << "\n";
    }
}

static void importSteamLibrary(SteamClient& steam, Collection& collection)
{
    string message;
    steam.importLibrary(collection, message);
    cout << message << "\n";
}

static void scanSteamLibraries(SteamClient& steam, Collection& collection)
{
    string message;
    int count = steam.scanInstalledGames(collection, message);
    cout << message << "\n";

    if (count >= 0)
    {
        cout << "Записи колекції оновлено.\n";
    }
}

static void showMenu()
{
    cout << "\n=== ОБЛІК КОЛЕКЦІЇ ВІДЕОІГОР ===\n"
        << "1. Додати гру вручну\n"
        << "2. Показати всі ігри\n"
        << "3. Пошук\n"
        << "4. Редагувати гру\n"
        << "5. Видалити гру\n"
        << "6. Сортувати за назвою\n"
        << "7. Фільтр\n"
        << "8. Статистика\n"
        << "9. Підключити Steam за ID/посиланням\n"
        << "10. Вхід Steam OpenID\n"
        << "11. Імпортувати бібліотеку\n"
        << "12. Перевірити встановлені ігри на комп'ютері\n"
        << "13. Запустити встановлену гру\n"
        << "14. Зберегти\n"
        << "0. Вихід\n";
}

static bool saveCollection(const filesystem::path& fileName, const Collection& collection)
{
    if (BinaryStorage::save(fileName, collection))
    {
        cout << "Дані збережено у бінарний файл.\n";
        return true;
    }

    cout << "Помилка запису файла.\n";
    return false;
}

int main()
{
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    string networkMessage;
    if (!SteamHttp::initialize(networkMessage))
    {
        cout << networkMessage << "\n";
        return 1;
    }

    Collection collection;
    wchar_t executablePath[MAX_PATH] = {};
    DWORD pathLength = GetModuleFileNameW(nullptr, executablePath, MAX_PATH);
    if (pathLength == 0 || pathLength >= MAX_PATH)
    {
        cout << "Не вдалося визначити папку програми.\n";
        SteamHttp::cleanup();
        return 1;
    }

    filesystem::path dataFile = filesystem::path(executablePath).parent_path() /
        L"data" / L"collection.dat";
    error_code directoryError;
    filesystem::create_directories(dataFile.parent_path(), directoryError);
    if (directoryError)
    {
        cout << "Не вдалося створити папку для бінарних даних.\n";
        SteamHttp::cleanup();
        return 1;
    }

    error_code fileError;
    bool dataFileExists = filesystem::exists(dataFile, fileError);
    if (fileError || (dataFileExists && !BinaryStorage::load(dataFile, collection)))
    {
        cout << "Не вдалося прочитати файл даних. Колекцію не змінено; "
            << "перевірте файл " << dataFile.string() << ".\n";
        SteamHttp::cleanup();
        return 1;
    }

    SteamClient steam;
    bool running = true;

    try
    {
        while (running)
        {
            showMenu();
            int choice = readNumber("Ваш вибір: ", 0, 14);

            switch (choice)
            {
            case 1:
                addGame(collection);
                break;
            case 2:
                showGames(collection);
                break;
            case 3:
                searchGame(collection);
                break;
            case 4:
                editGame(collection);
                break;
            case 5:
                deleteGame(collection);
                break;
            case 6:
                sortGames(collection);
                break;
            case 7:
                filterGames(collection);
                break;
            case 8:
                showStatistics(collection);
                break;
            case 9:
                connectSteamById(steam, collection);
                break;
            case 10:
                connectSteamWithOpenId(steam, collection);
                break;
            case 11:
                importSteamLibrary(steam, collection);
                break;
            case 12:
                scanSteamLibraries(steam, collection);
                break;
            case 13:
                launchGame(collection, steam);
                break;
            case 14:
                saveCollection(dataFile, collection);
                break;
            case 0:
                saveCollection(dataFile, collection);
                running = false;
                break;
            }
        }
    }
    catch (const runtime_error& error)
    {
        cout << "\n" << error.what() << " Зберігаю колекцію.\n";
        if (!BinaryStorage::save(dataFile, collection))
        {
            cout << "Не вдалося зберегти колекцію.\n";
        }
    }

    SteamHttp::cleanup();
    return 0;
}
