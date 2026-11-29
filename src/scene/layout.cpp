#include "scene/layout.h"

#include <glm/gtc/matrix_transform.hpp>

glm::mat4 placement_matrix(const Placement& p, float y)
{
    return glm::translate(glm::mat4(1.0f), glm::vec3(p.x, y, p.z))
         * glm::rotate(glm::mat4(1.0f), glm::radians(p.yaw_deg), glm::vec3(0.0f, 1.0f, 0.0f));
}
