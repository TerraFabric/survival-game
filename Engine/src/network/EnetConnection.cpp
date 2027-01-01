#include "vox/network/Connection.h"

#define NOMINMAX
#include <enet/enet.h>
#ifdef _WIN32
#include <MSWSock.h>
#endif
#include <stdexcept>

namespace vox
{
    // ENet calls every program that sends or receives a host, and those on the other side peers.
    namespace
    {
        constexpr int channels = 2; // one for each way to send, so the fast messages don't wait for the reliable ones

        void StartLibrary()
        {
            static const bool started = enet_initialize() == 0;
            if (!started) throw std::runtime_error("Could not start the network");
        }

        // When we send to a program that is gone, Windows reports it the next time that we receive. ENet stops receiving then,
        // so one game that crashed would keep the messages of all others waiting.
        void IgnoreGonePrograms([[maybe_unused]] ENetSocket socket)
        {
#ifdef _WIN32
            BOOL report = FALSE;
            DWORD unused = 0;
            WSAIoctl(socket, SIO_UDP_CONNRESET, &report, sizeof(report), nullptr, 0, &unused, nullptr, nullptr);
#endif
        }

        class EnetConnection : public Connection
        {
        public:
            explicit EnetConnection(ENetHost* host) : m_Host(host)
            {
                // Don't let anyone fill our memory. By itself, ENet allows 32 MB.
                m_Host->maximumPacketSize = largestMessage;
                m_Host->maximumWaitingData = largestMessage;
                IgnoreGonePrograms(m_Host->socket);
            }

            ~EnetConnection() override
            {
                for (std::size_t i = 0; i < m_Host->peerCount; ++i)
                    enet_peer_disconnect_now(&m_Host->peers[i], static_cast<enet_uint32>(closeReason));
                enet_host_destroy(m_Host);
            }

            std::vector<ConnectionEvent> Poll() override
            {
                std::vector<ConnectionEvent> events;
                ENetEvent event;
                while (enet_host_service(m_Host, &event, 0) > 0) // also sends again what got lost
                {
                    const int peer = static_cast<int>(event.peer - m_Host->peers);
                    switch (event.type)
                    {
                    case ENET_EVENT_TYPE_CONNECT:
                        enet_peer_timeout(event.peer, 0, 0, 0); // the normal ones again, see ConnectTo
                        // Without this, ENet drops fast messages by itself when the connection seems slow.
                        enet_peer_throttle_configure(event.peer, ENET_PEER_PACKET_THROTTLE_INTERVAL, ENET_PEER_PACKET_THROTTLE_SCALE, 0);
                        events.push_back({ConnectionEvent::Kind::Connected, peer});
                        break;
                    case ENET_EVENT_TYPE_DISCONNECT:
                        events.push_back({ConnectionEvent::Kind::Disconnected, peer, {}, static_cast<Reason>(event.data)});
                        break;
                    case ENET_EVENT_TYPE_RECEIVE:
                    {
                        const auto* data = reinterpret_cast<const std::byte*>(event.packet->data);
                        events.push_back({ConnectionEvent::Kind::Received, peer, Bytes(data, data + event.packet->dataLength)});
                        enet_packet_destroy(event.packet);
                        break;
                    }
                    default: break;
                    }
                }
                return events;
            }

            void Send(int peer, const Bytes& data, vox::Send how) override
            {
                const bool reliable = how == vox::Send::Reliable;
                ENetPacket* packet = enet_packet_create(data.data(), data.size(), reliable ? ENET_PACKET_FLAG_RELIABLE : 0);
                if (enet_peer_send(&m_Host->peers[peer], reliable ? 0 : 1, packet) != 0) // he is already gone
                    enet_packet_destroy(packet);
                enet_host_flush(m_Host); // now, not at the next Poll
            }

            void Disconnect(int peer, Reason reason) override
            {
                enet_peer_disconnect_later(&m_Host->peers[peer], static_cast<enet_uint32>(reason));
                enet_host_flush(m_Host);
            }

        private:
            ENetHost* m_Host;
        };
    }

    std::unique_ptr<Connection> Listen(const std::string& address, int port, int maxPeers)
    {
        StartLibrary();
        ENetAddress own;
        own.host = ENET_HOST_ANY;
        own.port = static_cast<enet_uint16>(port);
        if (!address.empty() && enet_address_set_host(&own, address.c_str()) != 0)
            throw std::runtime_error("Could not find the address " + address);

        ENetHost* host = enet_host_create(&own, maxPeers, channels, 0, 0); // the zeros: no speed limit
        if (!host) throw std::runtime_error("Could not listen on port " + std::to_string(port) + ". Is another server already using it?");
        return std::make_unique<EnetConnection>(host);
    }

    std::unique_ptr<Connection> ConnectTo(const std::string& address, int port)
    {
        StartLibrary();
        ENetAddress server;
        if (enet_address_set_host(&server, address.c_str()) != 0) return nullptr;
        server.port = static_cast<enet_uint16>(port);

        ENetHost* host = enet_host_create(nullptr, 1, channels, 0, 0);
        if (!host) throw std::runtime_error("Could not start a connection");
        auto connection = std::make_unique<EnetConnection>(host);

        ENetPeer* peer = enet_host_connect(host, &server, channels, 0);
        if (!peer) throw std::runtime_error("Could not start a connection");
        enet_peer_timeout(peer, 0, 3000, 5000); // give up after about 5 seconds without an answer
        return connection;
    }
}
