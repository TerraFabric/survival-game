#include "connection.h"
#include "server/world_files.h"
#include "shared/version.h"
#include <exception>
#include <utility>

Connection::Connection(const GameOptions& options) : options(options) {
    try {
        if (options.mode == GameOptions::JoinGame) {
            network = Network::connect(options.address, options.port);
            text = "Connecting to " + options.address + "... Escape to stop";
        } else {
            const std::string file = worldFile(options.worlds, options.world);
            host = options.mode == GameOptions::HostGame ? std::make_unique<Host>(file, options.id, options.port, options.password)
                                                          : std::make_unique<Host>(file, options.id);
        }
    } catch (const std::exception& error) { // such as when the port is taken. Say it in the window
        ended = true;
        text = error.what();
    }
}

void Connection::update(float seconds) {
    if (ended) return;
    if (host) {
        try {
            host->update(seconds);
        } catch (const std::exception& error) { // such as a file of the map with a mistake
            ended = true;
            text = error.what();
        }
        return;
    }
    for (NetworkEvent& event : network->poll()) {
        if (event.kind == NetworkEvent::Connected) {
            connected = true;
            text.clear();
            Message hello(MessageKind::Hello);
            hello.putText(gameVersion());
            hello.putText(options.password);
            hello.putText(options.id);
            send(hello, true);
        } else if (event.kind == NetworkEvent::Received) {
            messages.push_back(Message(std::move(event.data)));
        } else {
            ended = true;
            if (event.reason == HostClosed) text = "The host closed the game.";
            else if (event.reason == GameFull) text = "This game is full.";
            else if (event.reason == OtherVersion) text = "The host has another version. Use the same game folder.";
            else if (event.reason == WrongPassword) text = "Wrong password.";
            else if (event.reason == AlreadyPlaying) text = "You are already in this game. For a second window, start it with --player 2.";
            else if (event.reason == BadMessage) text = "The host didn't understand this game, and ended the connection.";
            else text = connected ? "Lost the connection to the host." : "No answer from " + options.address + ".";
        }
    }
}

void Connection::send(const Message& message, bool important) {
    if (host) host->receive(message);
    else if (connected && !ended) network->send(0, message.data(), important);
}

std::vector<Message> Connection::takeMessages() { return host ? host->takeMessages() : std::exchange(messages, {}); }
