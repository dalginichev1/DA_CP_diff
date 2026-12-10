#pragma once

#include <istream>
#include <ostream>
#include <string>
#include <vector>

#include "options.hpp"

bool parseArgs(const std::vector<std::string>& args, Options& opt,
               std::vector<std::string>& files, std::string& err);

int runDiff(const std::vector<std::string>& args, std::istream& in, std::ostream& out,
            std::ostream& err);