#include "player_id.h"
#include "shared/message.h"
#include <engine/files.h>
#include <random>

std::string playerId(int number) {
    std::string path = userPath("player" + std::to_string(number) + ".id");
    if (fileExists(path))
        if (std::string id = readFile(path); isPlayerId(id)) return id;

    std::random_device random; // real randomness from Windows, which nobody can guess
    std::string id;
    for (int i = 0; i < playerIdLength; ++i) id += "0123456789abcdef"[random() % 16];
    writeFile(path, id);
    return id;
}
