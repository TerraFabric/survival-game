#include "connection.h"
#include <exception>
#include <utility>

Connection::Connection(const GameOptions& options) : address(options.address) {
    try {
        if (options.mode == GameOptions::JoinGame) {
            network = Network::connect(address, options.port);
            text = "Connecting to " + address + "...";
        } else {
            host = options.mode == GameOptions::HostGame ? std::make_unique<Host>(options.port) : std::make_unique<Host>();
        }
    } catch (const std::exception& error) { // such as when the port is taken. Say it in the window
        ended = true;
        text = error.what();
    }
}

void Connection::update(float seconds) {
    if (host) {
        host->update(seconds);
        return;
    }
    if (ended) return;
    for (NetworkEvent& event : network->poll()) {
        if (event.kind == NetworkEvent::Connected) {
            connected = true;
            text.clear();
        } else if (event.kind == NetworkEvent::Received) {
            messages.push_back(Message(std::move(event.data)));
        } else {
            ended = true;
            if (event.reason == HostClosed) text = "The host closed the game.";
            else if (event.reason == GameFull) text = "This game is full.";
            else text = connected ? "Lost the connection to the host." : "No answer from " + address + ". Is someone hosting?";
        }
    }
}

void Connection::send(const Message& message, bool important) {
    if (host) host->receive(message);
    else if (connected && !ended) network->send(0, message.data(), important);
}

std::vector<Message> Connection::takeMessages() { return host ? host->takeMessages() : std::exchange(messages, {}); }
