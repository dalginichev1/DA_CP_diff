#include <iostream>
#include <string>
#include <vector>

#include "cli.hpp"

int main(int argc, char* argv[])
{
    std::ios::sync_with_stdio(false);
    std::cin.tie(nullptr);

    std::vector<std::string> args(argv + 1, argv + argc);
    return runDiff(args, std::cin, std::cout, std::cerr);
}