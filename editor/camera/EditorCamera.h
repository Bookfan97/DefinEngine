#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace editor
{
    // Scene-independent free camera (spec §5, §7): never lives in the scene,
    // feeds Engine's camera-override seam.
    struct EditorCamera
    {
        glm::vec3 position{0.0f, 1.0f, 6.0f};
        float yaw = -90.0f;  // degrees; yaw -90 looks down -Z
        float pitch = 0.0f;  // degrees; clamped to ±89 while flying

        glm::vec3 Forward() const
        {
            const float cy = glm::cos(glm::radians(yaw));
            const float sy = glm::sin(glm::radians(yaw));
            const float cp = glm::cos(glm::radians(pitch));
            const float sp = glm::sin(glm::radians(pitch));
            return glm::normalize(glm::vec3(cy * cp, sp, sy * cp));
        }

        glm::mat4 View() const
        {
            return glm::lookAt(position, position + Forward(), glm::vec3(0.0f, 1.0f, 0.0f));
        }

        // matches CameraComponent defaults: fov 60, near 0.1, far 1000 (spec §5, panel aspect)
        glm::mat4 Proj(float aspect) const
        {
            return glm::perspective(glm::radians(60.0f), aspect, 0.1f, 1000.0f);
        }
    };
}
