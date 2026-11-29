# Third-party source

The project builds from the vendored source under this directory. No package manager or network fetch is required at CMake configure time.

| Directory | Purpose | License file |
| --- | --- | --- |
| `glfw/` | Window creation and input | [`glfw/LICENSE.md`](glfw/LICENSE.md) |
| `imgui/` | Editor panels and widgets | [`imgui/LICENSE.txt`](imgui/LICENSE.txt) |
| `stb/` | PNG decoding and screenshot writing | [`stb/LICENSE`](stb/LICENSE) |

Only the two stb headers used by the application are included. Upstream notices remain in their source files. These dependencies are separate from the project's own source and retain their respective licenses.
