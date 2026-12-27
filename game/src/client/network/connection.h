#pragma once
#include "server/host.h"
#include <memory>
#include <string>
#include <vector>

// How the game was started.
struct GameOptions {
    enum Mode { Alone, HostGame, JoinGame } mode = Alone;
    std::string worlds;   // the folder with our own worlds, see world_files.h
    std::string world;    // the name of the one to play, for the first two. If there is none with this name, a new one begins
    std::string id;       // who the player is, see player_id.h
    std::string name;     // of the player. Empty gets him a number
    std::string address;  // of the host, only to join
    std::string password; // empty if the host doesn't want one
    int port = 7777;
};

// The way to the server, which runs in this game or on another computer. The rest of the client can't tell which.
class Connection {
public:
    explicit Connection(const GameOptions& options);
    void update(float seconds); // also runs the server, if it is ours

    void send(const Message& message, bool important);
    std::vector<Message> takeMessages();
    const std::string& status() const { return text; } // why we can't play right now, or empty
    bool hasEnded() const { return ended; }            // the status says why

private:
    std::unique_ptr<Host> host;       // one of these two
    std::unique_ptr<Network> network;
    GameOptions options;
    bool connected = false, ended = false;
    std::vector<Message> messages;
    std::string text;
};
