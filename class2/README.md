# 第二组：直线检测与图像矫正

使用提供的低分辨率工件图片，先放大、灰度化并高斯滤波，再进行 Canny 边缘检测和概率霍夫直线检测。按方向和位置合并共线线段。

- `ex3`：显示 Canny 边缘，将工件上下外边缘延长至图像边界。
- `ex4`：在原图上标出上下外边缘、内槽上下边缘和工件右端边缘。
- `ex5`：提取旋转图片的四角，并转换为摆正的矩形图。
- `ex6`：提取蓝色书本封面的四角，并用透视变换还原正面图。

## 在 VS Code 中运行

打开整个 `作业` 文件夹，打开对应练习目录中的 `main.cpp`，按 F5 并选择 `Current project (MSVC x64)`。图像窗口中按任意键退出。

练习 3 和 4 默认读取 `class2/part.jpg`，结果保存在各自的练习文件夹。原图仅为 108×48 像素，为便于检测和查看，结果按比例放大。

编译后也可以在对应的练习目录中运行：

```powershell
.\build\app.exe --no-window
.\build\app.exe "path\to\image.jpg" --no-window
```

`--no-window` 适合批处理；去掉它即可显示窗口。输入路径按当前工作目录解析。

结果文件：

- `ex3/exercise3_canny.png`
- `ex3/exercise3_result.png`
- `ex4/exercise4_result.png`
- `ex5/exercise5_rectified.png` 和 `ex5/exercise5_corners.png`
- `ex6/exercise6_rectified.png` 和 `ex6/exercise6_corners.png`

练习 5 和 6 分别默认读取 `class2/portrait.jpg` 和 `class2/book.jpg`。它们通过颜色分割、最大轮廓、凸包和多边形逼近寻找四角，透视变换将四边形转换为矩形；输出宽高由照片中边长估算，不代表实物精确尺寸。练习 5 会轻微裁去图像边缘，以去除矫正后残留的白边。

各题的阈值针对提供的图片调整。其他颜色、光照、分辨率、角度或背景可能需要调整参数；无法检测到有效边界时程序会报错退出。
