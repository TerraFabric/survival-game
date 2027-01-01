#include "GameConfig.h"
#include "ServerWorld.h"
#include "items/ItemTypes.h"

#include <chrono>
#include <csignal>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <thread>

static volatile std::sig_atomic_t stop = 0;

// server.exe [port] [address]
// address: of this computer, such as 127.0.0.1 so that only games on it can join. Without it, everyone can.
int main(int count, char** arguments)
{
    try
    {
        const int port = count > 1 ? std::atoi(arguments[1]) : gamePort;
        if (port < 1 || port > 65535)
        {
            std::cerr << "The port has to be a number from 1 to 65535." << std::endl;
            return 1;
        }

        const ItemTypes itemTypes(ASSET_FOLDER "/data/items.json"); // set in Game/CMakeLists.txt
        ServerWorld world({.port = port, .version = GetFullVersion(itemTypes), .address = count > 2 ? arguments[2] : ""}, itemTypes);
        world.server.OnJoin([](vox::ClientId player) { std::cout << "Player " << player << " joined" << std::endl; });
        world.server.OnLeave([](vox::ClientId player) { std::cout << "Player " << player << " left" << std::endl; });

        // Ctrl+C ends the loop, so the players are told that the server is closed.
        std::signal(SIGINT, [](int) { stop = 1; });
        std::signal(SIGTERM, [](int) { stop = 1; });
        std::cout << "The server is running on port " << port << ". Ctrl+C stops it." << std::endl;

        auto last = std::chrono::steady_clock::now();
        while (!stop)
        {
            const auto now = std::chrono::steady_clock::now();
            world.Update(std::chrono::duration<float>(now - last).count());
            last = now;
            std::this_thread::sleep_for(std::chrono::milliseconds(2)); // or it would use a whole core to wait
        }
        std::cout << "The server is closed" << std::endl;
        return 0;
    }
    catch (const std::exception& error)
    {
        std::cerr << error.what() << std::endl;
        return 1;
    }
}
