#include "GameFormatting.h"
#include <sstream>

using namespace std;

string formatGame(const Game& game)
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
