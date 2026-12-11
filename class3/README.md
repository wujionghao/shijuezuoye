# 第三组：直方图增强与 Gamma 矫正

对应第十一周课堂练习的三道题目：

- `ex1`：实现 Gamma 矫正，同时包含**遍历所有像素**与**查表法（LUT）**两种实现，对比两者运行耗时与像素最大误差（应为 0）。
- `ex2`：3 通道图像直方图均衡。调用 `cv::equalizeHist` 分别实现 **BGR 分通道均衡** 与 **HSV 亮度通道（V 通道）均衡**，并绘制均衡前后的 V 通道直方图对比。
- `ex3`：曝光不足图像的 Gamma 矫正与隐藏信息提取。通过较小的 `gamma`（默认 `0.20`）结合 LUT 提亮暗部，并输出多组 `gamma` 网格图及 `Gamma + CLAHE` 增强结果。

## 在 VS Code 中运行

打开整个 `作业` 文件夹，打开对应练习目录中的 `main.cpp`，按 F5 并选择 `Current project (MSVC x64)`。图像窗口中按任意键退出。

编译后也可以在对应的练习目录中运行：

```powershell
.\build\app.exe --no-window
.\build\app.exe "path\to\image.jpg" --no-window
```

其中 `ex1` 和 `ex3` 还支持在第二个位置参数传入 `gamma` 值，例如：

```powershell
.\build\app.exe "path\to\dark.jpg" 0.20 --no-window
```

## 默认输入与结果文件

- `ex1`：默认读取 `../face.png`（默认 `gamma = 0.45`），输出 `ex1_pixel_loop.png`、`ex1_lut.png`、`ex1_comparison.png`。
- `ex2`：默认读取 `../face.png`，输出 `ex2_bgr_equalized.png`、`ex2_hsv_equalized.png`、`ex2_hsv_hist.png`、`ex2_comparison.png`。
- `ex3`：默认读取 `../dark_corridor.png`（默认 `gamma = 0.20`），输出 `ex3_revealed.png`、`ex3_revealed_clahe.png`、`ex3_gamma_grid.png`。
