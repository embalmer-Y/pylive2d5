# 任务文档

## 1. 主任务

### T1. 建立项目文档体系

状态：已完成

子任务：

1. [x] 创建 `docs/requirements.md`。
2. [x] 创建 `docs/design.md`。
3. [x] 创建 `docs/tasks.md`。
4. [ ] 后续迭代中持续维护文档与实现同步。

### T2. 建立基础工程骨架

状态：已完成

子任务：

1. [x] Python 包目录与构建入口。
2. [x] CMake + scikit-build-core。
3. [x] native runtime binding。
4. [x] 首批测试。

### T3. 建立资源加载前置层

状态：已完成

子任务：

1. [x] model3.json 解析。
2. [x] 资源路径解析。
3. [x] 缺失资源校验。
4. [x] 为后续 native model loading 提供输入结构。

### T4. 建立 native Model 封装

状态：已完成

子任务：

1. [x] 定义 Model 对象边界。
2. [x] 从 model3.json 加载 moc3。
3. [x] 加载 expression、physics、pose、user data。
4. [x] 增加参数/part/drawable API。

### T5. 建立动作与效果系统

状态：已完成（基础 runtime 编排层）

子任务：

1. [x] Motion 播放与优先级（基础 native 入口）。
2. [x] Expression 管理（基础 native 入口）。
3. [x] EyeBlink（基础 updater 编排）。
4. [x] Breath（基础 updater 编排）。
5. [x] Look-at / dragging（基础 native 控制入口）。
6. [x] Pose（基础 updater 编排）。
7. [x] Physics（基础 updater 编排）。
8. [x] Motion event / callback 桥接。

### T6. 建立 OpenGL 渲染系统

状态：已完成（已完成 renderer/offscreen runtime 主线与 full-feature-demo smoke 收尾）

子任务：

1. [x] Renderer 创建。
2. [x] Texture binding。
3. [x] MVP 设置。
4. [x] Draw submission。
5. [x] Mask / inverted mask（基础元数据读取与 high precision mask 控制入口）。
6. [x] Offscreen rendering（已完成 offscreen 查询、颜色缓冲访问与渲染状态控制入口）。
7. [x] Resize / render target 控制（基础入口）。

### T7. 验证与发布准备

状态：进行中

子任务：

1. [x] 单元测试与样例测试。
2. [ ] Windows / Linux 构建验证。
3. [ ] 功能 parity checklist。
4. [ ] 发布许可边界复核。

备注：Windows 本地构建验证已完成，Linux 构建验证尚未执行。

## 2. 本次迭代任务

### M1. 完成 docs

状态：已完成

子任务：

1. [x] 写需求文档。
2. [x] 写设计文档。
3. [x] 写任务文档。

### M2. 完成资源解析层

状态：已完成

子任务：

1. [x] 定义 `ResolvedModelAssets`。
2. [x] 定义资源校验异常。
3. [x] 增加 sample model 测试。
4. [x] 更新包导出接口。

### M3. 完成本轮验证

状态：已完成

子任务：

1. [x] 跑 Python tests。
2. [x] 检查新文件错误。
3. [x] 确认文档与实现一致。

### M4. 建立 native Model 最小边界

状态：已完成

子任务：

1. [x] 建立 native `Model` 类和 Python 导出入口。
2. [x] 支持从 model3.json 加载 moc3 / expression / physics / pose / user data。
3. [x] 暴露基础 parameter / part / drawable 计数与读写接口。
4. [x] 为后续 motion / render 切片预留扩展点。

### M5. 建立高层 Blueprint API

状态：已完成

子任务：

1. [x] 定义稳定的 Python 高层模型蓝图对象。
2. [x] 组合 `model3`、`assets` 与 native model 的构造流程。
3. [x] 暴露 motion / expression 元数据，避免后续 API 震荡。
4. [x] 为后续 renderer / motion runtime 保留无破坏扩展点。

### M6. 建立本地构建与 Demo Harness

状态：已完成

子任务：

1. [x] 准备 GLEW / GLFW 依赖。
2. [x] 添加 Windows 本地依赖准备脚本。
3. [x] 添加 Windows 本地构建脚本。
4. [x] 添加 feature-oriented demo harness。
5. [x] 完成 native 扩展本地构建验证。

本轮验证结果：

1. `scripts/prepare_windows.ps1` 可检测 Visual Studio 工具链并完成依赖准备。
2. `scripts/build_native_windows.ps1` 可进入开发者环境并完成 wheel 构建安装。
3. `demo/feature_demo.py` 已可识别已安装的 native 扩展，当前支持矩阵为 16/17。
4. 新增 renderer runtime 最小入口（create/bind/mvp/draw），尚未进入完整交互 demo 阶段。

## 3. 交付标准

本轮交付需要满足：

1. `docs/` 目录存在且三份文档内容完整。
2. Python 包新增资源解析能力。
3. 测试通过。
4. 后续可继续衔接 native Model 开发。

## 4. 当前实现备注

1. native `Model` 已支持基础 motion / expression 播放入口与逐帧 `update(delta_time_seconds)`。
2. 当前 Python 使用方式中应先构造 `Runtime()`，再构造 native `Model`。
3. native `Model` 已接入 eye-blink / breath / look-at / physics / pose 的基础 updater 编排。
4. native `Model` 已支持 motion began / finished / user-data event 到 Python 的 callback bridge。
5. 当前剩余主线主要集中在 OpenGL renderer 和完整交互 demo。
6. OpenGL renderer 已完成最小 runtime 入口，后续需要补齐 mask、offscreen 与 render target 控制。
7. OpenGL renderer 已补充 mask/inverted-mask 元数据读取、high precision mask 与 clipping mask buffer、render target size 控制入口。
8. OpenGL renderer 已补充 offscreen 运行时入口（offscreen 元数据、颜色缓冲访问、render texture 计数、当前 offscreen 索引）。
9. OpenGL renderer 已补充模型颜色、culling、anisotropy 等渲染状态控制入口。
10. 已补充可执行的 full-feature-demo smoke（运行时、动作/表情、回调、更新循环、renderer API 覆盖）。
