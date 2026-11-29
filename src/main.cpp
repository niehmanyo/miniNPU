#include "simulator.h"
#include <iostream>
#include <fstream>

int main(int argc, char **argv) {
    try {
        mini::Simulator sim;
        if (argc == 1) {
            mini::writeJson(std::cout, sim.run(mini::Decoder::parse(std::cin)));
        }
        else if (argc == 2) {
            std::ifstream f(argv[1]);
            if (!f)throw std::runtime_error("cannot open input file");
            mini::writeJson(std::cout, sim.run(mini::Decoder::parse(f)));
        } else throw std::runtime_error("usage: mininpu [program.asm]");
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}

/**/
