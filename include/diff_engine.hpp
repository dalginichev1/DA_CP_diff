#pragma once

#include <ostream>

#include "file_data.hpp"
#include "options.hpp"

bool computeDiff(const FileData& f1, const FileData& f2, const Options& opt, std::ostream& out);