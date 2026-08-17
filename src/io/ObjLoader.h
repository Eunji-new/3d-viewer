#pragma once

#include <string>
#include <vector>

#include "geometry/Mesh.h"

namespace ObjLoader {

// .obj 파일을 읽어서 vertices/indices를 채운다.
// 삼각형 face만 지원 (사각형/n각형 face는 지원 안 함).
bool load(const std::string& path, std::vector<Vertex>& outVertices, std::vector<unsigned int>& outIndices);

}
