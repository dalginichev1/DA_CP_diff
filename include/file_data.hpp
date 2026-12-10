#pragma once

#include <istream>
#include <string>
#include <vector>

struct FileData
{
    std::vector<std::string> lines; 
    bool noNewlineAtEnd = false;    
};

FileData parseText(const std::string& content);

bool readFile(const std::string& path, FileData& fd, std::istream& in);