# 第三方依赖及来源

仅使用作业允许的OpenGL、GLAD、GLFW、GLM，没有引入游戏引擎、渲染框架、模型加载库、图片加载库或音频库。

| 依赖 | 版本/来源 | 本项目用途 | 许可 |
| --- | --- | --- | --- |
| OpenGL | Windows显卡驱动，要求OpenGL3.3 Core | 图形API | 由操作系统和显卡驱动提供 |
| GLFW | 3.4，官方Windows64位VS2022预编译包 | 窗口、键鼠输入、上下文 | vendor/glfw/LICENSE.md |
| GLM | 1.0.1，g-truc/glm官方发布标签 | 向量、矩阵、相机计算 | vendor/glm/copying.txt |
| GLAD | glad0.1.13a0生成的C加载器，来自LearnOpenGL公开源码 | 加载OpenGL函数 | vendor/glad/LICENSE；Khronos声明保留在KHR/khrplatform.h中 |

下载来源：

- https://github.com/glfw/glfw/releases/tag/3.4
- https://github.com/g-truc/glm/releases/tag/1.0.1
- https://github.com/JoeyDeVries/LearnOpenGL/blob/master/src/glad.c
- https://github.com/JoeyDeVries/LearnOpenGL/blob/master/includes/glad/glad.h
- https://github.com/Dav1dde/glad

GLAD加载器包含高于3.3的函数声明，但程序只创建3.3 Core上下文，并只调用3.3及以前的API。

tools/convert_screenshots.py及文档生成脚本是交付辅助工具，可能用到Python/Pillow/reportlab；它们不参与C++场景渲染，运行场景无需Python。screenshots目录中的PNG是程序运行结果，程序不会加载这些图片。
