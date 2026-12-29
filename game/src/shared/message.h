#pragma once
#include "commands.h"
#include <cstring>
#include <engine/network/network.h>
#include <string>
#include <type_traits>

// What a message is about. It is the first thing in each one.
enum class MessageKind : unsigned char {
    Hello,    // to the server, first of all: version, password and ID. The version always has to stay the first
    Commands, // to the server: how the player moves
    Item,     // to the server: an ItemAction
    World,    // to a client: what is new, different or gone around him, when something changed
    Skills,   // to a client: his own profession and skills, the recipes and buildings he knows, his needs, such as hunger, and his health
    Moves,    // to a client: where the players and zombies are and what they are doing, every tick
    Task,     // to the server: a Task to start, or none to stop. Reading starts with an ItemAction
    Build,    // to the server: a BuildAction
    Say,      // to a client: a short text for the player, such as why he had to stop
    Arrived,  // to a client: he is at the thing he wanted to walk to
    Again,    // to the server: he died, and wants to start as someone new
    Profession, // to the server: a NewSurvivor, with the profession, looks and clothes he chose, and then his name
    Debug,    // to the server: a DebugAction, only from the player who runs the world
};

// Why the server ended the connection. Add new ones at the end, so older games still understand the rest.
enum Goodbye { LostConnection, HostClosed, GameFull, OtherVersion, WrongPassword, BadMessage, AlreadyPlaying };

const int maxPlayers = 8;
const size_t longestPlayerName = 16; // letters

// Who a player is, for the server only. See client/network/player_id.h.
const int playerIdLength = 32;
inline bool isPlayerId(const std::string& text) {
    return text.size() == playerIdLength && text.find_first_not_of("0123456789abcdef") == std::string::npos;
}

// A row of values, packed for the network. Take them out in the same order as they went in.
class Message {
public:
    explicit Message(MessageKind kind) { put(kind); }
    explicit Message(Bytes received) : bytes(std::move(received)) {}

    template <typename Value>
    void put(const Value& value) {
        static_assert(std::is_trivially_copyable_v<Value>); // plain data, without pointers to somewhere else
        const std::byte* start = reinterpret_cast<const std::byte*>(&value);
        bytes.insert(bytes.end(), start, start + sizeof(Value));
    }
    void putBytes(const Bytes& more, size_t from) { bytes.insert(bytes.end(), more.begin() + from, more.end()); } // what another message has after that place
    void putText(const std::string& text) {
        put(int(text.size()));
        for (char letter : text) put(letter);
    }

    void putCommand(const Command& command) {
        put(command.walk);
        put(command.run);
        put(command.vault);
        put(command.look);
        put(command.attack);
        put(command.angle);
        put(command.automatic);
        put(command.seconds);
    }

    // After the end, everything is 0 and broken() is true. What comes from a network can be anything.
    template <typename Value>
    Value get() {
        static_assert(std::is_trivially_copyable_v<Value>);
        if constexpr (std::is_same_v<Value, bool>) return get<unsigned char>() != 0; // a bool may only be 0 or 1
        Value value{};
        if (place + sizeof(Value) > bytes.size()) place = bytes.size() + 1;
        else {
            std::memcpy(static_cast<void*>(&value), bytes.data() + place, sizeof(Value));
            place += sizeof(Value);
        }
        return value;
    }
    std::string getText(int longest = 100) {
        std::string text;
        int size = get<int>();
        if (size < 0 || size > longest) place = bytes.size() + 1;
        for (; size > 0 && !broken(); --size) text += get<char>();
        return text;
    }
    Command getCommand() {
        Command command;
        command.walk = get<glm::vec2>();
        command.run = get<bool>();
        command.vault = get<bool>();
        command.look = get<bool>();
        command.attack = get<bool>();
        command.angle = get<float>();
        command.automatic = get<bool>();
        command.seconds = get<float>();
        return command;
    }
    bool broken() const { return place > bytes.size(); }
    bool isAllRead() const { return place == bytes.size(); } // and nothing was missing

    const Bytes& data() const { return bytes; }

private:
    Bytes bytes;
    size_t place = 0; // where the next get() reads
};
