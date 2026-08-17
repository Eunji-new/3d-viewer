#include "ObjLoader.h"

#include <cstdio>
#include <fstream>
#include <sstream>

namespace {

// "1", "1/2", "1//3", "1/2/3" 전부에서 맨 앞 숫자(위치 인덱스)만 뽑아냄
int parsePositionIndex(const std::string& token) {
    size_t slash = token.find('/');
    std::string head = (slash == std::string::npos) ? token : token.substr(0, slash);
    return std::stoi(head);
}

}

namespace ObjLoader {

bool load(const std::string& path, std::vector<Vertex>& outVertices, std::vector<unsigned int>& outIndices) {
    std::ifstream file(path);  // RAII: 이 함수가 끝나면 자동으로 파일이 닫힘
    if (!file.is_open()) {
        std::fprintf(stderr, "OBJ 파일을 열 수 없음: %s\n", path.c_str());
        return false;
    }

    outVertices.clear();
    outIndices.clear();

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream ss(line);
        std::string prefix;
        ss >> prefix;

        if (prefix == "v") {
            float x, y, z;
            ss >> x >> y >> z;
            outVertices.push_back(Vertex{glm::vec3(x, y, z)});
        } else if (prefix == "f") {
            std::string a, b, c;
            ss >> a >> b >> c;
            outIndices.push_back(parsePositionIndex(a) - 1);  // OBJ는 1-based
            outIndices.push_back(parsePositionIndex(b) - 1);
            outIndices.push_back(parsePositionIndex(c) - 1);
        }
        // 그 외 줄(vt, vn, mtllib, # 주석 등)은 지금은 무시
    }

    return true;
}

}
