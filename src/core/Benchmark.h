#pragma once

// 삼각형 개수를 늘려가며 Brute Force 선형 탐색 vs BVH Traversal의
// Ray 탐색 성능을 비교하고 결과를 stderr에 출력한다.
namespace Benchmark {
    void runBVHComparison();
}
