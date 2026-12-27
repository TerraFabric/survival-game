#pragma once
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

struct _ENetHost; // private to the engine
struct _ENetPeer;

using Bytes = std::vector<std::byte>;

struct NetworkEvent {
    enum Kind { Connected, Disconnected, Received } kind;
    int peer;       // who, a number from 0. A client only knows 0, the host
    Bytes data;     // what we received
    int reason = 0; // why the other side disconnected us. 0 if the connection was lost
};

// Sends messages to other computers, over UDP with the ENet library.
class Network {
public:
    // Waits for others to connect. With onlyThisComputer, nobody can reach it from outside.
    static std::unique_ptr<Network> listen(int port, int maxPeers, bool onlyThisComputer);
    // Starts to connect. Sooner or later, poll() says Connected or Disconnected.
    static std::unique_ptr<Network> connect(const std::string& address, int port);
    ~Network(); // tells the others that we leave, with closeReason
    Network(const Network&) = delete;
    Network& operator=(const Network&) = delete;

    std::vector<NetworkEvent> poll(); // what happened since the last time, call it every frame
    // An important message always arrives, and in order, but later if it has to be sent again.
    // Others can get lost. Use that for what is soon out of date anyway.
    void send(int peer, const Bytes& data, bool important);
    void disconnect(int peer, int reason);

    int closeReason = 0;

private:
    Network() = default;
    _ENetHost* host = nullptr;
};
