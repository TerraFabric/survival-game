#include "vox/network/Replication.h"

#include <algorithm>
#include <cmath>

namespace vox
{
    // How far in the past the clients show the entities, in seconds. So the next place has mostly arrived when they need it.
    static constexpr double delay = 0.15;

    // How much faster or slower our clock may go, to get to the right time. Less than 1, so it never goes back.
    static constexpr double maxCorrection = 0.1;

    ServerReplication::ServerReplication(Scene& scene, Server& server)
        : m_Scene(scene), m_Server(server)
    {
        // Someone new knows nothing yet
        server.OnJoin([this](ClientId client) { 
            m_Server.Send(client, EntitiesMessage{m_Sent}); // first, so he has the entities when the rest arrives
            SendAllTransforms(client);
            for(const auto& sendAll : m_SendAll) sendAll(client);
        });
    }

    void ServerReplication::Update(float seconds)
    {
        m_Time += seconds;

        std::vector<NetworkId> ids;
        for (auto [entity, networked] : m_Scene.Each<Networked>())
        {
            if (networked.id == 0) networked.id = ++m_LastId; // a new one
            ids.push_back(networked.id);
        }
        std::sort(ids.begin(), ids.end());

        if(ids != m_Sent)
        {
            m_Sent = ids;
            m_Server.SendToAll(EntitiesMessage{ids});
        }
        
        SendTransforms();
        for (const auto& sendChanges : m_SendChanges) sendChanges();
    }

    // While something moves, its places go the fast way: a lost one doesn't matter, because the next one is on its way.
    // When it stops there is no next one, so the last place goes the reliable way.
    void ServerReplication::SendTransforms()
    {
        TransformsMessage moving{m_Time}, resting{m_Time};
        std::map<NetworkId, SentTransform> now;
        for (auto [entity, networked, transform] : m_Scene.Each<Networked, Transform>())
        {
            const Bytes bytes = ToBytes(transform);
            const auto before = m_SentTransforms.find(networked.id);
            const bool isNew = before == m_SentTransforms.end();
            const bool isMoving = !isNew && before->second.bytes != bytes;

            if (isMoving)
                moving.items.push_back({networked.id, transform});
            else if (isNew || before->second.moving) // it has just stopped
                resting.items.push_back({networked.id, transform});
            now[networked.id] = {bytes, isMoving};
        }
        m_SentTransforms = std::move(now);

        m_Server.SendToAll(moving, Send::Fast);
        if (!resting.items.empty()) m_Server.SendToAll(resting);
    }

    void ServerReplication::SendAllTransforms(ClientId client)
    {
        TransformsMessage message{m_Time};
        for (auto [entity, networked, transform] : m_Scene.Each<Networked, Transform>())
            if (networked.id != 0) message.items.push_back({networked.id, transform});
        m_Server.Send(client, message);
    }

    ClientReplication::ClientReplication(Scene& scene, Client& client)
        : m_Scene(scene), m_Client(client)
    {
        client.On<EntitiesMessage>([this](const EntitiesMessage& message) { Receive(message); });
        client.On<TransformsMessage>([this](const TransformsMessage& message) { Receive(message); });
    }

    void ClientReplication::Receive(const EntitiesMessage& message)
    {
        // Remove those that the server doesn't have anymore
        std::erase_if(m_Entities, [&](auto& pair)
        {
            const bool exists = std::find(message.ids.begin(), message.ids.end(), pair.first) != message.ids.end();
            if (!exists && pair.second.IsValid()) pair.second.Destroy();
            return !exists;
        });

        // Create those that we don't have yet
        for (NetworkId id : message.ids)
        {
            if (m_Entities.contains(id)) continue;
            auto entity = m_Scene.CreateEntity();
            entity.Add<Networked>(id);
            entity.Add<TransformHistory>();
            m_Entities[id] = entity;
        }
    }

    void ClientReplication::Receive(const TransformsMessage& message)
    {
        if (message.time > m_Newest)
        {
            m_Error = message.time - delay - m_Time;
            if (m_Newest < 0 || std::abs(m_Error) > 0.25) // the first message, or far away: at once
            {
                m_Time += m_Error;
                m_Error = 0;
            }
            m_Previous = m_Newest;
            m_Newest = message.time;
        }

        for (const auto& item : message.items)
        {
            const auto found = m_Entities.find(item.id);
            if (found == m_Entities.end()) continue;

            Entity entity = found->second;
            if (!entity.Has<TransformHistory>()) continue; // the game took it away, to move this one itself
            auto& entries = entity.Get<TransformHistory>().entries;
            if (entries.empty())
                entity.Get<Transform>() = item.value; // the first one
            else
            {
                const auto last = entries.back();
                if (message.time <= last.time) continue; // older than what we know

                // It was not in the message before this one, so it stood still until then
                if (last.time < m_Previous && m_Previous < message.time) entries.push_back({m_Previous, last.value});
            }
            entries.push_back({message.time, item.value});
        }
    }

    static Transform Interpolate(const Transform& from, const Transform& to, float progress)
    {
        const float turn = glm::radians(360.0f);
        glm::vec3 rotation = to.localRotation - from.localRotation;
        rotation -= glm::round(rotation / turn) * turn; // the short way around

        return {glm::mix(from.localPosition, to.localPosition, progress), from.localRotation + rotation * progress};
    }

    void ClientReplication::Update(float seconds)
    {
        // Slowly to the right time, so a message that is early or late doesn't make everything jump
        const double correction = std::clamp(m_Error, -seconds * maxCorrection, seconds * maxCorrection);
        m_Time += seconds + correction;
        m_Error -= correction;

        for (auto [entity, transform, history] : m_Scene.Each<Transform, TransformHistory>())
        {
            auto& entries = history.entries;
            while (entries.size() > 1 && entries[1].time <= m_Time) entries.pop_front(); // over

            if (entries.empty() || m_Time <= entries[0].time) continue; // not yet
            if (entries.size() == 1)
                transform = entries[0].value; // we know nothing newer
            else
                transform = Interpolate(entries[0].value, entries[1].value,
                    static_cast<float>((m_Time - entries[0].time) / (entries[1].time - entries[0].time)));
        }
    }
}
