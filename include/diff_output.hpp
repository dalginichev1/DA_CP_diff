#pragma once

#include <ostream>
#include <string>

#include "file_data.hpp"
#include "options.hpp"

struct Hunk
{
    int s1, e1, s2, e2;
};

std::string rangeStr(int a, int b);

void printHunk(std::ostream& out, const Hunk& h, const FileData& f1, const FileData& f2, const Options& o);