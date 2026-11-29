#include "simulator.h"
#include <iostream>
#include <fstream>
#include <stdexcept>
int main(int argc,char** argv){try{
 mini::HardwareConfig h;std::string file;
 for(int i=1;i<argc;++i){std::string a=argv[i];if(a=="--lanes"||a=="--macs"||a=="--clock"){if(++i>=argc)throw std::runtime_error("missing option value");std::size_t pos=0;int v=std::stoi(argv[i],&pos);if(pos!=std::string(argv[i]).size()||v<1||v>65536)throw std::runtime_error("invalid hardware option");if(a=="--lanes")h.lanes=v;else if(a=="--macs")h.macs=v;else h.clockMHz=v;}else if(file.empty())file=a;else throw std::runtime_error("unexpected argument");}
 mini::Simulator sim(h);if(file.empty())mini::writeJson(std::cout,sim.run(mini::Decoder::parse(std::cin)));else{std::ifstream f(file);if(!f)throw std::runtime_error("cannot open input file");mini::writeJson(std::cout,sim.run(mini::Decoder::parse(f)));}return 0;
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}}
