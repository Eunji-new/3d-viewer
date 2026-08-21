#pragma once

#include <glm/glm.hpp>

#include "../geometry/Ray.h"

namespace Picking {

// 화면 좌표(픽셀)를 NDC로 변환한 뒤 inverse(projection * view)로 역투영해서
// near plane과 far plane을 지나는 월드 공간 Ray를 만든다.
Ray screenPointToRay(
    double screenX, double screenY,
    int screenWidth, int screenHeight,
    const glm::mat4& view,
    const glm::mat4& projection);

}  // namespace Picking
