# The Quiet Annex / 静默附楼

计算机图形图像处理上机作业：用 **C++17 + OpenGL3.3 + GLAD + GLFW3.4 + GLM1.0.1** 制作第一视角、低恐后室场景。支持Visual Studio2022 x64，依赖已随源码提供，可离线编译。

![实际运行：缓坡与暖色灯光](screenshots/03-ramp-ascent.png)

## 直接运行

运行会打开3D窗口，占用部分显卡和CPU资源，不访问网络、不修改系统环境变量。

1. 从仓库下载完整ZIP并解压到有写入权限的目录。不要直接在压缩包中运行。成功标志：同一目录能看到`运行后室.cmd`、`release`、`shaders`和`docs`。
2. 双击`运行后室.cmd`。成功标志：出现黄色走廊、左上角FPS与右上角小地图。
3. 点击场景，使用WASD移动、鼠标转向。成功标志：相机移动时小地图箭头随之变化，墙体会挡住移动。
4. 按R重新生成布局。成功标志：右上角地图及左下角SEED变化，相机回到安全出生点。
5. 按F10退出。成功标志：3D窗口关闭。

程序要求Windows64位、支持OpenGL3.3的显卡驱动。若提示缺少`VCRUNTIME140.dll`或`MSVCP140.dll`，安装微软官方Visual C++2015-2022 x64运行库：https://aka.ms/vs/17/release/vc_redist.x64.exe 。安装会增加系统运行库；安装成功后重新启动程序。

## 用Visual Studio打开与调试

编译会在本项目内生成bin、build、release等文件，不会修改其他课程项目。

1. 安装或打开Visual Studio Installer，确认Visual Studio2022已安装“使用C++的桌面开发”、MSVC v143与Windows SDK。成功标志：能在Visual Studio中新建C++控制台项目。
2. 双击项目根目录`TheQuietAnnex.sln`。成功标志：解决方案资源管理器出现`TheQuietAnnex`项目。
3. 顶部选择`Release`和`x64`，在项目上右键选择“设为启动项目”。成功标志：项目名称以粗体显示。
4. 按Ctrl+Shift+B生成。成功标志：输出窗口显示生成成功，`bin/Release`出现exe及shaders目录。
5. 按F5调试，或Ctrl+F5直接运行。成功标志：进入场景。切回Visual Studio可以设置断点查看相机和布局数据。

也可以双击`编译项目.cmd`：脚本自动定位Visual Studio自带CMake，配置并构建本项目，复制程序到release。成功标志：显示“编译成功”。不需要配置PATH或手动复制库到Visual Studio目录。

环境部署详情见[环境部署教程](docs/环境部署教程.md)。指定库在vendor目录，许可与来源见[THIRD_PARTY.md](THIRD_PARTY.md)。

## 按键

| 输入 | 功能 |
| --- | --- |
| W / A / S / D | 前进、左移、后退、右移 |
| 鼠标 | 第一人称转向，俯仰限制防止翻转 |
| 左Shift | 放慢行走，便于观察材质和坡道 |
| Esc | 释放/重新捕获鼠标，不直接退出 |
| 单击 | 重新捕获鼠标 |
| R | 使用新随机种子生成连通布局 |
| H | 显示或隐藏操作提示 |
| F12 | 保存当前真实帧到screenshots目录，TGA格式 |
| F10 / 窗口关闭按钮 | 退出程序 |

## 任务要求落实

| 要求 | 实现与位置 |
| --- | --- |
| C++ OpenGL，不使用引擎 | src/main.cpp，CMakeLists.txt，仅链接允许的库及Windows系统库 |
| 独立着色器，运行时读取 | shaders/scene.vert、scene.frag、ui.vert、ui.frag；include/Shader.h |
| 全部几何由代码生成 | include/Scene.h与Mesh.h；墙体、地板、吊顶、灯具、门牌均由顶点构成 |
| 无外部图像、模型、音频输入 | GLSL用哈希、噪声、条纹和网格生成材质；HUD用代码字形几何；不调用纹理/模型/音频加载接口 |
| 每次启动随机布局 | 默认使用random_device与高精度时钟生成种子；--seed用于可重复验收 |
| 平地、坡道、至少6条走廊、多转角和分支 | 23×23连通网格、深度优先迷宫、少量回路、两个候厅；中央缓坡连接高低平层 |
| 相机和碰撞 | Camera.h与World::move；WASD、鼠标、圆形占地碰撞和细分移动 |
| 雾 | scene.frag中的指数型距离雾 |
| 至少2个真实对应光源 | 每个荧光面板关联点光源，逐帧选择最近16盏参与距离衰减计算 |
| FPS和坐标 | 窗口标题每0.5秒更新，界面同时显示FPS及XYZ |
| 右上角小地图 | Hud.h：地图、相机箭头、荧光灯位置及坡道色带 |
| 低恐设计意图及≥6张图 | [项目说明](docs/项目说明.md)，包含8张真实截图与氛围解释 |

## 项目结构

```text
src/main.cpp            程序入口、输入、渲染循环与自动验收
include/Camera.h        第一人称相机
include/Shader.h        磁盘读取、编译与链接GLSL
include/World.h         随机布局、路线、坡高与碰撞
include/Scene.h         纯代码生成场景几何
include/Mesh.h          顶点与VAO/VBO管理
include/Hud.h           小地图、文字与信息界面
include/Glyphs.h        5×7代码字形，无外部字体输入
shaders/               四个独立着色器
vendor/                可离线使用的指定依赖
release/               已编译程序与着色器
docs/                  说明、教程、测试记录
screenshots/           八张实际运行截图及拍摄参数
tools/                 编译、截图转换和文档生成辅助工具
TheQuietAnnex.sln       Visual Studio2022原生解决方案
CMakeLists.txt         另一种构建入口
```

## 验收与复现

下列命令均在项目根目录运行。自检只在项目中写测试结果；截图模式会打开OpenGL窗口并写入截图，不修改场景源码。

检查布局、碰撞和坡道：

```powershell
.\release\TheQuietAnnex.exe --self-test --test-output docs/self-test.json
```

成功标志：输出`PASS: 250 layouts`，进程返回0。已实测250个不同种子、1,319,164次移动步骤，覆盖所有可行走单元连通、不少于6条走廊、分支、坡道和高低平地、跨地图路线、随机移动和外边界。原始结果位于[docs/self-test.json](docs/self-test.json)。

复现截图布局：

```powershell
.\release\TheQuietAnnex.exe --seed 20261207
```

成功标志：左下角显示`SEED 20261207`。默认不传该参数时每次重新生成布局。

自动拍摄八个不同视角：

```powershell
.\release\TheQuietAnnex.exe --seed 20261207 --capture screenshots
```

成功标志：输出8条Captured，随后自动退出；生成TGA和拍摄参数JSON。PNG截图是TGA无损转换的结果，可用系统图片软件另存，或在装有Pillow的Python环境运行`python tools/convert_screenshots.py`。

本次真实渲染使用RTX4060 Laptop GPU、OpenGL3.3 NVIDIA驱动；固定种子场景有32,046个顶点与106盏对应灯具，渲染同时选取最近16盏。截图验收OpenGL错误数为0，参数见[screenshots/capture-manifest.json](screenshots/capture-manifest.json)。不同显卡性能会不同，截图中的瞬时FPS不是统一性能承诺。

## 提交

仓库用于上传源码、文档与真实截图。无需上传build、bin、.vs、用户设置、临时TGA或任何账号凭据。

按任务书要求，将公开仓库地址填写到腾讯文档中本人所在行。腾讯文档链接及本人行仍需由提交者确认；本项目不自动修改任何未指定的在线表格。
