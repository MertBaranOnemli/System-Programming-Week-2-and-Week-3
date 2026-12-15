// Student Information System - command line entry point.
// All logic lives in the sis_core library (see commands.cpp) so it can be
// tested; main() only wires up logging and the standard streams.

#include <iostream>
#include <string>
#include <vector>

#include "sis/commands.hpp"
#include "sis/logger.hpp"

int main(int argc, char* argv[]) {
    sis::Logger::init_from_env();
    const std::vector<std::string> args(argv + 1, argv + argc);
    return sis::run(args, std::cout, std::cerr);
}
