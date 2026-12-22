# 随心配 · Chemical Equation Balancing Tool

「随心配」是一个化学方程式配平工具，核心配平算法用 **C++** 实现，配两个前端：

- **桌面端**：Python（tkinter）通过 `ctypes` 调用 C++ 共享库
- **安卓端**：Kotlin + Jetpack Compose **Material 3 + 动态取色（Material You / Monet）**，C++ 内核经 **NDK / JNI** 编进 App

C++ 内核同时提供两个配平模式：

1. **常规配平**：给定反应物 / 生成物，求最小正整数系数（有理数高斯消元求零空间）。
2. **自动配水与氢气（电中性）**：在常规配平基础上，按**电中性原则**自动在任意一侧补上 **H₂O / H₂**，使所有元素与总电荷同时守恒。

---

## 功能

- 支持括号 / 中括号嵌套与下标：`Ca(OH)2`、`Al2(SO4)3`。
- 支持离子电荷：`SO4^2-`、`Fe^3+`、`H+`、`OH-`、`MnO4^-`。
- 自动配水 / 配氢：如 `C2H5OH + O2 -> CO2` → `C2H5OH + 3O2 -> 2CO2 + 3H2O`；
  `C + H2O -> CO` → `C + H2O -> CO + H2`；
  `MnO4^- + Fe^2+ + H+ -> Mn^2+ + Fe^3+` → `MnO4^- + 5Fe^2+ + 8H+ -> Mn^2+ + 5Fe^3+ + 4H2O`。
- 无解 / 电荷不一致时给出明确报错。

---

## 输入约定

| 记法 | 含义 |
| --- | --- |
| ` + `（加号两侧留空格） | 物种之间的分隔符 |
| `->` / `=>` / `=` / `→` | 反应方向 |
| 数字 | 下标，如 `H2O`、`Al2(SO4)3` |
| 输入里带的前导系数 | 会被忽略，按最小整数重新计算 |
| `X^2+` / `X^-` | 带量 / 不带量的电荷（推荐写法） |
| 紧跟的裸 `+` / `-`（如 `H+`、`OH-`） | ±1 电荷 |

> 提示：`H+ + OH- -> H2O` 中，紧贴化学式的 `+`/`-` 是电荷，带空格的 ` + ` 才是物种分隔。

---

## 目录结构

```
src/                 C++ 内核
  core.h             类型定义（Frac / ChargedSpecies / 结果结构）
  balancer.cpp       化学式解析 + 有理数高斯消元 + 自动配水/氢
  c_api.h / c_api.cpp  暴露给 ctypes / JNI 的 C ABI
  main.cpp           命令行自测
  auto_test.cpp      自动配平的开发自测（不进 CI）
app.py               桌面端 Python 前端（tkinter + ctypes）
android/             安卓端（Kotlin + Compose + NDK/JNI）
  app/src/main/jni/    JNI 桥接 + NDK CMake
.github/workflows/
  build.yml          桌面端 CI（Windows + Linux）
  android.yml        安卓端 CI（APK + Release）
```

---

## 构建

### 桌面端（C++ 共享库 + Python）

```bash
# 方式一：CMake
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
# Linux 生成 build/libchembalancer.so，Windows 生成 chembalancer.dll

# 方式二：直接编译（Linux）
g++ -std=c++17 -O2 -shared -fPIC src/balancer.cpp src/c_api.cpp -o build/libchembalancer.so

# 运行图形界面（共享库需与 app.py 同目录，或在 build/ 下）
python3 app.py
```

命令行自测：

```bash
cmake --build build --target chembalancer_cli
./build/chembalancer_cli "H2 + O2 -> H2O"      # -> 2H2 + O2 -> 2H2O
```

### 安卓端

需要 Android SDK + NDK（CI 已配好）。本地：

```bash
cd android
gradle assembleDebug      # 或 ./gradlew，产物在 app/build/outputs/apk/
```

C++ 内核经 NDK 编成 `libchembalancer_jni.so`，已按 **16KB 页对齐**（`-Wl,-z,max-page-size=16384` + `extractNativeLibs=false`），可在 Android 15+ 的 16KB 页设备上运行。

---

## CI / 发行版

`.github/workflows/` 下两个工作流，均在推送到 `main` 时跑：

- **`build.yml`（桌面）**：Windows 用 MSVC `cl` 编 DLL、PyInstaller 打包；Linux 用 CMake + g++ 冒烟测试。
- **`android.yml`（安卓）**：Android SDK + NDK 构建 debug / release APK。

推 **`v*` tag** 时，两个工作流都会创建 / 更新同名 GitHub Release，把产物挂上去：

```bash
git tag v1.1.0
git push origin v1.1.0
```

Release 里会包含：`suixinpei-windows.zip`、`suixinpei-release.apk`、`suixinpei-debug.apk`。

---

## 说明

- C++ 内核是跨端共享的：桌面（ctypes）与安卓（JNI）都直接链接同一套 `src/`，算法只有一份。
- 自动配水/氢仅补充中性的 H₂O / H₂；若给定物种的电荷本身无法配平（只给了阳离子没有阴离子等），会明确报错。
