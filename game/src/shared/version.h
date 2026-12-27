#pragma once

#include <string>

// A code that is the same for games that can play together. It is made from the source code, by cmake/version.cmake
// with every build, and from the data files when the game starts.
const std::string& gameVersion();
