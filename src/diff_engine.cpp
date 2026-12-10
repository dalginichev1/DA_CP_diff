#include "diff_engine.hpp"

#include <unordered_map>
#include <vector>

#include "diff_output.hpp"
#include "myers.hpp"
#include "normalize.hpp"

namespace
{
void toIds(const FileData& f, const Options& opt, std::unordered_map<std::string, int>& ids,
           std::vector<int>& res, std::vector<char>& blank)
{
    res.resize(f.lines.size());
    blank.resize(f.lines.size());

    for (size_t i = 0; i < f.lines.size(); ++i)
    {
        std::string key = normalize(f.lines[i], opt);
        blank[i] = isBlankLine(f.lines[i], key, opt);

        if (f.noNewlineAtEnd && i + 1 == f.lines.size()) key += '\x01';

        auto it = ids.emplace(key, (int)ids.size()).first;
        res[i] = it->second;
    }
}

std::vector<Hunk> buildHunks(const std::vector<std::pair<int, int>>& matches, int n, int m)
{
    std::vector<Hunk> hunks;
    int i = 0, j = 0;

    for (const auto& p : matches)
    {
        if (i < p.first || j < p.second) hunks.push_back({i, p.first, j, p.second});
        i = p.first + 1;
        j = p.second + 1;
    }
    if (i < n || j < m) hunks.push_back({i, n, j, m});

    return hunks;
}
} 

bool computeDiff(const FileData& f1, const FileData& f2, const Options& opt, std::ostream& out)
{
    std::unordered_map<std::string, int> ids;
    std::vector<int> a, b;
    std::vector<char> blankA, blankB;

    toIds(f1, opt, ids, a, blankA);
    toIds(f2, opt, ids, b, blankB);

    std::vector<Hunk> hunks = buildHunks(myersMatches(a, b), (int)a.size(), (int)b.size());

    bool printed = false;
    for (const Hunk& h : hunks)
    {
        if (opt.ignoreBlankLines)
        {
            bool allBlank = true;
            for (int x = h.s1; x < h.e1 && allBlank; ++x)
                if (!blankA[x]) allBlank = false;
            for (int x = h.s2; x < h.e2 && allBlank; ++x)
                if (!blankB[x]) allBlank = false;
            if (allBlank) continue;
        }

        printHunk(out, h, f1, f2, opt);
        printed = true;
    }
    return printed;
}