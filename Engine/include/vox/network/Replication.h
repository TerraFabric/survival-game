#pragma once

#include "vox/network/Client.h"
#include "vox/network/Server.h"
#include "vox/scene/Scene.h"

#include <cstdint>
#include <deque>
#include <map>
#include <vector>
#include <functional>
#include <utility>

namespace vox
{
    // The number of an entity that is the same on the server and in all clients. 0 is none
    using NetworkId = std::uint32_t;

    // Component: this entity of the server is also in all clients. Only the server adds it
    struct Networked
    {
        NetworkId id = 0; // ServerReplication sets it
    };

    // Which entities there are. Always all of them, but only sent when that changes
    struct EntitiesMessage
    {
        static constexpr const char *name = "vox::EntitiesMessage";
        std::vector<NetworkId> ids;
        void Fields(auto &fields) { fields(ids); }
    };

    // The new values of one type of component. T needs a name and Fields, the same as a message
    template <Message T>
    struct ComponentsMessage
    {
        struct Item
        {
            NetworkId id = 0;
            T value;
            void Fields(auto &fields) { fields(id, value); }
        };

        static constexpr const char *name = T::name;
        std::vector<Item> changed;
        std::vector<NetworkId> removed;
        void Fields(auto &fields) { fields(changed, removed); }
    };

    // Where entities are. Transforms have their own message, because they change all the time.
    // It is sent in every tick, even if nothing moved, so the clients know the time of the server.
    struct TransformsMessage
    {
        struct Item
        {
            NetworkId id = 0;
            Transform value;
            void Fields(auto& fields) { fields(id, value); }
        };

        static constexpr const char* name = "vox::TransformsMessage";
        double time = 0; // of the server, in seconds
        std::vector<Item> items;
        void Fields(auto& fields) { fields(time, items); }
    };

    // Component, only in the client: where an entity was at the last times we heard of it, the oldest first.
    struct TransformHistory
    {
        struct Entry
        {
            double time = 0;
            Transform value;
        };

        std::deque<Entry> entries;
    };

    // On the server: tells the clients which entities there are
    class ServerReplication
    {
    public:
        ServerReplication(Scene &scene, Server &server);
        ServerReplication(const ServerReplication &) = delete;

        void Update(float seconds); // in every tick, after the scene

        template <Message T>
        void Register()
        {
            m_SendChanges.push_back([this, sent = std::map<NetworkId, Bytes>()]() mutable
                                    { SendChanges<T>(sent); });
            m_SendAll.push_back([this](ClientId client)
                                { SendAll<T>(client); });
        }

    private:
        // sent: the bytes of each component that the clients have
        template <Message T>
        void SendChanges(std::map<NetworkId, Bytes> &sent)
        {
            ComponentsMessage<T> message;
            std::map<NetworkId, Bytes> now;
            for (auto [entity, networked, value] : m_Scene.Each<Networked, T>())
            {
                const Bytes &bytes = now[networked.id] = ToBytes(value);
                const auto before = sent.find(networked.id);
                if (before == sent.end() || before->second != bytes)
                    message.changed.push_back({networked.id, value});
            }
            for (const auto &[id, bytes] : sent)
                if (!now.contains(id))
                    message.removed.push_back(id);

            sent = std::move(now);
            if (!message.changed.empty() || !message.removed.empty())
                m_Server.SendToAll(message);
        }

        // For someone new
        template <Message T>
        void SendAll(ClientId client)
        {
            ComponentsMessage<T> message;
            for (auto [entity, networked, value] : m_Scene.Each<Networked, T>())
                if (networked.id != 0)
                    message.changed.push_back({networked.id, value}); // 0: he gets it with the next Update
            m_Server.Send(client, message);
        }

        // What the clients know about a Transform
        struct SentTransform
        {
            Bytes bytes;
            bool moving = false;
        };

        void SendTransforms();
        void SendAllTransforms(ClientId client); // for someone new

        Scene &m_Scene;
        Server &m_Server;
        double m_Time = 0; // seconds
        std::map<NetworkId, SentTransform> m_SentTransforms;
        NetworkId m_LastId = 0;
        std::vector<NetworkId> m_Sent; // what the clients know
        std::vector<std::function<void()>> m_SendChanges;
        std::vector<std::function<void(ClientId)>> m_SendAll;
    };

    // In the client: has a copy of each entity of the server.
    class ClientReplication
    {
    public:
        ClientReplication(Scene &scene, Client &client);
        ClientReplication(const ClientReplication &) = delete;

        void Update(float seconds); // in every frame, after the client. Moves the entities

        // The other side of ServerReplication::Register
        template <Message T>
        void Register()
        {
            m_Client.On<ComponentsMessage<T>>([this](const ComponentsMessage<T> &message)
                                              { Receive(message); });
        }

    private:
        void Receive(const EntitiesMessage &message);
        void Receive(const TransformsMessage& message);

        template <Message T>
        void Receive(const ComponentsMessage<T> &message)
        {
            for (const auto &item : message.changed)
            {
                const auto found = m_Entities.find(item.id);
                if (found == m_Entities.end())
                    continue;

                Entity entity = found->second;
                if (entity.Has<T>())
                    entity.Get<T>() = item.value;
                else
                    entity.Add<T>(item.value);
            }

            for (NetworkId id : message.removed)
            {
                const auto found = m_Entities.find(id);
                if (found != m_Entities.end() && found->second.Has<T>())
                    found->second.Remove<T>();
            }
        }

        Scene &m_Scene;
        Client &m_Client;
        std::map<NetworkId, Entity> m_Entities;

        double m_Time = 0;      // of the server, that we show now. A little in the past
        double m_Error = 0;     // how much m_Time still has to change to be right
        double m_Newest = -1;   // of the newest TransformsMessage, or -1
        double m_Previous = -1; // and of the one before
    };
}