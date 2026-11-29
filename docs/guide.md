# MiniNPU V1 学习与设计说明

## 基础概念
- Register：计算单元直接读写的高速存储。这里用 16 个 int32_t 模拟寄存器。
- Memory：1024 个 int32_t，共 4096 字节的逻辑数据容量。宿主数组只是模拟对象，不是真实芯片内存。
- 字寻址：地址 100 对应第 100 个 32 位字（从 0 开始）。如果改成字节寻址，该位置对应字节偏移 400。当前不涉及字节序和对齐；将来若定义二进制内存访问，再明确大小端和对齐规则。
- ISA：指令集架构，规定程序可见的寄存器、指令和语义。当前只有文本形式，没有二进制指令编码。
- PC：下一条待执行指令索引；HALT 后指向末尾后一项。
- ALU：算术逻辑单元。当前只实现整数加减乘。用 64 位中间值检测 32 位溢出，选择报错而非回绕。
- Cycle：目标芯片时钟周期。频率 f MHz 时，一个周期为 1000/f ns。这里是自定义固定延迟模型，不是周期精确模拟。
- Latency：单个任务的耗时。Throughput：单位时间完成任务数量。当前串行模型不模拟流水线、资源冲突、Cache 或并行执行。
- MAC：乘累加 acc += a*b；矩阵乘法大量使用 MAC。后续才实现。

## ISA 规格
| 指令 | 示例 | 语义 | 假设 cycles |
|---|---|---|---:|
| MOVI | MOVI R0, 10 | R0=10 | 1 |
| LOAD | LOAD R1, 100 | R1=MEM[100] | 5 |
| STORE | STORE R1, 100 | MEM[100]=R1 | 5 |
| ADD | ADD R2,R0,R1 | R2=R0+R1 | 1 |
| SUB | SUB R2,R0,R1 | R2=R0-R1 | 1 |
| MUL | MUL R2,R0,R1 | R2=R0*R1 | 2 |
| HALT | HALT | 停止 | 1 |

指令大写，十进制整数，逗号或空白分隔，# 或 ; 后为注释。必须以唯一 HALT 结束；初始内存、寄存器均为零。限制 10000 条指令。文本解析属于教学简化，不检查多余逗号；错误寄存器、地址、参数数量、整数溢出均会拒绝。

## 架构
```mermaid
flowchart TD
    A[Browser] -->|POST /api/run| B[Python HTTP adapter]
    B -->|stdin| C[C++ CLI]
    C --> D[Decoder]
    D --> E[Simulator execution loop]
    E --> F[RegisterFile]
    E --> G[Memory]
    E --> H[ALU]
    E --> I[Snapshot trace]
    I -->|JSON stdout| B
    B --> A
```
解析整个程序后，Simulator 从 PC=0 开始执行，每条指令生成一个快照（全部寄存器、累计周期、内存写入增量），直到 HALT。浏览器利用快照和写入增量重建内存，支持前进后退。所有仿真计算都在 C++ 中进行。V1 将执行引擎与 Simulator 合并，避免过度设计；单线程足够。界面 READY/STEP/HALTED 是回放状态，不是实时硬件状态机。

## 学习顺序
1. 阅读 RegisterFile / Memory，理解 at() 的边界保护与 RAII。
2. 阅读 Decoder，理解文本操作码如何变为结构体。
3. 阅读 ALU 与 Simulator::run，观察 PC、数据流与 cycle 统计。
4. 修改例程，添加 SUB、负数、非法地址、溢出案例，运行 CTest。
5. 自己实现 VADD：定义长度和地址，考虑边界、重叠及错误处理；再设计 MATMUL。
6. 为矩阵乘法建立可配置 MAC 数量、SRAM 容量和带宽模型，并用独立参考实现验证结果。

## 验收
默认样例最终 R0=10,R1=20,R2=30,R3=600,R4=600,Memory[100]=600,PC=7,Cycles=16。测试覆盖算术、读写、负数、零初始化、非法指令、越界、缺失 HALT 与溢出。网页的频率控件仅做单位换算。
