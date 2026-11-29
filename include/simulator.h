#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <iosfwd>
namespace mini {
using Word = std::int32_t;
constexpr int RegisterCount = 16, MemoryCount = 1024;
enum class Opcode { MOVI, LOAD, STORE, ADD, SUB, MUL, HALT, VADD, VMUL, VDOT, RELU, MATMUL };
struct Instruction { Opcode op; int a=0,b=0,c=0; Word imm=0; std::string text; int m=0,k=0,n=0; };
class RegisterFile {
    std::array<Word,RegisterCount> data_{};
public:
    Word read(int i) const; void write(int i, Word v);
    const auto& data() const { return data_; }
};
class Memory {
    std::array<Word,MemoryCount> data_{};
public:
    Word read(int i) const; void write(int i, Word v);
    const auto& data() const { return data_; }
};
class Decoder { public: static std::vector<Instruction> parse(std::istream& input); };
class ALU { public: static Word compute(Opcode op, Word a, Word b); };
struct MemoryWrite { int address; Word value; };
struct HardwareConfig { int lanes=4, macs=16, clockMHz=1000, loadCycles=5, storeCycles=5; };
struct Snapshot {
    int pc=0; std::uint64_t cycles=0; std::array<Word,RegisterCount> regs{};
    int writeAddress=-1; Word writeValue=0; std::string instruction; bool halted=false;
    std::vector<MemoryWrite> memoryWrites; std::string unit="control"; std::uint64_t operations=0, computeCycles=0, memoryWords=0;
};
class Simulator {
    RegisterFile regs_; Memory memory_; int pc_=0; std::uint64_t cycles_=0;
    bool halted_=false; HardwareConfig config_;
public:
    explicit Simulator(HardwareConfig config = {}): config_(config) {}
    std::vector<Snapshot> run(const std::vector<Instruction>& program);
};
void writeJson(std::ostream& out,const std::vector<Snapshot>& trace);
}
