#include "CollectionOperations.h"
#include <algorithm>

using namespace std;

namespace
{
    bool matchesFilter(const Game& game, const GameFilter& filter)
    {
        bool matchesGenre =
            filter.genre.empty() || game.getGenre() == filter.genre;
        bool matchesPlatform =
            filter.platform.empty() || game.getPlatform() == filter.platform;
        bool matchesStatus =
            filter.status.empty() || game.getStatus() == filter.status;
        bool matchesRating =
            game.getRating() >= filter.minimumRating &&
            game.getRating() <= filter.maximumRating;

        bool matchesInstallStatus = false;
        switch (filter.installStatus)
        {
        case 0:
            matchesInstallStatus = true;
            break;
        case 1:
            matchesInstallStatus = game.isInstalled();
            break;
        case 2:
            matchesInstallStatus = !game.isInstalled();
            break;
        }

        return matchesGenre &&
            matchesPlatform &&
            matchesStatus &&
            matchesRating &&
            matchesInstallStatus;
    }
}

vector<Game> findGamesByTitle(
    const Collection& collection,
    const string& partOfTitle)
{
    vector<Game> foundGames;
    for (const Game& game : collection.getGames())
    {
        if (game.getTitle().find(partOfTitle) != string::npos)
        {
            foundGames.push_back(game);
        }
    }

    return foundGames;
}

void sortGamesByTitle(Collection& collection)
{
    sort(
        collection.getGames().begin(),
        collection.getGames().end(),
        [](const Game& first, const Game& second)
        {
            return first.getTitle() < second.getTitle();
        });
}

vector<Game> findGamesMatchingFilter(
    const Collection& collection,
    const GameFilter& filter)
{
    vector<Game> matchingGames;
    for (const Game& game : collection.getGames())
    {
        if (matchesFilter(game, filter))
        {
            matchingGames.push_back(game);
        }
    }

    return matchingGames;
}

CollectionStatistics calculateStatistics(const Collection& collection)
{
    CollectionStatistics statistics;
    statistics.totalGames = static_cast<int>(collection.getGames().size());

    int ratedGames = 0;
    int ratingSum = 0;

    for (const Game& game : collection.getGames())
    {
        if (game.getRating() > 0)
        {
            ++ratedGames;
            ratingSum += game.getRating();
        }

        if (game.getStatus() == "Пройдено")
        {
            ++statistics.completedGames;
        }

        for (const Achievement& achievement : game.getAchievements())
        {
            if (achievement.unlocked)
            {
                ++statistics.unlockedAchievements;
            }
        }
    }

    if (ratedGames > 0)
    {
        statistics.hasRatedGames = true;
        statistics.averageRating =
            ratingSum / static_cast<double>(ratedGames);
    }

    return statistics;
}
