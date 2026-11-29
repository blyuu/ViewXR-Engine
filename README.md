# ViewXR Engine

VR 관찰 연구를 위한 C++20 데스크톱 소프트웨어입니다. Windows와 macOS에서 동일한 OBJ 모델 관찰, 시선 히트 샘플링, 히트맵, 좌표 비교 흐름을 제공하도록 GLFW, OpenGL, Dear ImGui로 구성했습니다. 연구자가 장비 없이 입력과 분석 과정을 살펴볼 수 있도록 가상 HMD 시선 모드를 포함합니다.

![ViewXR 작업 화면](docs/images/prototype-preview.png)

## 구현 기능

| 영역 | 동작 |
| --- | --- |
| 모델 로딩 | OBJ 정점, UV, 면 인덱스를 검증하고 다각형을 삼각형으로 분해. 기본 샘플 외의 OBJ는 경로 입력 또는 드롭으로 열기 |
| 3D 작업 화면 | 카메라 이동, 회전, 확대와 Hierarchy, Inspector, Project, Console 패널 |
| 시선 샘플링 | 모니터 중심 레이 또는 yaw, pitch 오프셋을 적용한 가상 HMD 레이와 메시의 가장 가까운 교차점 계산 |
| 히트맵 | 히트 위치 주변 정점에 거리 가중치를 누적하고 화면에 표시 또는 초기화 |
| 좌표 비교 | Monitor와 Virtual VR의 최신 히트 좌표, 차이 벡터, 유클리드 거리 표시 |
| 기록 | 시각, 모드, 삼각형 번호, XYZ 좌표를 Console과 CSV에 기록 |

![가상 VR 좌표 비교](docs/images/virtual-vr-comparison.png)

Virtual VR은 소프트웨어 시선 시뮬레이션입니다. 화면의 `VR device: not connected`는 이 버전에 XR 하드웨어 어댑터가 없음을 뜻하며, 실제 기기 연결 여부를 탐지하거나 눈 추적 데이터를 수집하지 않습니다. 좌표와 거리는 중심 이동 및 크기 정규화를 거친 메시 공간의 값입니다.

## 빌드 및 실행

CMake 3.20 이상, C++20 컴파일러, OpenGL 개발 환경이 필요합니다. GLFW, Dear ImGui, stb 소스와 각 라이선스는 [`third_party/`](third_party/README.md)에 포함되어 있습니다.

Windows, MinGW:

```powershell
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 8
ctest --test-dir build --output-on-failure
.\build\viewxr.exe
```

macOS, Xcode Command Line Tools 설치 후:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 8
ctest --test-dir build --output-on-failure
./build/viewxr
```

기본 실행 시 `assets/sample.obj`를 엽니다. 같은 이름의 PNG는 Inspector에서 `UV texture`를 활성화하면 표시됩니다. `--screenshot <output.png>`로 현재 화면을, `--demo-screenshot <output.png>`로 모니터와 가상 VR 샘플을 포함한 화면을 저장할 수 있습니다.

## 관찰 절차

1. 마우스 오른쪽 드래그로 카메라를 회전하고 휠로 확대하거나 WASD로 이동합니다.
2. `V` 또는 `Sample`로 모니터 시선의 메시 히트를 기록합니다.
3. `Virtual VR` 또는 Space를 눌러 가상 시선 모드로 바꿉니다. yaw, pitch를 조절한 뒤 다시 샘플링합니다.
4. Inspector에서 두 모드의 최근 좌표와 차이를 확인하고 `Export CSV`로 `samples.csv`를 저장합니다.

## 저장소 구조

```text
ViewXR-Engine/
├── src/
│   ├── core/                # OBJ 파싱, 레이 교차, 히트맵, 좌표 비교, CSV
│   └── app/                 # 창, 렌더링, 입력, 패널, 공통 UI 스타일
├── tests/                   # 분석 코어의 CTest 실행 파일
├── assets/                  # 기본 연구 샘플 메시와 선택적 이미지
├── docs/
│   ├── ARCHITECTURE.md      # 데이터 흐름과 설계 설명
│   └── images/              # 실제 앱 화면
├── third_party/             # GLFW, Dear ImGui, 필요한 stb 헤더
├── CMakeLists.txt
└── .gitignore
```

분석 코어는 UI와 분리되어 있으며, [설계 문서](docs/ARCHITECTURE.md)에 입력부터 CSV까지의 처리 순서를 정리했습니다. `ctest`는 레이 교차, 가상 시선 오프셋, 히트맵 누적과 초기화, OBJ UV, 좌표 비교, CSV 출력을 검사합니다.

## 라이선스와 자산

GLFW, Dear ImGui, stb의 라이선스는 각 `third_party` 디렉터리에 있습니다. `assets/sample.obj`와 `assets/sample.png`는 연구용 샘플 자산입니다. 프로젝트 전체 라이선스는 아직 지정하지 않았습니다.
