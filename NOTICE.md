# NOTICE

This product is licensed under the GNU General Public License, version 3 (GPL-3.0-only). The complete text of the GPL-3.0 license is provided in the file `COPYING` or `LICENSE` in the root directory of this distribution.

This product incorporates or depends on the third-party software components listed below. Each component is governed solely by its own license, and the full license text is shipped alongside the component's source code (or in the `licenses/` directory for components that are not bundled in the source tree).

---

## 1. Qt Framework (LGPLv3)

Copyright (C) The Qt Company Ltd.

This product uses the Qt framework, specifically the following modules:

- Core
- Gui
- Network
- Qml
- Quick
- QuickControls2
- QuickDialogs2
- WebSockets
- Bluetooth
- Widgets
- Concurrent

These modules are licensed under the GNU Lesser General Public License, version 3 (LGPLv3).

- License text: [`licenses/LICENSE.LGPLv3`](licenses/LICENSE.LGPLv3)
- Upstream: <https://code.qt.io/cgit/qt/>

The official release builds of this product currently use Qt 6.12.1. The exact Qt version used for any given build is reported by CMake at configure time (see the `Qt6_DIR` entry in `CMakeCache.txt`, or run `qmake -query QT_VERSION`).

---

## 2. JSON for Modern C++ (nlohmann/json) — MIT

Copyright (c) 2013-2023 Niels Lohmann

This product bundles version 3.12.0 of the "JSON for Modern C++" library, distributed as a single header (`json.hpp`). It is licensed under the MIT License.

- Source: [`third_party/nlohmann/include/nlohmann/json.hpp`](third_party/nlohmann/include/nlohmann/json.hpp)
- License: [`third_party/nlohmann/LICENSE.MIT`](third_party/nlohmann/LICENSE.MIT)
- Upstream: <https://github.com/nlohmann/json>

The header is bundled in the source tree and is not downloaded during the build.

---

## 3. miniz — MIT

This product bundles version 3.0.2 of the miniz library, used for reading and writing zip archives (batch import and export of the waveform library). It is licensed under the MIT License.

- Source: [`third_party/miniz/`](third_party/miniz/)
- License: [`third_party/miniz/LICENSE`](third_party/miniz/LICENSE)
- Upstream: <https://github.com/richgel999/miniz>

See [`third_party/miniz/LICENSE`](third_party/miniz/LICENSE) for the full list of copyright holders.

---

## 4. qrcodegen — MIT

Copyright (c) Project Nayuki

This product bundles the C++ implementation of the QR Code generator library, used to render pairing QR codes inside the application. It is licensed under the MIT License.

- Source: [`third_party/qrcodegen/`](third_party/qrcodegen/)
- License: embedded in the copyright and license notice at the top of each source file (`qrcodegen.hpp`, `qrcodegen.cpp`); no separate license file is shipped
- Upstream: <https://github.com/nayuki/QR-Code-generator>

---

## 5. UnityResolve-V3 — MIT

This product bundles `UnityResolve.hpp`, the single-header Unity runtime access layer provided by the UnityResolve-V3 project. It is licensed under the MIT License.

- Source: [`third_party/UnityResolve/UnityResolve.hpp`](third_party/UnityResolve/UnityResolve.hpp), taken from commit `5b3cba740799aaff4acfffc569cc2a0f467efadb` (master)
- License: [`third_party/UnityResolve/LICENSE`](third_party/UnityResolve/LICENSE)
- Upstream: <https://github.com/1992724048/UnityResolve-V3>
- Local modifications: applied on top of commit `5b3cba740799aaff4acfffc569cc2a0f467efadb`; the list is recorded in [`docs/architecture.md`](docs/architecture.md).

The license text is shipped alongside the component in `third_party/UnityResolve/LICENSE`, keeping the upstream file name. Upstream ships that file as an unfilled MIT template with the copyright line left blank, so no copyright holder is asserted here.

---

## 6. GLM — MIT

Copyright (c) 2005 - G-Truc Creation

This product uses OpenGL Mathematics (GLM) 1.0.1 as the math type dependency of UnityResolve-V3: `UnityResolve.hpp` does not compile without it. It is brought in as a git submodule at `third_party/glm` rather than as a vendored copy.

Upstream releases GLM under a dual license, either The Happy Bunny License (a modified MIT License) or the MIT License. This product uses it under the MIT License.

- Source: [`third_party/glm/`](third_party/glm/), a git submodule pinned to commit `0af55ccecd98d4e5a8d1fad7de25ba429d60e863` (tag 1.0.1)
- License: [`third_party/glm/copying.txt`](third_party/glm/copying.txt)
- Upstream: <https://github.com/g-truc/glm.git>

Both license texts ship inside the submodule in `third_party/glm/copying.txt`, each naming the same copyright holder.

---

## 参考实现（不随本产品分发）

`plugins/aliceincradle` 的类、字段与方法名参考了 [sllying/AliceInCradle_X_DGLAB](https://github.com/sllying/AliceInCradle_X_DGLAB)（MIT License，Copyright (c) 2025 SLLYING），该组件不随本产品分发。

---

## License file map

| Component           | License      | Text location                                         |
| ------------------- | ------------ | ----------------------------------------------------- |
| This product itself | GPL-3.0-only | `COPYING` or `LICENSE` (repo root)                    |
| Qt Framework        | LGPLv3       | `licenses/LICENSE.LGPLv3`                             |
| nlohmann/json       | MIT          | `third_party/nlohmann/LICENSE.MIT`                    |
| miniz               | MIT          | `third_party/miniz/LICENSE`                           |
| qrcodegen           | MIT          | embedded in `qrcodegen.hpp` / `qrcodegen.cpp` headers |
| UnityResolve-V3     | MIT          | `third_party/UnityResolve/LICENSE`                    |
| glm                 | MIT          | `third_party/glm/copying.txt`                         |

---

## License scope

Each third-party component listed above is governed solely by its own license. The use of these components does not change the license of the project's own original code.

- The project's own code is licensed under GPL-3.0-only.
- The Qt framework is governed by LGPLv3.
- nlohmann/json, miniz, qrcodegen, UnityResolve-V3, and glm are governed by the MIT License.

You must comply with the terms of each license when distributing this software. For details, refer to the full license texts listed above.

For any questions regarding licensing, please contact the original copyright holders of the respective components.
