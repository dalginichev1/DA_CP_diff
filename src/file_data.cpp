#include "file_data.hpp"

#include <fstream>
#include <sstream>

FileData parseText(const std::string& content)
{
    FileData fd;
    size_t start = 0;

    while (start < content.size())
    {
        size_t pos = content.find('\n', start);
        if (pos == std::string::npos)
        {
            fd.lines.push_back(content.substr(start));
            fd.noNewlineAtEnd = true;
            break;
        }
        fd.lines.push_back(content.substr(start, pos - start));
        start = pos + 1;
    }
    return fd;
}

bool readFile(const std::string& path, FileData& fd, std::istream& in)
{
    std::ostringstream ss;

    if (path == "-")
        ss << in.rdbuf();
    else
    {
        std::ifstream f(path, std::ios::binary);
        if (!f) return false;
        ss << f.rdbuf();
    }

    fd = parseText(ss.str());
    return true;
}