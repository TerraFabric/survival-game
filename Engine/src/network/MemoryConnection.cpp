#include "vox/network/Connection.h"

#include <array>

namespace vox
{
    namespace
    {
        // What both ends share.
        struct Pipe
        {
            std::array<std::vector<ConnectionEvent>, 2> waiting; // for each end, what it has not seen yet
            bool open = true;
        };

        class MemoryConnection : public Connection
        {
        public:
            MemoryConnection(std::shared_ptr<Pipe> pipe, int end) : m_Pipe(std::move(pipe)), m_End(end) {}
            ~MemoryConnection() override { Close(closeReason); }

            std::vector<ConnectionEvent> Poll() override { return std::exchange(m_Pipe->waiting[m_End], {}); }

            void Send(int, const Bytes &data, vox::Send) override
            {
                if (m_Pipe->open) Tell({ConnectionEvent::Kind::Received, 0, data});
            }

            void Disconnect(int, Reason reason) override { Close(reason); }
            bool IsUseful() const override { return m_Pipe->open || !m_Pipe->waiting[m_End].empty(); }

        private:
            void Tell(ConnectionEvent event) { m_Pipe->waiting[1 - m_End].push_back(std::move(event)); }

            void Close(Reason reason)
            {
                if (!m_Pipe->open) return;
                Tell({ConnectionEvent::Kind::Disconnected, 0, {}, reason});
                m_Pipe->open = false;
            }

            std::shared_ptr<Pipe> m_Pipe;
            int m_End;
        };
    }

    std::pair<std::unique_ptr<Connection>, std::unique_ptr<Connection>> CreateMemoryConnection()
    {
        const auto pipe = std::make_shared<Pipe>();
        for (std::vector<ConnectionEvent> &events : pipe->waiting)
            events.push_back({ConnectionEvent::Kind::Connected, 0});
        return {std::make_unique<MemoryConnection>(pipe, 0), std::make_unique<MemoryConnection>(pipe, 1)};
    }
}
