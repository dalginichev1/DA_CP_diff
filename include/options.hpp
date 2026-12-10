#pragma once

struct Options
{
    bool ignoreCase = false;         // -i
    bool ignoreTabExpansion = false; // -E
    bool ignoreTrailing = false;     // -Z
    bool ignoreSpaceChange = false;  // -b
    bool ignoreAllSpace = false;     // -w
    bool ignoreBlankLines = false;   // -B
    bool expandTabs = false;         // -t
};