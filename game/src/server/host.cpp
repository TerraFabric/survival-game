#include "host.h"
#include "shared/components.h"
#include "shared/version.h"
#include <engine/files.h>
#include <exception>
#include <stdexcept>
#include <utility>

// The clients' numbers: 0 is the player at this computer, and the others are their peer number + 1.

static Server open(const std::string& file) {
    if (!fileExists(file)) return Server();
    try {
        return Server(readFile(file));
    } catch (const std::exception& error) {
        throw std::runtime_error(std::string("Can't open the saved world: ") + error.what());
    }
}

// As it was. The list of worlds doesn't show it, because of how its name ends.
static void keepCopy(const std::string& file) {
    std::string copy = file + ".old";
    for (int i = 2; fileExists(copy); ++i) copy = file + ".old" + std::to_string(i);
    writeFile(copy, readFile(file));
}

Host::Host(const std::string& file, const std::string& id, const std::string& name) : file(file), server(open(file)) {
    if (!server.isComplete()) keepCopy(file); // before we save it without what was left out
    server.join(0, id, name);
    server.tick(); // so the first frame already has a world
    deliver();
    if (!fileExists(file)) save(); // a new world is in the list from the beginning
}

Host::Host(const std::string& file, const std::string& id, const std::string& name, int port, const std::string& password) : Host(file, id, name) {
    this->password = password;
    // More than can play, so there is room to tell someone that the game is full.
    network = Network::listen(port, 4 * maxPlayers);
    network->closeReason = HostClosed;
}

Host::~Host() {
    try {
        save();
    } catch (const std::exception& error) {
        showError(std::string("The world could not be saved. ") + error.what());
    }
}

// First next to the old one, and then in its place. So when the computer stops in the middle of it, one of them is still good.
void Host::save() {
    sinceSave = 0;
    writeFile(file + ".new", server.save());
    moveFile(file + ".new", file);
}

void Host::update(float seconds) {
    sinceSave += seconds;
    if (sinceSave > 120) { // so a crash costs two minutes at most
        try {
            save();
        } catch (const std::exception& error) {
            Message message(MessageKind::Say);
            message.putText(std::string("The world could not be saved. ") + error.what());
            forUs.push_back(message);
        }
    }
    if (network) {
        for (NetworkEvent& event : network->poll()) handle(event);
        for (auto stranger = strangers.begin(); stranger != strangers.end();) {
            auto [peer, waited] = *stranger;
            stranger->second += seconds;
            ++stranger; // first, because sendAway erases him
            if (waited > 5) sendAway(peer, BadMessage); // he never said hello
        }
    }

    // As many ticks as fit in the time that passed: none in most frames, and sometimes two after a slow one.
    waiting += seconds;
    while (waiting >= tickSeconds) {
        server.tick();
        waiting -= tickSeconds;
    }
    deliver();
}

void Host::handle(NetworkEvent& event) {
    if (event.kind == NetworkEvent::Connected) {
        strangers[event.peer] = 0;
    } else if (event.kind == NetworkEvent::Disconnected) {
        strangers.erase(event.peer);
        server.leave(event.peer + 1);
    } else if (strangers.contains(event.peer)) {
        letIn(event.peer, Message(std::move(event.data)));
    } else if (!server.receive(event.peer + 1, Message(std::move(event.data)))) {
        sendAway(event.peer, BadMessage);
    }
}

// The version comes first, because another version can have changed everything after it.
void Host::letIn(int peer, Message hello) {
    if (hello.get<MessageKind>() != MessageKind::Hello) return sendAway(peer, BadMessage);
    if (hello.getText() != gameVersion()) return sendAway(peer, OtherVersion);
    std::string name = hello.getText(), word = hello.getText(), id = hello.getText();
    if (!hello.isAllRead() || !isPlayerId(id)) return sendAway(peer, BadMessage);
    if (!password.empty() && word != password) return sendAway(peer, WrongPassword);

    // After a lost connection, his old one can seem to be there for up to 30 seconds. Don't let him wait for that.
    std::optional<int> old = server.clientOf(id);
    if (old && *old != 0 && server.silence(*old) > 2) sendAway(*old - 1, AlreadyPlaying);
    if (std::optional<Goodbye> problem = server.join(peer + 1, id, name)) return sendAway(peer, *problem);
    strangers.erase(peer);
}

void Host::sendAway(int peer, Goodbye reason) {
    strangers.erase(peer);
    server.leave(peer + 1);
    network->disconnect(peer, reason);
}

void Host::deliver() {
    for (Server::Letter& letter : server.takeLetters()) {
        if (letter.client == 0) forUs.push_back(Message(letter.message.data()));
        else network->send(letter.client - 1, letter.message.data(), letter.important);
    }
}

void Host::receive(const Message& message) { server.receive(0, Message(message.data())); }

std::vector<Message> Host::takeMessages() { return std::exchange(forUs, {}); }
