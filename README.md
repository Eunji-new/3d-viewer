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

## 빌드
```
cmake -S . -B build
cmake --build build
./build/viewer
```
