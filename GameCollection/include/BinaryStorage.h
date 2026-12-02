#pragma once
#include "Collection.h"
#include <filesystem>
#include <string>

class BinaryStorage
{
public:
    static bool save(const std::filesystem::path& fileName, const Collection& collection);
    static bool load(const std::filesystem::path& fileName, Collection& collection);
};
