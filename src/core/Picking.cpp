#include "Picking.h"

namespace Picking {

Ray screenPointToRay(
    double screenX, double screenY,
    int screenWidth, int screenHeight,
    const glm::mat4& view,
    const glm::mat4& projection)
{
    float ndcX = (2.0f * (float)screenX) / (float)screenWidth - 1.0f;
    float ndcY = 1.0f - (2.0f * (float)screenY) / (float)screenHeight;  // 화면 Y는 아래로, NDC Y는 위로 증가

    glm::mat4 invViewProjection = glm::inverse(projection * view);

    glm::vec4 nearPoint = invViewProjection * glm::vec4(ndcX, ndcY, -1.0f, 1.0f);
    glm::vec4 farPoint  = invViewProjection * glm::vec4(ndcX, ndcY,  1.0f, 1.0f);
    nearPoint /= nearPoint.w;  // perspective divide
    farPoint  /= farPoint.w;

    glm::vec3 origin = glm::vec3(nearPoint);
    glm::vec3 direction = glm::normalize(glm::vec3(farPoint) - glm::vec3(nearPoint));

    return Ray(origin, direction);
}

}  // namespace Picking
