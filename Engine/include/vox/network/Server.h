#pragma once

#include "vox/network/Connection.h"
#include "vox/network/Handshake.h"
#include "vox/network/Message.h"

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace vox
{
    struct ServerConfig
    {
        int port = 0;        // 0: only for a Client in the same program, nobody else can reach it
        int maxClients = 32;
        std::string version; // of the game. A client with another one can't join
        std::string address; // of this computer. Empty: it can be reached at all of its addresses
    };

    // The side that decides. It talks with all players, over the network and in the same program.
    class Server
    {
    public:
        explicit Server(const ServerConfig& config = {}); // throws if the port is taken
        Server(const Server&) = delete;
        Server& operator=(const Server&) = delete;

        void Update(); // calls the functions below for everything that arrived. Often, such as 20 times per second

        // There can be many of these functions.
        void OnJoin(std::function<void(ClientId)> function) { m_OnJoin.push_back(std::move(function)); }
        void OnLeave(std::function<void(ClientId)> function) { m_OnLeave.push_back(std::move(function)); } // he can't get messages anymore

        // One function for each type of message. Check what is in it: the player may cheat.
        template <Message T>
        void On(std::function<void(ClientId, const T&)> function)
        {
            m_Handlers.Add<T>(std::move(function));
        }

        template <Message T>
        void Send(ClientId to, const T& message, vox::Send how = vox::Send::Reliable)
        {
            SendBytes(to, ToBytes(message), how);
        }

        template <Message T>
        void SendToAll(const T& message, vox::Send how = vox::Send::Reliable)
        {
            const Bytes bytes = ToBytes(message);
            for (ClientId player : GetClients()) SendBytes(player, bytes, how);
        }

        void Kick(ClientId player, Reason reason = Reason::Kicked);
        std::vector<ClientId> GetClients() const;

    private:
        friend class Client;

        struct Client
        {
            Connection* connection;
            int peer;
            bool joined = false; // after a good Hello
            int mistakes = 0;    // messages that made no sense
            std::chrono::steady_clock::time_point since;
        };

        std::unique_ptr<Connection> CreateLocalConnection(); // the end for a Client in the same program
        void Handle(Connection& connection, const ConnectionEvent& event);
        void Receive(ClientId id, const Bytes& bytes);
        void SendBytes(ClientId to, const Bytes& bytes, vox::Send how);
        ClientId Find(const Connection& connection, int peer) const; // 0 if we don't know him
        void Forget(ClientId id);

        ServerConfig m_Config;
        std::vector<std::unique_ptr<Connection>> m_Connections; // to the network, and to each local client
        std::map<ClientId, Client> m_Clients;                   // also those who have not joined yet
        ClientId m_LastId = 0;

        MessageHandlers<ClientId> m_Handlers;
        std::vector<std::function<void(ClientId)>> m_OnJoin;
        std::vector<std::function<void(ClientId)>> m_OnLeave;
    };
}
