# 需求文档

## 1. 项目目标

本项目目标是在当前仓库基础上开发一个面向 Python 的 Live2D Cubism Native OpenGL 封装库。

项目必须满足以下总体目标：

1. 提供 Python 侧可用的稳定 API，而不是直接暴露底层 C++ 类图。
2. 仅支持 OpenGL 渲染后端，不覆盖 D3D、Metal、Vulkan 等其他后端。
3. 第一阶段面向 Windows 和 Linux 桌面环境。
4. Python 宿主应用负责创建并激活当前 OpenGL context。
5. 项目最终目标是覆盖 Native Framework 在 OpenGL 后端上的完整能力面。

## 2. 功能需求

### 2.1 Runtime 与生命周期

系统必须支持：

1. Cubism Framework 启动、初始化、释放、清理。
2. 日志级别配置。
3. 多个 Python 对象共享一个底层 Runtime 生命周期。
4. 明确的 teardown 行为，避免解释器退出时资源泄漏。

### 2.2 模型与资源加载

系统必须支持：

1. 加载 model3.json。
2. 解析并解析出 moc3、textures、motions、expressions、physics、pose、user data、display info。
3. 对 model3.json 引用资源进行路径解析与存在性校验。
4. 后续支持从 model3.json 自动创建原生模型对象。

### 2.3 模型控制

系统最终必须支持：

1. 参数读取、写入、add、multiply。
2. Part opacity 控制。
3. Drawable 元数据读取。
4. HitTest。
5. 颜色、混合模式、裁剪、剔除、透明度控制。

### 2.4 动作与效果

系统最终必须支持：

1. Motion 播放、优先级、回调。
2. Expression 播放与混合。
3. EyeBlink。
4. Breath。
5. Look-at / dragging。
6. Pose。
7. Physics。
8. UserData 与 motion event。

### 2.5 渲染

系统最终必须支持：

1. OpenGL renderer 初始化与销毁。
2. Python 宿主传入 OpenGL texture id 进行绑定。
3. MVP 矩阵设置。
4. 绘制提交。
5. Mask / inverted mask。
6. Offscreen rendering。
7. Resize 和 render target 相关控制。

## 3. 非功能需求

1. Python API 应保持稳定，不将内部指针暴露给用户。
2. 渲染热路径中的高频逻辑应尽量保持在 native 层，减少 Python/native 往返。
3. 资源路径、缺失文件、初始化失败等错误必须转为可读异常。
4. 项目需要有文档、任务分解和自动化验证。

## 4. 约束

1. Live2D Cubism Core 使用专有许可，发布前必须再次确认可分发边界。
2. OpenGL 依赖当前仓库 `Samples/OpenGL/thirdParty` 下准备好的 GLEW/GLFW 资源。
3. 当前阶段不承诺 macOS。
4. 当前阶段不承诺公开 wheel 一定能携带 Core 二进制。

## 5. 当前迭代范围

本次迭代明确包含：

1. 项目 docs 建立。
2. Runtime native 边界。
3. model3.json 解析。
4. model3.json 资源解析与校验层。

本次迭代明确不包含：

1. 原生模型真实加载。
2. OpenGL renderer 真实绘制。
3. Motion / expression / physics native 封装。
