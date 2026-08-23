#include "Benchmark.h"

#include <chrono>
#include <cstdio>
#include <random>
#include <vector>

#include <glm/glm.hpp>

#include "geometry/BVH.h"
#include "geometry/Ray.h"
#include "geometry/Triangle.h"

namespace {

// 정육면체(cube.obj, 12개) 같은 작은 메시로는 BVH가 훑을 것도 없어서 이점이 안 보이므로,
// 넓은 영역에 흩뿌린 작은 삼각형들로 삼각형 수가 큰 케이스를 합성해 비교한다.
std::vector<Triangle> generateRandomTriangles(int count, float extent, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> centerDist(-extent, extent);
    std::uniform_real_distribution<float> offsetDist(-0.05f, 0.05f);

    std::vector<Triangle> triangles;
    triangles.reserve(count);
    for (int i = 0; i < count; ++i) {
        glm::vec3 c(centerDist(rng), centerDist(rng), centerDist(rng));
        glm::vec3 a = c + glm::vec3(offsetDist(rng), offsetDist(rng), offsetDist(rng));
        glm::vec3 b = c + glm::vec3(offsetDist(rng), offsetDist(rng), offsetDist(rng));
        glm::vec3 d = c + glm::vec3(offsetDist(rng), offsetDist(rng), offsetDist(rng));
        triangles.emplace_back(a, b, d);
    }
    return triangles;
}

// 바깥쪽 구 표면의 무작위 점에서 원점 근처를 향해 쏘는 Ray들 — 흩뿌린 삼각형 영역을 관통하게 함
std::vector<Ray> generateRandomRays(int count, float extent, unsigned seed) {
    std::mt19937 rng(seed);
    std::uniform_real_distribution<float> dirDist(-1.0f, 1.0f);

    std::vector<Ray> rays;
    rays.reserve(count);
    for (int i = 0; i < count; ++i) {
        glm::vec3 origin(dirDist(rng), dirDist(rng), dirDist(rng));
        origin = glm::normalize(origin) * extent * 2.0f;
        glm::vec3 target(dirDist(rng) * extent, dirDist(rng) * extent, dirDist(rng) * extent);
        glm::vec3 dir = glm::normalize(target - origin);
        rays.emplace_back(origin, dir);
    }
    return rays;
}

struct TimingResult {
    double totalMs;
    int hitCount;
};

TimingResult timeBruteForce(const std::vector<Ray>& rays, const std::vector<Triangle>& triangles) {
    int hits = 0;
    auto start = std::chrono::high_resolution_clock::now();
    for (const Ray& ray : rays) {
        if (BVH::bruteForceIntersect(ray, triangles).hit) ++hits;
    }
    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    return { ms, hits };
}

TimingResult timeBVH(const std::vector<Ray>& rays, const BVH& bvh, const std::vector<Triangle>& triangles) {
    int hits = 0;
    auto start = std::chrono::high_resolution_clock::now();
    for (const Ray& ray : rays) {
        if (bvh.intersect(ray, triangles).hit) ++hits;
    }
    auto end = std::chrono::high_resolution_clock::now();
    double ms = std::chrono::duration<double, std::milli>(end - start).count();
    return { ms, hits };
}

void runOneCase(int triangleCount, int rayCount, float extent) {
    std::vector<Triangle> triangles = generateRandomTriangles(triangleCount, extent, /*seed=*/1234);
    std::vector<Ray> rays = generateRandomRays(rayCount, extent, /*seed=*/5678);
    BVH bvh(triangles);

    TimingResult brute = timeBruteForce(rays, triangles);
    TimingResult tree = timeBVH(rays, bvh, triangles);

    double speedup = brute.totalMs / tree.totalMs;
    std::fprintf(stderr,
        "triangles=%-6d rays=%-5d | BruteForce %8.3fms (hit %d) | BVH(depth=%d) %8.3fms (hit %d) | speedup x%.2f\n",
        triangleCount, rayCount, brute.totalMs, brute.hitCount, bvh.depth(), tree.totalMs, tree.hitCount, speedup);
}

}  // namespace

void Benchmark::runBVHComparison() {
    std::fprintf(stderr, "\n-- BVH vs Brute Force 성능 비교 (Ray %d개, 삼각형 수를 늘려가며) --\n", 2000);
    runOneCase(12, 2000, 2.0f);        // cube.obj와 같은 규모 — 기준선
    runOneCase(100, 2000, 5.0f);
    runOneCase(1000, 2000, 10.0f);
    runOneCase(10000, 2000, 20.0f);
    runOneCase(100000, 2000, 40.0f);
    std::fprintf(stderr, "-- 비교 종료 --\n\n");
}
