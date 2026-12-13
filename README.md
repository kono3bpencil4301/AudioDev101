# AudioDev 101 · 基础合成器开发

> **编程世界很大，远不止增删改查。**

AudioDev 101 是创意编程教育系列《CRUD之外》（Beyond CRUD）中 AudioDev 音频软件开发方向的入门项目。课程以 C++ 和 JUCE 为基础，从数字音频与实时波形生成出发，逐步讲解 DSP 原理、音频软件工程与合成器开发。

本仓库是随课程逐步演进的 JUCE 桌面应用工程，不是已完成的商业合成器。课程最终目标是开发 **MagSynth One**；规划中的功能不代表当前程序已经实现。

- **项目仓库：** [kono3bpencil4301/AudioDev101](https://github.com/kono3bpencil4301/AudioDev101)
- **课程进度：** 101-01、101-02 的工程内容已完成；下一阶段为 101-03
- **当前目标：** Windows 上的 JUCE Standalone 应用

## MagSynth One：结课产品目标

MagSynth One 是 AudioDev 101 的结课项目，也是后续 AudioDev 102 高级合成器 MagSynth 的基础。计划将其开发为结合加法合成与减法合成的复音数字合成器，并提供 Standalone 和 VST3 版本。

规划中的功能包括：

- 一个音源振荡器、128 个谐波振幅与相位参数、谐波编辑器及基础波形预设。
- 波表优化、抗混叠与单周期波形可视化。
- 多模式滤波器、频率响应显示、AMP/FILTER 包络与基础 LFO。
- MIDI 输入、8 声部复音、声部分配、1–5 重 Unison、Detune 与立体声控制。
- 自定义界面、宏控制、参数状态保存与预设管理。
- Standalone 独立运行版本与 VST3 插件版本。

以上属于结课规划，当前工程尚未实现这些完整功能。

## 界面截图与原型

当前代码仓库没有提交程序截图或 MagSynth One 产品界面原型文件，因此这里不嵌入占位图片。课程制作资料中的动画或交互式演示不属于本仓库，也不应被当作当前 C++ 应用已经实现的界面或功能。

## 当前已实现功能

以仓库当前 `MainComponent` 源码为准：

- JUCE `AudioAppComponent` 实时音频回调与音频设备输出。
- 正弦波、方波、锯齿波、三角波生成与波形选择。
- Play/Pause 播放控制。
- Frequency 频率旋钮（20–20,000 Hz）。
- Volume 音量控制（0–1；输出振幅按当前代码缩放）。
- Pan 声像控制（-1 至 +1），立体声输出使用等功率声像计算。
- 导出 WAV：当前导出实现使用 44.1 kHz、16-bit、单声道、3 秒时长，并以固定频率和振幅生成所选波形；它尚未使用界面上的 Frequency、Volume、Pan 值。

这些功能是课程工程中的基础实现，不等同于完整乐器、完整音频引擎或经过全面音质验证的插件。

## 课程路线与进度

课程按项目逐步增加能力。下表反映课程规划及当前工程进度，不代表每期课程视频都已发布。

| 课程 | 主题 | 主要开发成果 | 进度 |
|---|---|---|---|
| 101-01 | PCM、WAV 与 JUCE 入门 | 基础波形发生器、实时音频输出、WAV 导出 | 已完成 |
| 101-02 | 音高、音量、声道与基础 UI | Frequency、Volume、Pan、Play/Pause | 已完成 |
| 101-03 | 傅里叶级数与加法合成 | 128 谐波振幅与相位编辑器 | 下一阶段 |
| 101-04 | 波表合成与振荡器优化 | 高效实时波表振荡器 | 计划中 |
| 101-05 | MIDI 与音符系统 | MIDI 输入与单音演奏 | 计划中 |
| 101-06 | ADSR 与复音管理 | 包络生成器、复音与声部分配 | 计划中 |
| 101-07 | 数字滤波器与滤波包络 | 多模式滤波器、频率响应、双包络 | 计划中 |
| 101-08 | LFO 与基础调制 | 低频振荡器与动态音色 | 计划中 |
| 101-09 | Unison 与立体声 | 多振荡器叠加、失谐、Supersaw | 计划中 |
| 101-10 | 抗混叠与音质优化 | 带限振荡器与音频性能优化 | 计划中 |
| 101-11 | 参数系统、宏控制与预设 | 参数管理、状态保存与宏映射 | 计划中 |
| 101-12 | GUI 整合、VST3 与发布测试 | MagSynth One 整合与测试 | 计划中 |

其中 101-03 的加法合成和 101-07 的数字滤波器是重点技术章节。章节可按教学需要拆分为多个视频。

## 技术栈与运行环境

- **语言：** C++17
- **音频与 GUI：** JUCE
- **工程生成：** Projucer
- **IDE / 编译器：** Visual Studio Community 2026、MSVC v145
- **目标平台：** Windows；当前 Projucer 导出配置使用 Windows SDK 10.0

本工程使用 Projucer 生成 Visual Studio 工程，JUCE 模块从本机 JUCE 安装目录引用。仓库不会包含 JUCE 框架副本或生成的 IDE/构建目录。

## 安装与构建

### 前置条件

1. 安装 Visual Studio Community 2026，并选择 **Desktop development with C++** 工作负载及 Windows SDK。
2. 安装 JUCE，并准备随 JUCE 提供的 Projucer。
3. 确认当前使用的 JUCE 版本与其适用许可；JUCE 不是本仓库内附带的依赖。

### 生成并构建

1. 克隆本仓库，并在 Projucer 中打开 `AudioDev101.jucer`。
2. 在 Projucer 的模块路径设置中，将 JUCE 模块路径指向本机的 `JUCE/modules` 目录。工程文件中的路径是开发环境相关配置，换一台机器时需要检查并更新。
3. 保存 Projucer 工程，生成 `Builds/VisualStudio2026` 下的 Visual Studio 工程文件。
4. 打开生成的 `AudioDev101.sln`，选择 `x64` 与 `Debug` 或 `Release` 配置，然后生成并运行 `AudioDev101_App`。

构建目录由 Projucer/Visual Studio 生成并已加入 `.gitignore`，因此克隆后需要先执行上述生成步骤。仓库没有提供 CMake 配置或独立命令行构建脚本。

## 项目结构

```text
AudioDev101/
├── AudioDev101.jucer          # Projucer 项目配置
├── Source/
│   ├── Main.cpp               # JUCE 应用入口与桌面窗口
│   ├── MainComponent.h        # 主组件声明、控件与状态
│   └── MainComponent.cpp      # 音频回调、波形、界面与 WAV 导出
├── Builds/                    # Projucer/IDE 生成，已忽略，不提交
├── JuceLibraryCode/           # Projucer 生成，已忽略，不提交
└── .gitignore                 # 忽略生成文件与构建产物
```

## 学习方式

课程采用渐进式、项目驱动的学习方式，围绕同一个工程逐步添加功能，而不是把框架 API 当作需要背诵的清单。

- **Theory：** 结合 PCM、采样、相位、谐波等问题理解背后的数学与 DSP 原理。
- **Implementation：** 通过清晰的 C++ 实现观察算法如何生成和处理音频。
- **Application：** 将算法连接到实时音频、界面控件与实际合成器功能。

建议具备 C++ 基础语法、函数、循环、数组和类与对象的基础知识。无需预先掌握 JUCE、完整 DSP 理论或傅里叶变换；数学知识会随开发任务逐步引入。学习时可对照 `Source` 中的实现，修改参数并运行程序，再观察波形或聆听结果。

## 后续开发计划

近期将进入 101-03：学习傅里叶级数和谐波，逐步开发加法合成及 128 谐波编辑器。之后课程将继续实现波表振荡器、MIDI、包络、复音、滤波、LFO、Unison、抗混叠、参数与预设，最终整合并测试 MagSynth One。

更高阶的 FM/PM、多算子路由、采样与颗粒合成等内容属于 AudioDev 102 及后续方向，不属于当前 AudioDev 101 工程的已完成功能。

## 课程与参考资料

- [AudioDev 101 代码仓库](https://github.com/kono3bpencil4301/AudioDev101)
- [JUCE 官方课程](https://juce.com/learn/course/)
- [JUCE Tutorials](https://juce.com/learn/tutorials/)
- [JUCE API 文档](https://docs.juce.com/master/)

课程资料中记载的作者署名为 **3BPencil**。目前没有在本仓库中提供课程视频链接或可公开访问的 Beyond CRUD 课程资料链接，因此暂不列出。

## 许可证

本仓库当前没有提供 `LICENSE` 文件，因此尚未声明本项目源码的开源许可证。请不要将其默认视为采用某个开源许可。使用或分发 JUCE 时，也需要另行遵守所使用 JUCE 版本对应的许可条款。
