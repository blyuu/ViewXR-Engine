# Architecture

## Processing path

```text
OBJ file → parsed vertices / UVs / triangles → centered, normalized mesh
                                              ↓
GLFW input → camera or virtual gaze ray → nearest ray-triangle hit
                                              ↓
                         heat accumulation + GazeSample
                                              ↓
                 viewport / comparison panel / CSV export
```

`src/core/core.hpp` and `core.cpp` contain the analysis operations without GLFW, OpenGL, or Dear ImGui dependencies. The OBJ loader validates indices, triangulates polygon faces and normalizes the mesh around its bounding-box center using its longest dimension. This keeps differently sized samples usable with the same camera and heat radius. Reported positions are normalized mesh coordinates, not physical measurements.

`Mesh::intersect()` checks the ray against triangles and keeps the closest valid hit. `Mesh::stamp()` distributes heat to nearby vertices by distance, allowing the renderer to show cumulative attention without editing the original model. `make_virtual_gaze_ray()` derives a direction from head forward and yaw/pitch offsets. `compare_latest()` selects the most recent Monitor and Virtual VR samples and computes their delta and Euclidean distance. `export_csv()` writes the recorded samples for external analysis.

## Desktop application

`src/app/main.cpp` uses GLFW for window creation and input, OpenGL for the viewport, and Dear ImGui for the editor panels. `src/app/ui_style.cpp` centralizes neutral gray colors, compact spacing, platform fonts, and a common 16px icon drawing system. The app and analysis core are separate CMake targets so geometry and CSV behavior can be tested without opening a graphics window.

The current Virtual VR mode generates a software ray. It does not read an XR device or eye-tracking SDK. Two modes use the same intersection and recording pipeline, making their latest coordinates directly comparable in normalized mesh space.

## Verification

`tests/core_tests.cpp` is registered with CTest. It checks a known cube intersection distance, virtual gaze offset, heat accumulation and clearing, OBJ UV parsing, latest-sample comparison, and CSV coordinate output. The optional `--demo-screenshot` run produces a capture with one sample from each mode.
