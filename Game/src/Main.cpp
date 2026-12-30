#include "GameConfig.h"
#include "ServerWorld.h"
#include "map/Map.h"
#include "controls/Controls.h"
#include "player/Player.h"
#include "camera/PlayerCamera.h"

#include <vox/core/Application.h>
#include <vox/network/Client.h>

#include <cstdlib>
#include <exception>
#include <iostream>
#include <string>

// A flat ground in two greens, so you can see that you move.
static std::shared_ptr<const vox::Mesh> CreateGround()
{
    const glm::vec3 up(0, 1, 0);
    std::vector<vox::Vertex> vertices;
    for (int x = -32; x < 32; x += 2)
        for (int z = -32; z < 32; z += 2)
        {
            const glm::vec3 color = (x + z) % 4 == 0 ? glm::vec3(0.30f, 0.45f, 0.20f) : glm::vec3(0.33f, 0.49f, 0.22f);
            for (glm::vec2 corner : {glm::vec2(0, 0), {0, 2}, {2, 2}, {0, 0}, {2, 2}, {2, 0}})
                vertices.push_back({{x + corner.x, 0, z + corner.y}, up, color});
        }
    return std::make_shared<vox::Mesh>(vertices);
}

static const char* GetText(vox::Reason reason)
{
    switch (reason)
    {
    case vox::Reason::Lost: return "the server doesn't answer";
    case vox::Reason::Left: return "you left";
    case vox::Reason::ServerClosed: return "the server was closed";
    case vox::Reason::ServerFull: return "the server is full";
    case vox::Reason::WrongVersion: return "the server has another version of the game";
    case vox::Reason::InvalidMessage: return "the server didn't understand us";
    case vox::Reason::Kicked: return "you were kicked";
    case vox::Reason::UnknownAddress: return "there is no computer with this address";
    }
    return "unknown reason";
}

// The network of the scene. The client belongs to the scene, so leaving the scene also leaves the server.
// address: empty to play alone.
static void AddNetwork(vox::Scene& scene, const std::string& address, int port)
{
    auto& client = scene.Add<vox::Client>(gameVersion);
    scene.Add<vox::ClientReplication>(scene, client);
    if (address.empty())
        client.Connect(scene.Add<ServerWorld>(vox::ServerConfig{.version = gameVersion}).server);
    else
        client.Connect(address, port);

    scene.AddSystem([last = vox::Client::State::Connecting](vox::Scene& scene, float seconds) mutable
    {
        if (scene.Has<ServerWorld>()) scene.Get<ServerWorld>().Update(seconds);

        auto& client = scene.Get<vox::Client>();
        client.Update();
        scene.Get<vox::ClientReplication>().Update(seconds);
        if (client.GetState() == last) return;
        last = client.GetState();
        if (last == vox::Client::State::Connected) std::cout << "Connected as player " << client.GetId() << std::endl;
        if (last == vox::Client::State::Offline) std::cout << "Not connected: " << GetText(client.GetReason()) << std::endl;
    });
}

static void BuildWorld(vox::Scene& scene, const std::string& address, int port)
{
    auto ground = scene.CreateEntity();
    ground.Add<vox::MeshRenderer>(CreateGround());

    BuildMap(scene);
    AddMapMeshes(scene);

    AddNetwork(scene, address, port); // first, the others need the client
    AddControls(scene);
    AddPlayersToClient(scene);
    AddPlayerCamera(scene); // last, it follows where our player is now
}

// game.exe                   to play alone
// game.exe address [port]    to play on a server, such as 127.0.0.1 for one on this computer
int main(int count, char** arguments)
{
    try
    {
        const std::string address = count > 1 ? arguments[1] : "";
        const int port = count > 2 ? std::atoi(arguments[2]) : gamePort;

        vox::Application app({.assetFolder = ASSET_FOLDER}); // set in Game/CMakeLists.txt
        app.Run([&](vox::Scene& scene, vox::SceneManager&, vox::Assets&) { BuildWorld(scene, address, port); });
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        return 1;
    }
}
