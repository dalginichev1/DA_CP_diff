#include "normalize.hpp"

#include <cctype>

namespace
{
bool isWs(char c)
{
    return std::isspace(static_cast<unsigned char>(c)) != 0;
}
} 

std::string expandTabsStr(const std::string& s, int startCol)
{
    std::string r;
    int col = startCol;

    for (char c : s)
    {
        if (c == '\t')
        {
            int n = 8 - (col % 8);
            r.append(n, ' ');
            col += n;
        }
        else
        {
            r += c;
            ++col;
        }
    }
    return r;
}

std::string normalize(const std::string& line, const Options& o)
{
    std::string s = o.ignoreTabExpansion ? expandTabsStr(line) : line;

    if (o.ignoreAllSpace)
    {
        std::string r;
        for (char c : s)
            if (!isWs(c)) r += c;
        s = r;
    }
    else if (o.ignoreSpaceChange)
    {
        std::string r;
        size_t i = 0;
        while (i < s.size())
        {
            if (isWs(s[i]))
            {
                while (i < s.size() && isWs(s[i])) ++i;
                if (i < s.size()) r += ' '; 
            }
            else r += s[i++];
        }
        s = r;
    }
    else if (o.ignoreTrailing)
    {
        while (!s.empty() && isWs(s.back())) s.pop_back();
    }

    if (o.ignoreCase)
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));

    return s;
}

bool isBlankLine(const std::string& raw, const std::string& key, const Options& o)
{
    if (raw.empty()) return true;

    bool wsIgnored = o.ignoreAllSpace || o.ignoreSpaceChange ||
                     o.ignoreTrailing || o.ignoreTabExpansion;
    return wsIgnored && key.empty();
}