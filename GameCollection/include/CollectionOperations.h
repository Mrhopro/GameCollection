#pragma once

#include "Collection.h"
#include <string>
#include <vector>

struct GameFilter
{
    std::string genre;
    std::string platform;
    std::string status;
    int minimumRating = 0;
    int maximumRating = 10;
    int installStatus = 0;
};

struct CollectionStatistics
{
    int totalGames = 0;
    int completedGames = 0;
    int unlockedAchievements = 0;
    bool hasRatedGames = false;
    double averageRating = 0.0;
};

std::vector<Game> findGamesByTitle(
    const Collection& collection,
    const std::string& partOfTitle);

void sortGamesByTitle(Collection& collection);

std::vector<Game> findGamesMatchingFilter(
    const Collection& collection,
    const GameFilter& filter);

CollectionStatistics calculateStatistics(const Collection& collection);
