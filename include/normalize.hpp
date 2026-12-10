#pragma once

#include <string>

#include "options.hpp"

std::string expandTabsStr(const std::string& s, int startCol = 0);

std::string normalize(const std::string& line, const Options& o);

bool isBlankLine(const std::string& raw, const std::string& key, const Options& o);