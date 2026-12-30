#include "vox/network/Client.h"

#include "vox/network/Server.h"

namespace vox
{
    void Client::Connect(const std::string &address, int port)
    {
        Disconnect();
        if (auto connection = ConnectTo(address, port))
            Start(std::move(connection));
        else
            End(Reason::UnknownAddress);
    }

    void Client::Connect(Server &server)
    {
        Disconnect();
        Start(server.CreateLocalConnection());
    }

    void Client::Disconnect()
    {
        if (m_State != State::Offline) End(Reason::Left);
    }

    void Client::Start(std::unique_ptr<Connection> connection)
    {
        m_Connection = std::move(connection);
        m_State = State::Connecting;
    }

    void Client::End(Reason reason)
    {
        m_Connection.reset(); // tells the server
        m_State = State::Offline;
        m_Reason = reason;
        m_Id = 0;
    }

    void Client::Update()
    {
        if (!m_Connection) return;
        const Connection *current = m_Connection.get();
        for (const ConnectionEvent &event : m_Connection->Poll())
        {
            Handle(event);
            if (m_Connection.get() != current) return; // a function disconnected us, the rest is from the old server
        }
    }

    void Client::Handle(const ConnectionEvent &event)
    {
        switch (event.kind)
        {
        case ConnectionEvent::Kind::Connected:
            m_Connection->Send(0, ToBytes(Hello{m_Version}), vox::Send::Reliable);
            break;
        case ConnectionEvent::Kind::Disconnected:
            End(event.reason);
            break;
        case ConnectionEvent::Kind::Received:
            if (m_State == State::Connected)
            {
                m_Handlers.Handle(event.data); // we ignore what we don't know
                break;
            }
            MessageHandlers<> first;
            first.Add<Welcome>([this](const Welcome &welcome)
            {
                m_Id = welcome.you;
                m_State = State::Connected;
            });
            first.Handle(event.data); // a fast message can be here before the welcome, that one is lost
            break;
        }
    }
}
