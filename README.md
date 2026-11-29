# MiniNPU · AI 芯片模拟器入门项目

一个使用 C++17 实现的自定义标量指令功能模拟器，附教学用固定延迟统计与浏览器可视化。它是未来增加向量、矩阵、性能建模和编译器的基础，不是实际 BPU 的仿真器。

## 快速运行
需要 C++17 编译器、CMake 3.16+、Python 3.8+（网页与测试，无第三方 Python 依赖）。Linux/macOS：

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/mininpu examples/basic.asm
python3 server.py
```

访问 http://127.0.0.1:8000，点击“编译解析并生成轨迹”，再点击“下一步”或“自动回放”。网页调用 Python HTTP 服务，后者通过标准输入启动真实 C++ 二进制，获得 JSON 轨迹。回放不是在线单步调试；错误会返回整次运行失败，不保留部分轨迹。服务只监听本机，不建议直接暴露到互联网。Windows 多配置生成器需指定 `--binary build/Debug/mininpu.exe`。

## 示例
默认示例计算 `(10+20)*20`，将 600 写入 Memory[100]，再读入 R4。共 7 条指令，固定延迟模型合计 16 cycles；假设 1GHz，估算 16ns。它不是宿主 CPU 的真实运行时间。

## 结构
- `include/simulator.h`：寄存器、内存、指令、ALU、模拟器接口
- `src/simulator.cpp`：解码、执行、轨迹 JSON
- `src/main.cpp`：CLI
- `server.py`：本地 HTTP 适配层
- `web/index.html`：可视化界面
- `tests/test_sim.py`：端到端回归测试
- `docs/guide.md`：基础知识与架构设计
- `examples/basic.asm`：样例程序

## 下一步
向量/矩阵指令 → 独立片上 SRAM 与外部 DRAM → DMA 与带宽模型 → 事件驱动时序模型 → 简易 IR/编译器。当前不包含这些后续功能。上传 GitHub 时仅提交源码，不提交 build 目录。
