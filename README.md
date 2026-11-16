# Epicycles Fourier Visualizer

中文名：傅里叶旋转向量可视化程序。

A C++ Fourier drawing program that animates epicycles / phasors. Each circle radius comes from a Fourier amplitude, angular speed comes from its frequency, and starting angle comes from phase. The final endpoint acts as a brush that redraws a waveform or 2D path.

这是一个用 C++ 写的傅里叶绘图程序，会用一串首尾相连的旋转圆和旋转向量来重画波形或二维路径。每个圆的半径来自傅里叶结果中的振幅，旋转速度来自频率，初始角度来自相位。最后一个向量的末端会像画笔一样移动，并在屏幕上留下轨迹。

## Build

## 构建 / 编译

```powershell
cmake -S . -B build
cmake --build build --config Release
```

如果你使用 vcpkg 安装 SFML，可以使用下面这条配置命令：

```powershell
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
```

The math tests do not require SFML:

数学测试不需要 SFML：

```powershell
.\build\Release\fourier_tests.exe
```

The graphical visualizer requires SFML 2.5 or newer to be discoverable by CMake. When SFML is available, run:

图形窗口程序需要 CMake 能找到 SFML 2.5 或更高版本。SFML 可用后，运行：

```powershell
.\build\Release\epicycles.exe
```

## CSV Input

## CSV 输入文件

Place an optional file at `data/input.csv`, then press `L` inside the app.

如果想导入自己的路径或波形，把文件放到 `data/input.csv`，然后在程序窗口里按 `L`。

Supported formats:

支持两种格式：

```csv
y
0
1
0
-1
```

上面这种单列格式会被当成一维时域波形。

```csv
x,y
0,0
2,0
2,2
0,2
```

上面这种两列格式会被当成二维路径点。

## Controls

## 操作按键

- `Space`: pause or resume
- `Space`：暂停或继续
- `Left` / `Right`: switch built-in examples
- `Left` / `Right`：切换内置示例
- `Up` / `Down`: change vector count
- `Up` / `Down`：增加或减少旋转向量数量
- `[` / `]`: change animation speed
- `[` / `]`：调慢或调快动画速度
- `C`: show or hide circles
- `C`：显示或隐藏圆
- `V`: show or hide vector arms
- `V`：显示或隐藏向量线
- `T`: show or hide trace
- `T`：显示或隐藏画笔轨迹
- `R`: reset animation
- `R`：重置动画
- `L`: load `data/input.csv`
- `L`：读取 `data/input.csv`
- `Escape`: quit
- `Escape`：退出程序

## Beginner Steps on Windows

## Windows 新手运行步骤

1. Install Visual Studio Community and select `Desktop development with C++`.
2. Install Git for Windows.
3. Open `Developer PowerShell for VS 2022`.
4. Run these commands:

1. 安装 Visual Studio Community，并勾选 `Desktop development with C++`，中文界面通常叫“使用 C++ 的桌面开发”。
2. 安装 Git for Windows。
3. 打开开始菜单，搜索并打开 `Developer PowerShell for VS 2022`。
4. 复制下面的命令，一行一行粘贴并回车：

```powershell
cd C:\
git clone https://github.com/microsoft/vcpkg.git
cd C:\vcpkg
.\bootstrap-vcpkg.bat
cd C:\Users\heyon\Desktop\CodexLab
cmake -S . -B build -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build build --config Release
.\build\Release\fourier_tests.exe
.\build\Release\epicycles.exe
```


## 本轮修复

详见 [FIXES.md](FIXES.md)，包含数据保护、运行边界及验证说明。


### 导入与导出

CSV 限制为 2 MiB、4096 个采样点，支持一列 value 或两列 x,y；可有对应表头。坏行、混合列数、NaN/Inf 和超过 ±1e12 的数值会显示行号并拒绝。二次幂点数使用 FFT，其他有界点数使用 DFT。

可以把 CSV 拖到 epicycles.exe 上启动，或运行 `epicycles.exe path/to/input.csv`。按 L 重新读取同一文件，滚轮细调旋转向量数量。运行 `epicycles.exe --screenshot output.png` 导出当前可视化截图。执行 `ctest --test-dir build -C Release --output-on-failure` 运行核心回归；正式图形发布使用 `-DEPICYCLES_REQUIRE_GUI=ON`，缺 SFML 时直接报错。需要 SFML 2.x；3.x API 不兼容。
