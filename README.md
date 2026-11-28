# RoboMaster 视觉作业

任务图片已放在 `assets/`：

- 任务一：`assets/IMG_2190.png`，分别检测蓝色和红色矩形，蓝色目标画黄色框，红色目标画绿色框。
- 任务二：`assets/IMG_2191.jpg`，检测每根装甲板灯条并分别画框。

## 工程结构

- `src/main.cpp`：两项图像处理流程。
- `CMakeLists.txt`：查找并链接 OpenCV。
- `assets/`：作业提供的输入图。
- `outputs/`：程序运行后保存结果图和调试掩膜。

## OpenCV 版本兼容

`CMakeLists.txt` 不指定 `COMPONENTS`，`main.cpp` 用 `__has_include` 判断 `opencv2/geometry/2d.hpp`（该头文件只有 OpenCV 5 提供）。因此 OpenCV 4.x 与 5.x 都能构建。本次验证环境为 MSYS2 UCRT64 + OpenCV 5.0.0。

## Windows 环境（VS Code + MinGW）

建议使用 MSYS2 的 UCRT64 工具链，并在同一个环境中安装 GCC、CMake、Ninja 和 OpenCV。OpenCV 库与编译器运行时需要匹配；不要把一个 MinGW 环境的编译器与另一个环境的 OpenCV 二进制库混用。

1. 从 MSYS2 官方网站安装 MSYS2，默认安装目录可用 `C:\msys64`。
2. 打开 **MSYS2 UCRT64** 终端，运行 `pacman -Syu` 更新；若终端要求关闭并重开，重开 UCRT64 终端后再运行更新命令。
3. 在 UCRT64 终端安装工具链和 OpenCV：

   ```bash
   pacman -S --needed mingw-w64-ucrt-x86_64-toolchain mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-opencv
   ```

4. 在 UCRT64 终端进入本项目并构建：

   ```bash
   cd /e/学校/视觉作业1
   cmake -G Ninja -S . -B build -DOpenCV_DIR=/ucrt64/lib/cmake/opencv5
   cmake --build build
   ```

运行任务一：

```bash
./build/bin/vision_homework.exe task1 assets/IMG_2190.png outputs
```

运行任务二：

```bash
./build/bin/vision_homework.exe task2 assets/IMG_2191.jpg outputs
```

VS Code 可以继续作为编辑器；在集成终端中使用 MSYS2 UCRT64 shell，确保构建和运行时都找到同一套 MinGW/OpenCV 动态库。

程序会写出 `task1_result.png`、`task1_blue_mask.png`、`task1_red_mask.png`、
`task2_result.png` 和 `task2_lightbar_mask.png`。掩膜图用于检查颜色筛选是否把目标分离出来。

## 调参顺序

1. 先查看对应的掩膜图，确认目标像素被选中、背景噪声较少。
2. 再查看结果图，检查矩形框是否覆盖了每个目标。
3. 一次只调整一个 HSV 范围、形状条件或面积门槛，并使用同一张输入图比较。

## 任务二：本次单图参数实验记录

- 输入图像：`assets/IMG_2191.jpg`。
- HSV 范围：红/橙色 `H=0–28` 或 `168–179`，`S=55–255`，`V=130–255`；本次调参把 V 下限提高到 130，H、S 和后续形状条件保持不变。
- 掩膜处理：使用 `3×3` 矩形核进行闭运算。
- 候选筛选：轮廓面积至少为 `18 px²`；旋转矩形短边至少为 `2 px`、长边至少为 `12 px`、长短边比至少为 `2`；候选与竖直方向的夹角不得超过 `55°`。
- 本次结果：程序输出 4 根单独的灯条框。底部较暗的细反光没有出现在当前 HSV 掩膜中；诊断时记录到的横向反光仍进入轮廓筛选，但其角度为 `82.875°`，超过 `55°`，因此没有画框。
- 适用范围：以上结果只验证了提供的这一张图片。其他亮度、拍摄角度和反光条件尚未验证，不能据此保证在其他场景也能得到相同效果。

复现命令见上文“运行任务二”。

## 作业提交要求

按随作业提供的说明提交源码、测试图、结果图和 CMake 配置文件。README 中的 GitHub 和邮件要求属于作业提交要求。
