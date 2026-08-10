# 3D Viewer

C++ 대용량 3D Viewer, 0~6개월 로드맵의 실습 프로젝트.

## Month 01 목표
3D 파일 로드 → Mesh 생성 → AABB 계산 → Camera 이동 → 모델 출력

## 1주차: 프로젝트 뼈대
- [x] CMake 프로젝트 구성 (GLFW FetchContent)
- [x] core / geometry / renderer / scene / io 폴더 구성
- [x] Window 생성 및 빈 화면 출력

## 빌드
```
cmake -S . -B build
cmake --build build
./build/viewer
```
