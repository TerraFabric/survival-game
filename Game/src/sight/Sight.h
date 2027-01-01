#pragma once

namespace vox
{
    class Scene;
}

// What our player can see: what is in front of him, until a wall or something else as tall as him. Nothing behind him, however near.
// The rest of the world stays in the picture, but darker. How well he sees is in his perception, see GetSight in Skills.h.
// It is only in his own picture, so the server knows nothing about it.

// SightClient.cpp
void AddSightToClient(vox::Scene& scene); // after the buildings and the furniture, which block it
