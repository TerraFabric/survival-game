#include "vox/network/Server.h"

#include <algorithm>

namespace vox
{
    static constexpr int extraPeers = 8;        // room to tell someone that the server is full
    static constexpr int allowedMistakes = 20;  // messages that make no sense, before we throw someone out
    static constexpr std::size_t largestFromPlayer = 64 * 1024; // bytes. Players only send what they want to do
    static constexpr std::chrono::seconds timeForHello{5};

    Server::Server(const ServerConfig& config)
        : m_Config(config)
    {
        if (config.port != 0) m_Connections.push_back(Listen(config.address, config.port, config.maxClients + extraPeers));
        for (const auto& connection : m_Connections) connection->closeReason = Reason::ServerClosed;
    }

    std::unique_ptr<Connection> Server::CreateLocalConnection()
    {
        auto [ours, theirs] = CreateMemoryConnection();
        ours->closeReason = Reason::ServerClosed;
        m_Connections.push_back(std::move(ours));
        return std::move(theirs);
    }

    void Server::Update()
    {
        for (std::size_t i = 0; i < m_Connections.size(); ++i) // a function can add one
        {
            Connection& connection = *m_Connections[i];
            for (const ConnectionEvent& event : connection.Poll())
                Handle(connection, event);
        }
        std::erase_if(m_Connections, [](const auto& connection) { return !connection->IsUseful(); }); // local clients that left

        // Someone who connects but never says who he is would take the place of a player.
        const auto now = std::chrono::steady_clock::now();
        std::vector<ClientId> silent;
        for (const auto& [id, player] : m_Clients)
            if (!player.joined && now - player.since > timeForHello) silent.push_back(id);
        for (ClientId id : silent) Kick(id, Reason::InvalidMessage);
    }

    void Server::Handle(Connection& connection, const ConnectionEvent& event)
    {
        if (event.kind == ConnectionEvent::Kind::Connected)
        {
            m_Clients.emplace(++m_LastId, Client{&connection, event.peer, false, 0, std::chrono::steady_clock::now()});
            return;
        }

        const ClientId id = Find(connection, event.peer);
        if (id == 0) return; // kicked, but this was still on its way
        if (event.kind == ConnectionEvent::Kind::Received)
            Receive(id, event.data);
        else
            Forget(id);
    }

    void Server::Receive(ClientId id, const Bytes& bytes)
    {
        Client& player = m_Clients.at(id);
        if (!player.joined)
        {
            MessageHandlers<> first;
            Hello hello;
            first.Add<Hello>([&](const Hello& message) { hello = message; });
            if (!first.Handle(bytes)) return Kick(id, Reason::InvalidMessage);
            if (hello.version != m_Config.version) return Kick(id, Reason::WrongVersion);
            if (static_cast<int>(GetClients().size()) >= m_Config.maxClients) return Kick(id, Reason::ServerFull);

            player.joined = true;
            Send(id, Welcome{id});
            for (std::size_t i = 0; i < m_OnJoin.size() && m_Clients.contains(id); ++i) m_OnJoin[i](id); // one of them may kick him
            return;
        }

        if (bytes.size() <= largestFromPlayer && m_Handlers.Handle(bytes, id)) return;
        const auto found = m_Clients.find(id); // the function may have kicked him
        if (found != m_Clients.end() && ++found->second.mistakes > allowedMistakes) Kick(id, Reason::InvalidMessage);
    }

    void Server::SendBytes(ClientId to, const Bytes& bytes, vox::Send how)
    {
        const auto found = m_Clients.find(to);
        if (found != m_Clients.end() && found->second.joined) found->second.connection->Send(found->second.peer, bytes, how);
    }

    void Server::Kick(ClientId id, Reason reason)
    {
        const auto found = m_Clients.find(id);
        if (found == m_Clients.end()) return;
        found->second.connection->Disconnect(found->second.peer, reason);
        Forget(id);
    }

    void Server::Forget(ClientId id)
    {
        const bool joined = m_Clients.at(id).joined;
        m_Clients.erase(id);
        if (joined)
            for (std::size_t i = 0; i < m_OnLeave.size(); ++i) m_OnLeave[i](id);
    }

    std::vector<ClientId> Server::GetClients() const
    {
        std::vector<ClientId> result;
        for (const auto& [id, player] : m_Clients)
            if (player.joined) result.push_back(id);
        return result;
    }

    ClientId Server::Find(const Connection& connection, int peer) const
    {
        for (const auto& [id, player] : m_Clients)
            if (player.connection == &connection && player.peer == peer) return id;
        return 0;
    }
}
