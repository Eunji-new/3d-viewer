#define GL_SILENCE_DEPRECATION
#define GLFW_INCLUDE_NONE
#include <OpenGL/gl3.h>
#include <GLFW/glfw3.h>
#include <cstdio>
#include <limits>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "renderer/Shader.h"
#include "renderer/DebugDraw.h"
#include "core/Camera.h"
#include "core/Picking.h"
#include "core/Benchmark.h"
#include "geometry/Mesh.h"
#include "geometry/BVH.h"
#include "geometry/Ray.h"
#include "geometry/Frustum.h"
#include "io/ObjLoader.h"
#include "scene/SceneObject.h"
#include "scene/Scene.h"
#include "Config.h"

static const char* kVertexSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}
)";

static const char* kFragmentSrc = R"(
#version 330 core
out vec4 FragColor;

void main() {
    FragColor = vec4(1.0, 0.5, 0.2, 1.0);
}
)";

static const char* kDebugVertexSrc = R"(
#version 330 core
layout (location = 0) in vec3 aPos;

uniform mat4 view;
uniform mat4 projection;

void main() {
    gl_Position = projection * view * vec4(aPos, 1.0);
}
)";

static const char* kDebugFragmentSrc = R"(
#version 330 core
out vec4 FragColor;

uniform vec3 color;

void main() {
    FragColor = vec4(color, 1.0);
}
)";

// 마우스 콜백은 멤버 함수가 아니라 일반 함수여야 해서, 카메라를 전역 포인터로 접근
static Camera* g_camera = nullptr;
static float g_lastX = 640.0f;
static float g_lastY = 360.0f;
static bool g_firstMouse = true;
static bool g_pickRequested = false;
static bool g_pickMode = false;  // false=Look 모드(시점 회전), true=Pick 모드(커서로 클릭)
static bool g_showBVH = true;
static int g_bvhVisDepth = 0;
static bool g_benchmarkRequested = false;
static bool g_frustumTestRequested = false;

// AABB(로컬 공간)의 8개 꼭짓점을 model로 변환해 12개 모서리(24개 점, GL_LINES)를 lines에 추가
static void addBoxWireframe(std::vector<glm::vec3>& lines, const AABB& box, const glm::mat4& model) {
    glm::vec3 local[8] = {
        {box.min.x, box.min.y, box.min.z}, {box.max.x, box.min.y, box.min.z},
        {box.max.x, box.max.y, box.min.z}, {box.min.x, box.max.y, box.min.z},
        {box.min.x, box.min.y, box.max.z}, {box.max.x, box.min.y, box.max.z},
        {box.max.x, box.max.y, box.max.z}, {box.min.x, box.max.y, box.max.z},
    };
    glm::vec3 world[8];
    for (int i = 0; i < 8; ++i) world[i] = glm::vec3(model * glm::vec4(local[i], 1.0f));

    static const int edges[12][2] = {
        {0,1},{1,2},{2,3},{3,0},  // 아래 면
        {4,5},{5,6},{6,7},{7,4},  // 위 면
        {0,4},{1,5},{2,6},{3,7},  // 세로 기둥
    };
    for (auto& e : edges) {
        lines.push_back(world[e[0]]);
        lines.push_back(world[e[1]]);
    }
}

static void printBVHNode(const BVHNode* node, int depth) {
    if (!node) return;
    std::string indent(depth * 2, ' ');
    if (node->isLeaf()) {
        std::fprintf(stderr, "%s[Leaf] tris=%zu aabb.min(%.2f,%.2f,%.2f) max(%.2f,%.2f,%.2f)\n",
            indent.c_str(), node->triangleIndices.size(),
            node->aabb.min.x, node->aabb.min.y, node->aabb.min.z,
            node->aabb.max.x, node->aabb.max.y, node->aabb.max.z);
    } else {
        std::fprintf(stderr, "%s[Node] aabb.min(%.2f,%.2f,%.2f) max(%.2f,%.2f,%.2f)\n",
            indent.c_str(),
            node->aabb.min.x, node->aabb.min.y, node->aabb.min.z,
            node->aabb.max.x, node->aabb.max.y, node->aabb.max.z);
        printBVHNode(node->left.get(), depth + 1);
        printBVHNode(node->right.get(), depth + 1);
    }
}

static void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (g_pickMode) return;  // Pick 모드에서는 커서로 조준만 하고 시점은 회전시키지 않음

    if (g_firstMouse) {
        g_lastX = (float)xpos;
        g_lastY = (float)ypos;
        g_firstMouse = false;
    }

    float xoffset = (float)xpos - g_lastX;
    float yoffset = g_lastY - (float)ypos;  // y는 위아래가 반대라 뒤집어줌
    g_lastX = (float)xpos;
    g_lastY = (float)ypos;

    if (g_camera) {
        g_camera->processMouseMovement(xoffset, yoffset);
    }
}

static void mouseButtonCallback(GLFWwindow* window, int button, int action, int mods) {
    if (g_pickMode && button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        g_pickRequested = true;
    }
}

int main() {
    if (!glfwInit()) {
        std::fprintf(stderr, "GLFW 초기화 실패\n");
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "3D Viewer", nullptr, nullptr);
    if (!window) {
        std::fprintf(stderr, "윈도우 생성 실패\n");
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glEnable(GL_DEPTH_TEST);  // 큐브는 뒷면이 앞면을 가리면 안 되므로 깊이 테스트 필요

    Camera camera(glm::vec3(0.0f, 0.0f, 9.0f));
    g_camera = &camera;

    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetMouseButtonCallback(window, mouseButtonCallback);

    Shader shader(kVertexSrc, kFragmentSrc);
    Shader debugShader(kDebugVertexSrc, kDebugFragmentSrc);
    DebugDraw bvhDebugDraw;

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    if (!ObjLoader::load(std::string(ASSETS_DIR) + "cube.obj", vertices, indices)) {
        glfwTerminate();
        return -1;
    }
    Mesh mesh(vertices, indices);

    const AABB& box = mesh.aabb();
    std::fprintf(stderr, "AABB min(%.2f, %.2f, %.2f) max(%.2f, %.2f, %.2f) center(%.2f, %.2f, %.2f) size(%.2f, %.2f, %.2f)\n",
        box.min.x, box.min.y, box.min.z,
        box.max.x, box.max.y, box.max.z,
        box.center().x, box.center().y, box.center().z,
        box.size().x, box.size().y, box.size().z);

    std::fprintf(stderr, "Triangle count: %zu\n", mesh.triangles().size());
    for (size_t i = 0; i < mesh.triangles().size(); ++i) {
        const Triangle& tri = mesh.triangles()[i];
        std::fprintf(stderr, "  tri[%zu] centroid(%.2f, %.2f, %.2f) aabb.min(%.2f, %.2f, %.2f) aabb.max(%.2f, %.2f, %.2f)\n",
            i, tri.centroid.x, tri.centroid.y, tri.centroid.z,
            tri.aabb.min.x, tri.aabb.min.y, tri.aabb.min.z,
            tri.aabb.max.x, tri.aabb.max.y, tri.aabb.max.z);
    }

    BVH bvh(mesh.triangles());
    std::fprintf(stderr, "BVH depth: %d, node count: %d\n", bvh.depth(), bvh.nodeCount());
    printBVHNode(bvh.root(), 0);
    std::fprintf(stderr,
        "-- BVH 시각화: V 켜기/끄기, [ ] 로 depth 0~%d 조절 (현재 %d) | B: BVH vs Brute Force 성능 비교 | F: Frustum 판정 --\n",
        bvh.depth() - 1, g_bvhVisDepth);

    // Solar System 데모: sun(root) -> earth(child) -> moon(grandchild)
    // 각자 로컬 좌표는 부모 기준 고정 오프셋이고, 부모가 회전하면 자식이 그 축을 따라 함께 도는 걸로
    // Transform Hierarchy(Local -> World)를 눈으로 확인한다.
    Scene scene;
    SceneObject* sun = scene.addObject(&mesh, nullptr,
        glm::vec3(0.0f), glm::vec3(0.0f), glm::vec3(0.6f), "sun");
    SceneObject* earth = scene.addObject(&mesh, sun,
        glm::vec3(2.2f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.5f), "earth");
    SceneObject* moon = scene.addObject(&mesh, earth,
        glm::vec3(1.0f, 0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.3f), "moon");

    // Projection: 원근 투영, 시야각 45도, 창 비율(1280:720)
    glm::mat4 projection = glm::perspective(glm::radians(45.0f), 1280.0f / 720.0f, 0.1f, 100.0f);

    float lastFrame = 0.0f;
    bool tabWasPressed = false;
    bool vWasPressed = false;
    bool bWasPressed = false;
    bool lBracketWasPressed = false;
    bool rBracketWasPressed = false;
    bool fWasPressed = false;
    int maxBvhDepth = bvh.depth() - 1;

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = (float)glfwGetTime();
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        // TAB으로 Look 모드(시점 회전) <-> Pick 모드(커서로 클릭) 토글
        bool tabPressed = glfwGetKey(window, GLFW_KEY_TAB) == GLFW_PRESS;
        if (tabPressed && !tabWasPressed) {
            g_pickMode = !g_pickMode;
            glfwSetInputMode(window, GLFW_CURSOR, g_pickMode ? GLFW_CURSOR_NORMAL : GLFW_CURSOR_DISABLED);
            if (!g_pickMode) g_firstMouse = true;  // Look 모드로 복귀 시 누적된 델타로 시점이 튀는 것 방지
            std::fprintf(stderr, g_pickMode ? "-- Pick 모드: 클릭해서 오브젝트 선택 --\n"
                                             : "-- Look 모드: 마우스로 시점 회전 --\n");
        }
        tabWasPressed = tabPressed;

        // V: BVH 와이어프레임 On/Off, [ ]: 표시할 depth 조절, B: 성능 비교 벤치마크 실행
        bool vPressed = glfwGetKey(window, GLFW_KEY_V) == GLFW_PRESS;
        if (vPressed && !vWasPressed) {
            g_showBVH = !g_showBVH;
            std::fprintf(stderr, "BVH 시각화: %s (depth=%d)\n", g_showBVH ? "ON" : "OFF", g_bvhVisDepth);
        }
        vWasPressed = vPressed;

        bool lBracketPressed = glfwGetKey(window, GLFW_KEY_LEFT_BRACKET) == GLFW_PRESS;
        if (lBracketPressed && !lBracketWasPressed && g_bvhVisDepth > 0) {
            --g_bvhVisDepth;
            std::fprintf(stderr, "BVH 시각화 depth: %d\n", g_bvhVisDepth);
        }
        lBracketWasPressed = lBracketPressed;

        bool rBracketPressed = glfwGetKey(window, GLFW_KEY_RIGHT_BRACKET) == GLFW_PRESS;
        if (rBracketPressed && !rBracketWasPressed && g_bvhVisDepth < maxBvhDepth) {
            ++g_bvhVisDepth;
            std::fprintf(stderr, "BVH 시각화 depth: %d\n", g_bvhVisDepth);
        }
        rBracketWasPressed = rBracketPressed;

        bool bPressed = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;
        if (bPressed && !bWasPressed) {
            g_benchmarkRequested = true;
        }
        bWasPressed = bPressed;

        bool fPressed = glfwGetKey(window, GLFW_KEY_F) == GLFW_PRESS;
        if (fPressed && !fWasPressed) {
            g_frustumTestRequested = true;
        }
        fWasPressed = fPressed;

        if (g_benchmarkRequested) {
            g_benchmarkRequested = false;
            Benchmark::runBVHComparison();  // 프레임 하나 멈추더라도 stderr로 결과 확인하는 용도라 무관
        }

        if (!g_pickMode) {
            camera.processKeyboard(window, deltaTime);
        }

        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // 부모가 회전하면 로컬 오프셋만큼 떨어진 자식이 worldMatrix()로 함께 도는 것 = 공전.
        // 각자 자기 축(rotation.y)도 돌려서 자전까지 겹쳐 보이게 함.
        sun->rotation.y = glm::degrees(currentFrame) * 0.5f;
        earth->rotation.y = glm::degrees(currentFrame) * 2.0f;
        moon->rotation.y = glm::degrees(currentFrame) * 4.0f;

        glm::mat4 view = camera.viewMatrix();

        if (g_frustumTestRequested) {
            g_frustumTestRequested = false;

            // clip = projection * (view * worldPos) 이니, Frustum도 그 순서를 그대로 맞춰서 뽑아야 함
            Frustum frustum = Frustum::fromViewProjection(projection * view);

            std::fprintf(stderr, "\n-- Frustum Plane 판정 (Inside=시야 안, Outside=시야 밖, Intersect=경계에 걸침) --\n");
            for (const auto& obj : scene.objects()) {
                glm::vec3 worldCenter = glm::vec3(obj->worldMatrix() * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f));
                bool centerInside = frustum.containsPoint(worldCenter);

                FrustumTestResult aabbResult = frustum.testAABB(obj->worldAABB());
                const char* aabbStr = aabbResult == FrustumTestResult::Outside ? "Outside"
                                     : aabbResult == FrustumTestResult::Inside ? "Inside" : "Intersect";

                std::fprintf(stderr, "  %-6s center=%-7s(%.2f,%.2f,%.2f)  worldAABB=%s\n",
                    obj->name.c_str(), centerInside ? "Inside" : "Outside",
                    worldCenter.x, worldCenter.y, worldCenter.z, aabbStr);
            }
            std::fprintf(stderr, "-- 판정 종료 --\n\n");
        }

        if (g_pickRequested) {
            g_pickRequested = false;

            double cursorX, cursorY;
            glfwGetCursorPos(window, &cursorX, &cursorY);
            Ray worldRay = Picking::screenPointToRay(cursorX, cursorY, 1280, 720, view, projection);

            // Scene의 오브젝트마다 Ray를 각자의 worldMatrix 역행렬로 로컬 공간으로 옮겨 검사하고,
            // 그중 World 공간 기준으로 가장 가까운 히트를 고른다. (오브젝트마다 scale이 달라
            // local t를 그대로 비교하면 안 되고, worldPoint까지 변환한 뒤 거리로 비교해야 함)
            SceneObject* bestObject = nullptr;
            int bestTriangleIndex = -1;
            glm::vec3 bestWorldPoint(0.0f);
            float bestWorldT = std::numeric_limits<float>::max();

            for (const auto& obj : scene.objects()) {
                glm::mat4 model = obj->worldMatrix();
                glm::mat4 invModel = glm::inverse(model);
                glm::vec3 localOrigin = glm::vec3(invModel * glm::vec4(worldRay.origin, 1.0f));
                glm::vec3 localDir = glm::normalize(glm::vec3(invModel * glm::vec4(worldRay.direction, 0.0f)));
                Ray localRay(localOrigin, localDir);

                RayHit hit = bvh.intersect(localRay, mesh.triangles());
                if (!hit.hit) continue;

                glm::vec3 localPoint = localRay.origin + hit.t * localRay.direction;
                glm::vec3 worldPoint = glm::vec3(model * glm::vec4(localPoint, 1.0f));
                float worldT = glm::length(worldPoint - worldRay.origin);

                if (worldT < bestWorldT) {
                    bestWorldT = worldT;
                    bestObject = obj.get();
                    bestTriangleIndex = hit.triangleIndex;
                    bestWorldPoint = worldPoint;
                }
            }

            if (bestObject) {
                std::fprintf(stderr, "Pick hit: object=%s triangle[%d] worldPoint(%.2f, %.2f, %.2f)\n",
                    bestObject->name.c_str(), bestTriangleIndex, bestWorldPoint.x, bestWorldPoint.y, bestWorldPoint.z);
            } else {
                std::fprintf(stderr, "Pick miss\n");
            }
        }

        shader.use();
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        for (const auto& obj : scene.objects()) {
            shader.setMat4("model", obj->worldMatrix());
            obj->mesh->draw();
        }

        if (g_showBVH) {
            // BVH는 mesh 로컬 공간 트리라, 화면에 그리려면 각 노드 AABB를 오브젝트마다 worldMatrix로 옮겨야 함
            std::vector<glm::vec3> lines;
            std::vector<AABB> boxes = bvh.collectAABBsAtDepth(g_bvhVisDepth);
            for (const auto& obj : scene.objects()) {
                for (const AABB& b : boxes) {
                    addBoxWireframe(lines, b, obj->worldMatrix());
                }
            }

            debugShader.use();
            debugShader.setMat4("view", view);
            debugShader.setMat4("projection", projection);
            debugShader.setVec3("color", glm::vec3(0.2f, 1.0f, 0.4f));

            // depth 0 박스는 큐브 표면과 딱 맞물려서 depth test로 가려지므로(z-fighting), 항상 위에 그림
            glDisable(GL_DEPTH_TEST);
            bvhDebugDraw.setLines(lines);
            bvhDebugDraw.draw();
            glEnable(GL_DEPTH_TEST);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
