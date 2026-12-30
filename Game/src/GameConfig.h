#pragma once

// What the game and the server have to agree on.
inline constexpr const char* gameVersion = "0.5"; // change it when the messages change, so old games can't join
inline constexpr int gamePort = 7777;
inline constexpr float tickSeconds = 1.0f / 20; // a tick: the server updates the world this often
