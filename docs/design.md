# 设计文档

## 1. 设计目标

本项目采用“Python 宿主 + Native Core + Stable Python API”的设计。

设计目标如下：

1. 将 Cubism 复杂生命周期封装在 native 层。
2. 将 Python 暴露面控制在少量稳定对象上。
3. 保持 OpenGL host integration 友好，不在库内部抢占窗口和 context 管理。
4. 允许逐步扩展到完整功能，而不在早期就暴露脆弱 ABI。

## 2. 分层设计

### 2.1 Python API 层

职责：

1. 暴露高层对象和异常。
2. 提供 model3.json 的纯 Python 解析能力。
3. 后续承载用户可见的 Model、MotionHandle、Event 接口。

当前模块：

1. `live2d_cubism.__init__`
2. `live2d_cubism.model3`
3. `live2d_cubism.assets`

### 2.2 Native Binding 层

职责：

1. 负责 Cubism Framework StartUp / Initialize / Dispose / CleanUp。
2. 后续负责模型对象、效果对象、渲染器对象的真实生命周期。
3. 向 Python 暴露最少必要接口。

当前模块：

1. `src/native/runtime.hpp`
2. `src/native/runtime.cpp`
3. `src/native/module.cpp`

### 2.3 SDK 集成层

职责：

1. 对接当前仓库中的 Core、Framework、OpenGL renderer。
2. 使用 `FRAMEWORK_SOURCE=OpenGL` 固定渲染后端。
3. 通过平台 define 选择 Windows / Linux OpenGL 编译路径。

## 3. 当前迭代设计

### 3.1 Runtime

`Runtime` 设计为引用计数共享实例模型：

1. 第一个 `Runtime` 实例触发 Framework 启动与初始化。
2. 后续 `Runtime` 实例复用全局状态。
3. 最后一个 `Runtime` 释放时执行 Dispose/CleanUp。

这样做的原因：

1. Framework 是进程级资源，不适合每个 Python 对象独立初始化。
2. 可以避免重复 StartUp 带来的状态不一致。

### 3.2 model3 解析

`Model3Definition` 负责：

1. 读取 JSON。
2. 解析 file references。
3. 解析 motions、expressions、groups、hit areas。
4. 提供路径解析基础能力。

### 3.3 资源解析层

`ResolvedModelAssets` 负责：

1. 将 `Model3Definition` 中的相对路径解析为绝对路径。
2. 保留资源类型结构，而不是仅返回扁平文件列表。
3. 提供缺失文件检查，作为后续 native model loading 的前置校验。

该层放在 Python 的原因：

1. 资源路径校验不需要 native 性能。
2. 在真正进入 C++ 之前先给用户明确、可读的错误信息。
3. 便于测试和迭代。

## 4. 后续设计方向

### 4.1 Model 封装

后续新增 `Model` native 对象，职责包括：

1. 真实加载 moc3 与附属配置。
2. 持有 `CubismUserModel` 风格能力。
3. 暴露参数、part、drawable、motions、expressions、effects、physics 控制。

### 4.2 Render 封装

后续新增 OpenGL 模块，职责包括：

1. texture binding。
2. resize。
3. MVP matrix。
4. render submission。

设计要求：

1. Python 调用 `render()` 时必须已有 current context。
2. 一旦进入 `render()`，mask / shader / offscreen / draw pass 不再回到 Python。

## 5. 风险点

1. Core 分发许可仍是发布风险。
2. GLEW/GLFW 准备状态会影响本地编译体验。
3. OpenGL 状态保存/恢复与宿主渲染框架的兼容性需要单独验证。
4. 完整功能覆盖意味着后续原生封装量较大，必须坚持稳定 API 与分阶段交付。
