#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace vox
{
    using Bytes = std::vector<std::byte>;

    // How a message travels.
    enum class Send
    {
        Reliable, // always arrives, and in order, but later if it has to be sent again
        Fast      // can get lost. For what is soon out of date anyway, such as a position
    };

    // Why a connection ended.
    enum class Reason : std::uint32_t
    {
        Lost,           // no answer for a long time, or there is no server
        Left,           // the client left
        ServerClosed,
        ServerFull,
        WrongVersion,   // server and client are not the same version of the game
        InvalidMessage, // the client sent things that make no sense
        Kicked,
        UnknownAddress  // there is no computer with this name
    };

    struct ConnectionEvent
    {
        enum class Kind
        {
            Connected,
            Disconnected,
            Received
        };

        Kind kind;
        int peer;                     // the one on the other side, a number from 0. It is used again after he is gone
        Bytes data;                   // what we received
        Reason reason = Reason::Lost; // why he is gone
    };

    // The way to others, for Server and Client. It only knows bytes. The game uses those two, not this.
    class Connection
    {
    public:
        static constexpr std::size_t largestMessage = 1024 * 1024; // bytes

        virtual ~Connection() = default; // tells the others that we are gone, with closeReason

        virtual std::vector<ConnectionEvent> Poll() = 0; // what happened since the last time
        virtual void Send(int peer, const Bytes &data, vox::Send how) = 0;
        virtual void Disconnect(int peer, Reason reason) = 0; // after what was sent has arrived
        virtual bool IsUseful() const { return true; }        // false when nothing can happen on it anymore

        Reason closeReason = Reason::Left;
    };

    // Over the network. address: of this computer, or empty to be reached at all of its addresses.
    std::unique_ptr<Connection> Listen(const std::string &address, int port, int maxPeers); // throws if the port is taken
    std::unique_ptr<Connection> ConnectTo(const std::string &address, int port);            // null if there is no such computer

    // Two ends in the same program. What one sends, the other gets. Both have to be used by the same thread.
    std::pair<std::unique_ptr<Connection>, std::unique_ptr<Connection>> CreateMemoryConnection();
}
