#pragma once

#include "vox/network/Connection.h"
#include "vox/network/Handshake.h"
#include "vox/network/Message.h"

#include <functional>
#include <memory>
#include <string>

namespace vox
{
    class Server;

    // The side of one player. It asks the server, and hears what happened.
    class Client
    {
    public:
        enum class State
        {
            Offline,    // GetReason says why, if we were connected before
            Connecting,
            Connected
        };

        explicit Client(std::string version = "") : m_Version(std::move(version)) {} // of the game, the same as in ServerConfig
        Client(const Client&) = delete;
        Client& operator=(const Client&) = delete;

        void Connect(const std::string& address, int port); // takes a while, see GetState
        void Connect(Server& server);                       // in the same program, to play alone
        void Disconnect();

        void Update(); // calls the functions of On for everything that arrived. Once per frame

        State GetState() const { return m_State; }
        Reason GetReason() const { return m_Reason; }
        ClientId GetId() const { return m_Id; } // our number on the server, 0 before we are connected

        // One function for each type of message.
        template <Message T>
        void On(std::function<void(const T&)> function)
        {
            m_Handlers.Add<T>(std::move(function));
        }

        // Does nothing before we are connected.
        template <Message T>
        void Send(const T& message, vox::Send how = vox::Send::Reliable)
        {
            if (m_State == State::Connected) m_Connection->Send(0, ToBytes(message), how);
        }

    private:
        void Start(std::unique_ptr<Connection> connection);
        void End(Reason reason);
        void Handle(const ConnectionEvent& event);

        std::string m_Version;
        std::unique_ptr<Connection> m_Connection;
        State m_State = State::Offline;
        Reason m_Reason = Reason::Left;
        ClientId m_Id = 0;
        MessageHandlers<> m_Handlers;
    };
}
