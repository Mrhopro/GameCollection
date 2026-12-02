#pragma once
#include "Game.h"
#include <vector>
#include <string>

class Collection
{
private:
    std::vector<Game> games;
    int nextId;
    std::string steamId;
    std::string steamName;
public:
    Collection();
    std::vector<Game>& getGames();
    const std::vector<Game>& getGames() const;
    int addGame(const Game& game);
    bool deleteGame(int id);
    Game* findGame(int id);
    Game* findByTitle(const std::string& title);
    std::string getSteamId() const;
    std::string getSteamName() const;
    void setSteamProfile(const std::string& id, const std::string& name);
    int getNextId() const;
    void setNextId(int id);
};
