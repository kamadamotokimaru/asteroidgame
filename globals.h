#pragma once

// XGA SIZE
const int WIN_WIDTH = 1024;
const int WIN_HEIGHT = 768;

// ƒvƒŒƒCƒ„[‚Ì“–‚½‚è”»’è”¼Œa
const float PLAYER_COLLISION_RADIUS = 30.0f;

extern float gDeltaTime;

inline float GetDeltaTime()
{
    return gDeltaTime;
}