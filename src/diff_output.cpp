#include "diff_output.hpp"

#include "normalize.hpp"

namespace
{
void printLines(std::ostream& out, const FileData& f, int s, int e, const char* prefix, const Options& o)
{
    for (int i = s; i < e; ++i)
    {
        out << prefix;
        if (o.expandTabs) out << expandTabsStr(f.lines[i]);
        else out << f.lines[i];
        out << "\n";

        if (i == (int)f.lines.size() - 1 && f.noNewlineAtEnd)
            out << "\\ No newline at end of file\n";
    }
}
} 

std::string rangeStr(int a, int b)
{
    return a == b ? std::to_string(a) : std::to_string(a) + "," + std::to_string(b);
}

void printHunk(std::ostream& out, const Hunk& h, const FileData& f1, const FileData& f2, const Options& o)
{
    int n1 = h.e1 - h.s1, n2 = h.e2 - h.s2;

    if (n1 == 0)
        out << h.s1 << "a" << rangeStr(h.s2 + 1, h.e2) << "\n";
    else if (n2 == 0)
        out << rangeStr(h.s1 + 1, h.e1) << "d" << h.s2 << "\n";
    else
        out << rangeStr(h.s1 + 1, h.e1) << "c" << rangeStr(h.s2 + 1, h.e2) << "\n";

    printLines(out, f1, h.s1, h.e1, "< ", o);
    if (n1 > 0 && n2 > 0) out << "---\n";
    printLines(out, f2, h.s2, h.e2, "> ", o);
}