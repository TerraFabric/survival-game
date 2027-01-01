#pragma once

#include "vox/network/Message.h"

namespace vox
{
    // A number that the server gives to each client. It is never used again, 0 is nobody.
    using ClientId = std::uint32_t;

    // The first messages of a connection. The engine sends them itself.
    struct Hello // from the client
    {
        static constexpr const char* name = "vox::Hello";
        std::string version;
        void Fields(auto& fields) { fields(version); }
    };

    struct Welcome // the answer of the server
    {
        static constexpr const char* name = "vox::Welcome";
        ClientId you = 0;
        void Fields(auto& fields) { fields(you); }
    };
}
