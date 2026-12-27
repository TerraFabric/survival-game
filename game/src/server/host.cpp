#include "host.h"
#include "shared/components.h"
#include <utility>

// The clients' numbers: 0 is the player at this computer, and the others are their peer number + 1.

Host::Host() {
    server.join(0);
    server.tick(); // so the first frame already has a world
    deliver();
}

Host::Host(int port) : Host() {
    // A few more than can play, so there is room to tell someone that the game is full.
    // For now only this computer can reach it. Change that to let others in.
    const bool onlyThisComputer = true;
    network = Network::listen(port, maxPlayers + 4, onlyThisComputer);
    network->closeReason = HostClosed;
}

void Host::update(float seconds) {
    if (network)
        for (NetworkEvent& event : network->poll()) {
            int client = event.peer + 1;
            if (event.kind == NetworkEvent::Received) server.receive(client, Message(std::move(event.data)));
            else if (event.kind == NetworkEvent::Disconnected) server.leave(client);
            else if (!server.join(client)) network->disconnect(event.peer, GameFull);
        }

    // As many ticks as fit in the time that passed: none in most frames, and sometimes two after a slow one.
    waiting += seconds;
    while (waiting >= tickSeconds) {
        server.tick();
        waiting -= tickSeconds;
    }
    deliver();
}

void Host::deliver() {
    for (Server::Letter& letter : server.takeLetters()) {
        if (letter.client == 0) forUs.push_back(Message(letter.message.data()));
        else network->send(letter.client - 1, letter.message.data(), letter.important);
    }
}

void Host::receive(const Message& message) { server.receive(0, Message(message.data())); }

std::vector<Message> Host::takeMessages() { return std::exchange(forUs, {}); }
