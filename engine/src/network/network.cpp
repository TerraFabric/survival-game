#include "engine/network/network.h"
#define NOMINMAX
#include <enet/enet.h>
#include <stdexcept>

// ENet calls every program that sends or receives a host, and the ones on the other side peers.

static const int channels = 2; // the important messages don't have to wait for the others

static void startLibrary() {
    static bool started = enet_initialize() == 0;
    if (!started) throw std::runtime_error("Could not start the network");
}

std::unique_ptr<Network> Network::listen(int port, int maxPeers) {
    startLibrary();
    ENetAddress address;
    address.host = ENET_HOST_ANY;
    address.port = enet_uint16(port);

    std::unique_ptr<Network> network(new Network);
    network->host = enet_host_create(&address, maxPeers, channels, 0, 0); // the zeros are no speed limit
    if (!network->host) throw std::runtime_error("Could not host on port " + std::to_string(port) + ". Is another game already hosting?");
    // Don't let anyone fill our memory. ENet allows 32 MB by itself.
    // The first limit is also for what we send, so the message with the whole world has to fit.
    network->host->maximumPacketSize = 1024 * 1024;
    network->host->maximumWaitingData = 1024 * 1024;
    return network;
}

std::unique_ptr<Network> Network::connect(const std::string& name, int port) {
    startLibrary();
    ENetAddress address;
    if (enet_address_set_host(&address, name.c_str()) != 0) throw std::runtime_error("Could not find the address " + name);
    address.port = enet_uint16(port);

    std::unique_ptr<Network> network(new Network);
    network->host = enet_host_create(nullptr, 1, channels, 0, 0);
    ENetPeer* peer = network->host ? enet_host_connect(network->host, &address, channels, 0) : nullptr;
    if (!peer) throw std::runtime_error("Could not start a connection");
    enet_peer_timeout(peer, 0, 3000, 5000); // give up after about 5 seconds without an answer
    return network;
}

Network::~Network() {
    if (!host) return;
    for (size_t i = 0; i < host->peerCount; ++i) enet_peer_disconnect_now(&host->peers[i], closeReason);
    enet_host_destroy(host);
}

std::vector<NetworkEvent> Network::poll() {
    std::vector<NetworkEvent> events;
    ENetEvent event;
    while (enet_host_service(host, &event, 0) > 0) { // also sends what is waiting
        int peer = int(event.peer - host->peers);
        if (event.type == ENET_EVENT_TYPE_CONNECT) {
            enet_peer_timeout(event.peer, 0, 0, 0); // back to normal: up to 30 seconds, for a computer that is busy
            // Without this, ENet throws away unimportant messages by itself when the connection seems slow.
            enet_peer_throttle_configure(event.peer, ENET_PEER_PACKET_THROTTLE_INTERVAL, ENET_PEER_PACKET_THROTTLE_SCALE, 0);
            events.push_back({NetworkEvent::Connected, peer});
        } else if (event.type == ENET_EVENT_TYPE_DISCONNECT) {
            events.push_back({NetworkEvent::Disconnected, peer, {}, int(event.data)});
        } else if (event.type == ENET_EVENT_TYPE_RECEIVE) {
            const std::byte* data = reinterpret_cast<const std::byte*>(event.packet->data);
            events.push_back({NetworkEvent::Received, peer, Bytes(data, data + event.packet->dataLength)});
            enet_packet_destroy(event.packet);
        }
    }
    return events;
}

void Network::send(int peer, const Bytes& data, bool important) {
    ENetPacket* packet = enet_packet_create(data.data(), data.size(), important ? ENET_PACKET_FLAG_RELIABLE : 0);
    // It fails when he is no longer connected, or when the message is larger than the limit in listen().
    if (enet_peer_send(&host->peers[peer], important ? 0 : 1, packet) != 0) enet_packet_destroy(packet);
    enet_host_flush(host); // now, not at the next poll()
}

void Network::disconnect(int peer, int reason) { enet_peer_disconnect(&host->peers[peer], reason); }
