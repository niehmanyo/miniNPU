#include "simulator.h"
#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <iomanip>
#include <map>

namespace mini {
    Word RegisterFile::read(int i) const { return data_.at(i); }
    void RegisterFile::write(int i, Word v) { data_.at(i) = v; }
    Word Memory::read(int i) const { return data_.at(i); }
    void Memory::write(int i, Word v) { data_.at(i) = v; }

    namespace {
        long long number(const std::string &s) {
            std::size_t n = 0;
            auto v = std::stoll(s, &n, 10);
            if (n != s.size()) throw std::runtime_error("invalid number: " + s);
            return v;
        }

        int reg(const std::string &s) {
            if (s.size() < 2 || s[0] != 'R') throw std::runtime_error("expected register");
            auto v = number(s.substr(1));
            if (v < 0 || v >= RegisterCount) throw std::runtime_error("register out of bounds");
            return static_cast<int>(v);
        }

        int addr(const std::string &s) {
            auto v = number(s);
            if (v < 0 || v >= MemoryCount) throw std::runtime_error("memory address out of bounds");
            return static_cast<int>(v);
        }

        Word checked(long long v) {
            if (v < std::numeric_limits<Word>::min() || v > std::numeric_limits<Word>::max()) throw std::runtime_error(
                "INT32 overflow");
            return static_cast<Word>(v);
        }

        std::string quote(const std::string &s) {
            std::ostringstream o;
            o << '"';
            for (unsigned char c: s) {
                if (c == '"' || c == '\\') o << '\\' << c;
                else if (c < 32) o << "\\u" << std::hex << std::setw(4) << std::setfill('0') << int(c) << std::dec;
                else o << c;
            }
            o << '"';
            return o.str();
        }
    }

    std::vector<Instruction> Decoder::parse(std::istream &input) {
        std::vector<Instruction> p;
        std::string line;
        int ln = 0;
        const std::map<std::string, Opcode> ops = {
            {"MOVI", Opcode::MOVI}, {"LOAD", Opcode::LOAD}, {"STORE", Opcode::STORE}, {"ADD", Opcode::ADD},
            {"SUB", Opcode::SUB}, {"MUL", Opcode::MUL}, {"HALT", Opcode::HALT}
        };
        while (std::getline(input, line)) {
            ++ln;
            auto pos = line.find_first_of("#;");
            if (pos != std::string::npos) line.resize(pos);
            std::string text = line;
            std::replace(line.begin(), line.end(), ',', ' ');
            std::istringstream ss(line);
            std::string op, t;
            if (!(ss >> op)) continue;
            std::vector<std::string> args;
            while (ss >> t) args.push_back(t);
            try {
                auto it = ops.find(op);
                if (it == ops.end()) throw std::runtime_error("unknown opcode: " + op);
                Instruction i{it->second, 0, 0, 0, 0, text};
                auto n = i.op == Opcode::HALT
                             ? 0u
                             : (i.op == Opcode::ADD || i.op == Opcode::SUB || i.op == Opcode::MUL ? 3u : 2u);
                if (args.size() != n) throw std::runtime_error("wrong operand count");
                if (n) i.a = reg(args[0]);
                if (n == 3) {
                    i.b = reg(args[1]);
                    i.c = reg(args[2]);
                } else if (n == 2) {
                    if (i.op == Opcode::MOVI) i.imm = checked(number(args[1]));
                    else i.b = addr(args[1]);
                }
                p.push_back(i);
                if (p.size() > 10000) throw std::runtime_error("program too large");
            } catch (const std::exception &e) {
                throw std::runtime_error("line " + std::to_string(ln) + ": " + e.what());
            }
        }
        if (p.empty() || p.back().op != Opcode::HALT) throw std::runtime_error("program must end with HALT");
        for (std::size_t i = 0; i + 1 < p.size(); ++i) if (p[i].op == Opcode::HALT) throw std::runtime_error(
            "HALT must be last");
        return p;
    }

    Word ALU::compute(Opcode op, Word a, Word b) {
        switch (op) {
            case Opcode::ADD: return checked(static_cast<long long>(a) + b);
            case Opcode::SUB: return checked(static_cast<long long>(a) - b);
            case Opcode::MUL: return checked(static_cast<long long>(a) * b);
            default: throw std::runtime_error("invalid ALU opcode");
        }
    }

    std::vector<Snapshot> Simulator::run(const std::vector<Instruction> &p) {
        regs_ = RegisterFile{};
        memory_ = Memory{};
        pc_ = 0;
        cycles_ = 0;
        halted_ = false;
        std::vector<Snapshot> trace(1);
        trace[0].instruction = "READY";
        while (!halted_) {
            const auto &i = p.at(pc_);
            Snapshot s;
            s.instruction = i.text;
            switch (i.op) {
                case Opcode::MOVI: regs_.write(i.a, i.imm);
                    cycles_ += 1;
                    break;
                case Opcode::LOAD: regs_.write(i.a, memory_.read(i.b));
                    cycles_ += 5;
                    break;
                case Opcode::STORE: s.writeAddress = i.b;
                    s.writeValue = regs_.read(i.a);
                    memory_.write(i.b, s.writeValue);
                    cycles_ += 5;
                    break;
                case Opcode::ADD:
                case Opcode::SUB:
                case Opcode::MUL: regs_.write(i.a, ALU::compute(i.op, regs_.read(i.b), regs_.read(i.c)));
                    cycles_ += i.op == Opcode::MUL ? 2 : 1;
                    break;
                case Opcode::HALT: halted_ = true;
                    cycles_ += 1;
                    break;
            }
            ++pc_;
            s.pc = pc_;
            s.cycles = cycles_;
            s.regs = regs_.data();
            s.halted = halted_;
            trace.push_back(s);
        }
        return trace;
    }

    void writeJson(std::ostream &o, const std::vector<Snapshot> &trace) {
        o << "{\"trace\":[";
        bool first = true;
        for (const auto &s: trace) {
            if (!first)o << ',';
            first = false;
            o << "{\"pc\":" << s.pc << ",\"cycles\":" << s.cycles << ",\"instruction\":" << quote(s.instruction) <<
                    ",\"halted\":" << (s.halted ? "true" : "false") << ",\"registers\":[";
            for (int i = 0; i < RegisterCount; ++i) {
                if (i)o << ',';
                o << s.regs[i];
            }
            o << "],\"writeAddress\":" << s.writeAddress << ",\"writeValue\":" << s.writeValue << '}';
        }
        o << "]}\n";
    }
}
