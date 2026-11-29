# MiniNPU 2.0 — Neural Lab

教学型 AI 加速器功能模拟器：C++17 核心、Python 本地 HTTP 服务、青蓝色 Web 控制台。支持 V1 标量指令和 V2 向量、矩阵算子。不是商用 BPU 或真实周期精确模拟器。

## Quick start (macOS / Linux)

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
python3 server.py
```
浏览器手动输入 `http://127.0.0.1:8000/`。选择实验、载入示例、生成 C++ 执行轨迹，然后单步或自动回放。修改硬件参数需要重新生成轨迹。支持查询参数 URL。

CLI: `./build/mininpu --lanes 4 --macs 16 --clock 1000 examples/matrix.asm`。

## ISA

- `MOVI Rd, imm`, `LOAD Rd, addr`, `STORE Rs, addr`, `ADD/SUB/MUL Rd, Rs1, Rs2`, `HALT`。
- `VADD/VMUL dst, A, B, N`：逐元素操作。
- `VDOT Rd, A, B, N`：点积写寄存器。
- `RELU dst, A, N`：逐元素 max(0,x)。
- `MATMUL dst, A, B, M, K, N`：行优先 M×K 和 K×N 矩阵乘法。

地址为 INT32 字索引，1024 个字；16 个标量寄存器。每次运行从零初始化。程序必须以 HALT 结束。输出临时缓存保证重叠输入输出正确；范围及溢出异常在写回前检查。运行失败不返回部分轨迹。

## 性能模型

标量延迟沿用 V1（MOVI/ADD/SUB/HALT=1，MUL=2，LOAD/STORE=5）。向量理想计算周期 ceil(N/lanes)，矩阵 ceil(M*K*N/macs)。VDOT 不模拟归约延迟，矩阵不模拟数据依赖、阵列填充或数据搬运；逻辑数据字数不是物理内存流量。一次 MAC 按两次操作计。时钟频率由 UI 用于周期到 ns 的换算；CLI 的 clock 参数不改变 Cycle。

## Architecture

Browser → Python HTTP adapter → C++ main → Decoder → Simulator → ALU / VectorUnit / MatrixUnit → Snapshot → JSON → replay. `PerformanceModel` 独立估算张量计算周期。`memoryWrites` 是每条指令的增量；旧 `writeAddress` 字段保留用于兼容标量 STORE。

详见 [V2 学习指南](docs/v2.md)。V1 基础指南保留于 docs/guide.md（其中旧接口仅供历史参考）。

## GitHub

将目录源码提交至自己的仓库即可。不要提交 build/。现有 GitHub Actions 会构建并运行 CTest。
