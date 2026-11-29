#pragma once
#include <array>
#include <cstdint>
#include <string>
#include <vector>
#include <iosfwd>

namespace mini {
    using Word = std::int32_t;
    constexpr int RegisterCount = 16, MemoryCount = 1024;

    enum class Opcode { MOVI, LOAD, STORE, ADD, SUB, MUL, HALT };

    struct Instruction {
        Opcode op;
        int a = 0, b = 0, c = 0;
        Word imm = 0;
        std::string text;
    };

    class RegisterFile {
        std::array<Word, RegisterCount> data_{};

    public:
        Word read(int i) const;

        void write(int i, Word v);

        const auto &data() const { return data_; }
    };

    class Memory {
        std::array<Word, MemoryCount> data_{};

    public:
        Word read(int i) const;

        void write(int i, Word v);

        const auto &data() const { return data_; }
    };

    class Decoder {
    public:
        static std::vector<Instruction> parse(std::istream &input);
    };

    class ALU {
    public:
        static Word compute(Opcode op, Word a, Word b);
    };

    struct Snapshot {
        int pc = 0;
        std::uint64_t cycles = 0;
        std::array<Word, RegisterCount> regs{};
        int writeAddress = -1;
        Word writeValue = 0;
        std::string instruction;
        bool halted = false;
    };

    class Simulator {
        RegisterFile regs_;
        Memory memory_;
        int pc_ = 0;
        std::uint64_t cycles_ = 0;
        bool halted_ = false;

    public:
        std::vector<Snapshot> run(const std::vector<Instruction> &program);
    };

    void writeJson(std::ostream &out, const std::vector<Snapshot> &trace);
}
