# 3D Viewer

C++ 대용량 3D Viewer, 0~6개월 로드맵의 실습 프로젝트.

## Month 01 목표
3D 파일 로드 → Mesh 생성 → AABB 계산 → Camera 이동 → 모델 출력

## 1주차: 프로젝트 뼈대
- [x] CMake 프로젝트 구성 (GLFW FetchContent)
- [x] core / geometry / renderer / scene / io 폴더 구성
- [x] Window 생성 및 빈 화면 출력

## 2주차: 셰이더 파이프라인 & 첫 도형 렌더링
- [x] OpenGL context를 3.2 core profile로 전환 (macOS는 GLAD 없이 `<OpenGL/gl3.h>`로 core 함수 사용)
- [x] `src/renderer/Shader` — GLSL 컴파일/링크 + 에러 체크를 감싼 클래스
- [x] VBO/VAO/EBO로 정점 데이터 업로드 및 draw call
- [x] 인덱스(EBO) 기반 사각형 렌더링 성공

## 3주차: GLM & Model/View/Projection
- [x] GLM 라이브러리 도입 (GLFW와 동일한 FetchContent 패턴)
- [x] `Shader::setMat4` — uniform 행렬을 GPU로 전달하는 함수
- [x] vertex 셰이더에서 `projection * view * model` 적용
- [x] 회전(Model) + 카메라(View) + 원근 투영(Projection)으로 입체감 확인

## 4주차: 카메라 이동
- [x] `src/core/Camera` — position/front/up/right + yaw/pitch 기반 자유 카메라
- [x] WASD 키보드 이동 (`glfwGetKey` 폴링 + deltaTime 기반 속도)
- [x] 마우스로 시선 회전 (yaw/pitch → front 벡터, pitch ±89도 clamp)
- [x] `GLFW_CURSOR_DISABLED`로 FPS 스타일 마우스 캡처, ESC로 종료

## 5주차: Mesh 자료구조
- [x] `src/geometry/Mesh` — 정점/인덱스 + VAO/VBO/EBO + draw()를 캡슐화한 클래스 (RAII로 생성/소멸 자동 관리)
- [x] `Vertex` 구조체로 정점 데이터에 의미 부여 (추후 normal/uv 확장 대비)
- [x] `main.cpp`에서 수동 VAO/VBO/EBO 코드를 `Mesh` 사용으로 교체

## 6주차: OBJ 파일 로더
- [x] `src/io/ObjLoader` — `.obj` 텍스트 파싱 (`v` 정점, `f` 삼각형 face)
- [x] `f` 줄의 `1`, `1/2`, `1//3`, `1/2/3` 형식 모두 지원 (슬래시 앞 위치 인덱스만 사용)
- [x] OBJ의 1-based 인덱스 → 0-based로 변환
- [x] `assets/cube.obj` 로드해서 `Mesh`로 렌더링, `glEnable(GL_DEPTH_TEST)`로 입체 정상 표시

## 7주차: AABB 계산
- [x] `src/geometry/AABB` — min/max로 표현하는 축 정렬 바운딩 박스, `center()`/`size()` 제공
- [x] `Mesh` 생성자에서 정점을 한 번 순회하며 `glm::min`/`glm::max`로 계산 (O(n), 로딩 시 1회)
- [x] `mesh.aabb()`로 조회 가능, 콘솔 출력으로 큐브 범위(-0.5~0.5) 검증 완료

**Month 01 로드맵 완주** — 3D 파일 로드 → Mesh 생성 → AABB 계산 → Camera 이동 → 모델 출력, 전부 완료.

## 8주차: SceneObject (Month 02 시작)
- [x] `src/scene/SceneObject` — Mesh 포인터(비소유) + position/rotation/scale, `modelMatrix()` 조립
- [x] `worldAABB()` — 로컬 AABB 8개 꼭짓점을 modelMatrix로 변환해 월드 공간 AABB 계산
- [x] `main.cpp`를 `std::vector<SceneObject>` 순회 방식으로 변경 (오브젝트 여러 개 확장 가능한 구조)

## Month 02 목표
Mesh 구조 이해 → Triangle 단위 처리 → BVH 생성 → Ray Traversal → BVH 시각화

**Success Condition**: 내 Viewer에서 BVH를 생성하고, 마우스로 모델을 클릭했을 때 BVH Traversal로 Triangle/Object를 찾고 탐색 성능을 비교할 수 있다.

이번 달엔 Octree·KD-tree·Mesh Simplification·LOD 등은 하지 않는다 — BVH 하나를 직접 구현하고 제대로 이해하는 데 집중한다 (공부 30% / 구현 70%).

### 2개월차 1주차: Mesh 구조 이해
- [x] Vertex/Edge/Face 개념 정리, Index Buffer와 Triangle 구성 이해
- [x] Normal/Winding 확인 — `assets/cube.obj`는 실제로 CW로 감겨있음 (지금은 backface culling/lighting 미사용이라 안 보임)
- [x] `src/geometry/Triangle` 추가 — v0/v1/v2, centroid, AABB를 가진 구조체
- [x] `Mesh`에 CPU-side `vertices`/`indices` 보관 + 생성자에서 `Triangle` 목록 생성 (`triangles()`로 조회)
- [x] Triangle별 AABB 계산 — 큐브 검증: 삼각형 12개, 각 AABB가 해당 면에 눌린(flat) 박스로 출력됨

### 2개월차 2주차: BVH 직접 구현
- [x] `src/geometry/BVH` — `BVHNode`(AABB + left/right 또는 triangleIndices) 구조 정의
- [x] 가장 긴 축 기준으로 centroid 정렬 후 median split으로 Triangle을 좌/우로 분할
- [x] 재귀적으로 BVH Tree 생성, Leaf 조건(삼각형 개수 ≤ `maxLeafTriangles`, 기본값 4)
- [x] 큐브로 검증: 삼각형 12개 → depth 3, node 7개(leaf 4개 × 3개씩) 트리 정상 생성 확인

### 2개월차 3주차: Ray Intersection
- [x] `src/geometry/Ray` — origin/direction Ray 구조체
- [x] `AABB::intersect` — Slab method로 Ray vs AABB 교차 검사
- [x] `Triangle::intersect` — Möller–Trumbore로 Ray vs Triangle 교차(t/u/v) 계산
- [x] `BVH::intersect` — 재귀 Traversal, AABB 미스 시 서브트리 스킵 + 이미 찾은 것보다 먼 박스는 진입 안 함(가지치기)
- [x] `src/core/Picking` — 화면 좌표 → NDC → `inverse(projection*view)` 역투영으로 월드 Ray 생성
- [x] Mouse Picking 연결 — `TAB`으로 Look 모드(시점 회전)/Pick 모드(커서 클릭) 전환, 클릭 시 오브젝트 로컬 공간으로 Ray를 변환해 회전 중에도 정확히 피킹

### 2개월차 4주차: BVH 시각화 + 성능 비교
- [x] `src/renderer/DebugDraw` — 색상 하나로 그리는 GL_LINES 렌더러 (AABB 와이어프레임용)
- [x] `BVH::collectAABBsAtDepth` — 지정한 depth의 노드 AABB들을 모음 (그 전에 leaf가 나오면 leaf도 포함)
- [x] `V`로 BVH AABB 와이어프레임 On/Off, `[` `]`로 표시할 depth 조절 — 오브젝트가 회전해도 매 프레임 modelMatrix로 박스를 다시 변환해서 그림
- [x] `BVH::bruteForceIntersect` — BVH 없이 모든 Triangle을 선형 순회하는 기준선 구현
- [x] `src/core/Benchmark` — `B` 키로 실행, 삼각형 12~100,000개 케이스에서 Ray 2000개를 브루트포스/BVH 각각으로 쏴서 시간 비교 (cube.obj는 12개뿐이라 무작위로 흩뿌린 삼각형 세트를 합성해 규모를 키움)
- [x] README에 성능 결과 기록 (아래 표)

**성능 비교 결과** (Ray 2,000개 기준, Apple Silicon, Release 빌드 아님):

| 삼각형 수 | Brute Force | BVH | Speedup |
|---|---|---|---|
| 12 (cube.obj 규모) | 1.5ms | 1.2ms | x1.30 |
| 100 | 11.9ms | 5.6ms | x2.13 |
| 1,000 | 118.3ms | 14.6ms | x8.08 |
| 10,000 | 1,211.7ms | 35.0ms | x34.61 |
| 100,000 | 12,035.8ms | 79.0ms | x152.27 |

Brute Force는 삼각형 수에 비례해 선형으로 느려지고(O(n)), BVH는 트리 depth(log n)만큼만 내려가며 가지치기하므로 훨씬 완만하게 증가한다. 삼각형이 적을 땐(cube.obj의 12개) BVH를 만들고 순회하는 오버헤드가 이점을 거의 상쇄해서 차이가 크지 않지만(x1.3), 삼각형이 늘어날수록 격차가 기하급수적으로 벌어진다(10만 개에서 x152) — Success Condition에서 요구한 "탐색 성능 비교"가 실측으로 확인됨.

## Month 03 목표
Scene 구조화 → Frustum 추출 → Frustum Culling → 성능 측정/시각화

**Success Condition**: Scene에 수백 개 오브젝트를 배치했을 때 Frustum 밖 오브젝트는 그려지지 않고, Culling On/Off의 FPS·Draw Call 차이를 비교해서 보여줄 수 있다.

이번 달도 Occlusion Culling 실제 구현·LOD·GPU-driven Culling은 동시에 시작하지 않는다 — Frustum Culling을 직접 구현하고 성능 차이를 측정하는 데 집중한다 (공부 30% / 구현 70%).

### 3개월차 1주차: Scene 구조화
- [x] `SceneObject`에 `parent`/`children`(비소유) 추가 — Transform Hierarchy
- [x] `SceneObject::worldMatrix()` — 부모 체인을 따라 `modelMatrix()`를 누적 (Local → World), 기존 `modelMatrix()`는 부모 기준 Local 행렬로 남김
- [x] `Scene` 클래스 — `std::vector<std::unique_ptr<SceneObject>>`로 소유, `addObject(mesh, parent, position, rotation, scale, name)`으로 등록
  - `unique_ptr`로 담은 이유: `vector`가 재할당돼도 `unique_ptr`가 가리키는 실제 객체 주소는 안 바뀌어서, 서로를 가리키는 parent/children 포인터가 안전함
- [x] Solar System 데모로 검증 — `sun`(root) → `earth`(child) → `moon`(grandchild), 각자 로컬 오프셋은 고정하고 부모만 회전시켜서 자식이 자동으로 공전하는 걸 확인 (Local→World 누적이 실제로 도는 것으로 눈에 보임)
- [x] Pick/BVH 시각화를 `objects[0]` 하나가 아니라 `scene.objects()` 전체 순회로 확장 — Pick은 오브젝트마다 scale이 달라 로컬 t를 그대로 비교할 수 없어서, worldPoint까지 변환한 뒤 World 공간 거리로 가장 가까운 히트를 고름

**완료 조건 확인**: 여러 오브젝트(sun/earth/moon)를 Scene 단위로 관리하고, 이름으로 구분해서 각각 피킹·BVH 시각화가 개별 worldMatrix 기준으로 정확히 동작함을 확인.

### 3개월차 2주차: Frustum 추출
- [x] `src/geometry/Frustum.h` — `Plane`(normal + d, `signedDistance`) + `Frustum`(평면 6개) 구조체 정의
- [x] `Frustum::fromViewProjection` — Projection*View 결합 행렬에서 Gribb & Hartmann 방식으로 6개 평면 방정식 추출
  - **버그와 수정**: 처음엔 GLM의 `m[i]`(열 우선 저장이라 i번째 "열")를 그대로 썼는데, 이 알고리즘은 실제로 행(row) 조합이 필요해서 전부 틀린 평면이 나왔음. `glm::row(m, i)`로 바꿔서 해결 — `<glm/gtc/matrix_access.hpp>` 정밀 테스트(원점 view, fovy=90/aspect=1/near=1/far=10)로 Inside/Outside/Intersect 세 케이스가 이론값과 정확히 일치하는 것까지 확인
- [x] `Plane::signedDistance` — 점이 평면 안쪽으로 얼마나 들어와 있는지, `Frustum::containsPoint` — 점이 6개 평면 전부 안쪽인지 판정
- [x] `Frustum::testAABB` — 평면마다 "가장 유리한 꼭짓점(p-vertex)"/"가장 불리한 꼭짓점(n-vertex)"만 봐서 Outside/Inside/Intersect 판정 (8개 꼭짓점 다 안 봐도 됨)
- [x] `F` 키로 Scene의 모든 오브젝트를 현재 카메라 Frustum 기준으로 판정해 콘솔에 출력 — 카메라를 돌려서 오브젝트가 시야 밖으로 나가면 Outside로 바뀌는 것 확인

**완료 조건 확인**: 카메라의 View/Projection 행렬로부터 Frustum을 6개 Plane으로 정확히 표현하고, 점/AABB가 그 안에 있는지 판정 가능함을 확인. (아직 실제 Culling — Draw Call 스킵 — 은 다음 주차)

## 조작법
- `W` `A` `S` `D` — 이동 (Look 모드)
- 마우스 — 시선 회전 (Look 모드)
- `TAB` — Look 모드 ↔ Pick 모드 전환
- 좌클릭 (Pick 모드) — 커서 위치로 Ray를 쏴서 오브젝트 피킹, 콘솔에 결과 출력
- `V` — BVH AABB 와이어프레임 표시 On/Off
- `[` `]` — 와이어프레임으로 표시할 BVH depth 조절
- `B` — Brute Force vs BVH 성능 비교 벤치마크 실행 (콘솔에 결과 출력)
- `F` — 현재 카메라 Frustum 기준으로 Scene의 모든 오브젝트를 Inside/Outside/Intersect 판정 (콘솔에 결과 출력)
- `ESC` — 종료

## 빌드
```
cmake -S . -B build
cmake --build build
./build/viewer
```
