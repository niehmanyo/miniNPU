#include "compute_units.h"
#include <limits>
#include <stdexcept>
#include <algorithm>
namespace mini {
namespace {
void range(int start,int length){if(start<0||length<=0||start>=MemoryCount||length>MemoryCount-start)throw std::runtime_error("memory range out of bounds");}
Word checked(std::int64_t v){if(v<std::numeric_limits<Word>::min()||v>std::numeric_limits<Word>::max())throw std::runtime_error("INT32 overflow");return static_cast<Word>(v);}
void accumulate(std::int64_t& a,Word x,Word y){auto p=std::int64_t(x)*y;if((p>0&&a>std::numeric_limits<std::int64_t>::max()-p)||(p<0&&a<std::numeric_limits<std::int64_t>::min()-p))throw std::runtime_error("INT64 accumulator overflow");a+=p;}
std::uint64_t ceildiv(std::uint64_t n,int d){return (n+d-1)/d;}
}
std::vector<Word> VectorUnit::compute(const Memory& mem,const Instruction& i){
 range(i.b,i.n);if(i.op!=Opcode::RELU)range(i.c,i.n);if(i.op!=Opcode::VDOT)range(i.a,i.n);
 std::vector<Word> out;std::int64_t acc=0;
 for(int j=0;j<i.n;++j){auto a=mem.read(i.b+j);if(i.op==Opcode::RELU)out.push_back(std::max(Word(0),a));else {auto b=mem.read(i.c+j);if(i.op==Opcode::VDOT)accumulate(acc,a,b);else out.push_back(ALU::compute(i.op==Opcode::VADD?Opcode::ADD:Opcode::MUL,a,b));}}
 if(i.op==Opcode::VDOT)out.push_back(checked(acc));
 return out;
}
std::vector<Word> MatrixUnit::compute(const Memory& mem,const Instruction& i){
 range(i.b,i.m*i.k);range(i.c,i.k*i.n);range(i.a,i.m*i.n);std::vector<Word> out;
 for(int r=0;r<i.m;++r)for(int c=0;c<i.n;++c){std::int64_t acc=0;for(int k=0;k<i.k;++k)accumulate(acc,mem.read(i.b+r*i.k+k),mem.read(i.c+k*i.n+c));out.push_back(checked(acc));}
 return out;
}
void PerformanceModel::estimate(const Instruction& i,const HardwareConfig& h,Snapshot& s){
 if(i.op==Opcode::MATMUL){auto mac=std::uint64_t(i.m)*i.k*i.n;s.operations=2*mac;s.computeCycles=ceildiv(mac,h.macs);s.memoryWords=i.m*i.k+i.k*i.n+i.m*i.n;}
 else {s.operations=std::uint64_t(i.n)*(i.op==Opcode::VDOT?2:1);s.computeCycles=ceildiv(i.n,h.lanes);s.memoryWords=std::uint64_t(i.n)*(i.op==Opcode::RELU||i.op==Opcode::VDOT?2:3);}
}
}
