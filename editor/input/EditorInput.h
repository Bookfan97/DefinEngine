#pragma once
#include <glm/vec2.hpp>

// Editor-side input state (spec §7): the editor's GLFW callbacks fill this;
// the engine's InputManager is never touched in the editor process.
namespace editor_input
{
    inline constexpr int kMaxKeys = 512;
    inline bool keys[kMaxKeys] = {};
    inline bool mouse[8] = {};
    inline glm::vec2 cursor{0.0f};
    inline glm::vec2 cursorPrev{0.0f};
    inline float scrollDelta = 0.0f;

    // called at the end of the editor's Update: cursor rebase + wheel consume (spec §7)
    inline void EndFrame()
    {
        cursorPrev = cursor;
        scrollDelta = 0.0f;
    }
}
