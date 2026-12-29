#pragma once

namespace GameHook {
bool Attach();
void Detach();
bool IsAttached();
}

void ClawzRenderForGame(int width, int height, float deltaSeconds);
