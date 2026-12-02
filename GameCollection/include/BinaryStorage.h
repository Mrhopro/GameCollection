#pragma once
#include "Collection.h"
#include <string>

class BinaryStorage
{
public:
    static bool save(const std::string& fileName, const Collection& collection);
    static bool load(const std::string& fileName, Collection& collection);
};
