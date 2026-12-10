#include "cli.hpp"

#include "diff_engine.hpp"
#include "file_data.hpp"

bool parseArgs(const std::vector<std::string>& args, Options& opt,
               std::vector<std::string>& files, std::string& err)
{
    bool optionsEnded = false;

    for (const std::string& arg : args)
    {
        if (optionsEnded || arg == "-" || arg.empty() || arg[0] != '-')
        {
            files.push_back(arg);
            continue;
        }
        if (arg == "--")
        {
            optionsEnded = true;
            continue;
        }

        if (arg.rfind("--", 0) == 0)
        {
            if (arg == "--ignore-case") opt.ignoreCase = true;
            else if (arg == "--ignore-tab-expansion") opt.ignoreTabExpansion = true;
            else if (arg == "--ignore-trailing-space") opt.ignoreTrailing = true;
            else if (arg == "--ignore-space-change") opt.ignoreSpaceChange = true;
            else if (arg == "--ignore-all-space") opt.ignoreAllSpace = true;
            else if (arg == "--ignore-blank-lines") opt.ignoreBlankLines = true;
            else if (arg == "--expand-tabs") opt.expandTabs = true;
            else
            {
                err = "diff: unrecognized option '" + arg + "'\n";
                return false;
            }
            continue;
        }

        for (size_t c = 1; c < arg.size(); ++c) 
        {
            switch (arg[c])
            {
                case 'i': opt.ignoreCase = true; break;
                case 'E': opt.ignoreTabExpansion = true; break;
                case 'Z': opt.ignoreTrailing = true; break;
                case 'b': opt.ignoreSpaceChange = true; break;
                case 'w': opt.ignoreAllSpace = true; break;
                case 'B': opt.ignoreBlankLines = true; break;
                case 't': opt.expandTabs = true; break;
                default:
                    err = std::string("diff: invalid option -- '") + arg[c] + "'\n";
                    return false;
            }
        }
    }

    if (files.size() != 2)
    {
        err = "Usage: diff [OPTION]... FILE1 FILE2\n";
        return false;
    }
    return true;
}

int runDiff(const std::vector<std::string>& args, std::istream& in, std::ostream& out,
            std::ostream& err)
{
    Options opt;
    std::vector<std::string> files;
    std::string msg;

    if (!parseArgs(args, opt, files, msg))
    {
        err << msg;
        return 2;
    }

    FileData f1, f2;
    if (!readFile(files[0], f1, in))
    {
        err << "diff: " << files[0] << ": No such file or directory\n";
        return 2;
    }
    if (!readFile(files[1], f2, in))
    {
        err << "diff: " << files[1] << ": No such file or directory\n";
        return 2;
    }

    return computeDiff(f1, f2, opt, out) ? 1 : 0;
}