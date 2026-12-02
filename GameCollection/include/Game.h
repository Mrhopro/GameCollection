#pragma once
#include <string>
#include <vector>

struct Achievement
{
    std::string name;
    std::string description;
    bool unlocked = false;
};

class Game
{
private:
    int id;
    unsigned int appId;
    std::string title;
    std::string genre;
    std::string platform;
    std::string status;
    int rating;
    bool installed;
    std::vector<Achievement> achievements;

public:
    Game();
    Game(int gameId, unsigned int steamAppId, const std::string& gameTitle);
    int getId() const;
    unsigned int getAppId() const;
    std::string getTitle() const;
    std::string getGenre() const;
    std::string getPlatform() const;
    std::string getStatus() const;
    int getRating() const;
    bool isInstalled() const;
    std::vector<Achievement> getAchievements() const;
    void setTitle(const std::string& value);
    void setGenre(const std::string& value);
    void setPlatform(const std::string& value);
    void setStatus(const std::string& value);
    void setRating(int value);
    void setInstalled(bool value);
    void setAchievements(const std::vector<Achievement>& value);
};
