#pragma once
#include "simulator.h"
namespace mini {
class VectorUnit { public: static std::vector<Word> compute(const Memory&,const Instruction&); };
class MatrixUnit { public: static std::vector<Word> compute(const Memory&,const Instruction&); };
class PerformanceModel { public: static void estimate(const Instruction&,const HardwareConfig&,Snapshot&); };
}
