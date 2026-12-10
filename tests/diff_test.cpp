

#include <gtest/gtest.h>

#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

#include "cli.hpp"
#include "diff_engine.hpp"
#include "diff_output.hpp"
#include "file_data.hpp"
#include "myers.hpp"
#include "normalize.hpp"
#include "options.hpp"

using namespace std;

namespace fs = std::filesystem;

using Matches = vector<pair<int, int>>;






static Options Opts(const string& flags)
{
    Options o;
    vector<string> files;
    string err;
    vector<string> args = {"-" + flags, "x", "y"};
    if (flags.empty()) args = {"x", "y"};
    EXPECT_TRUE(parseArgs(args, o, files, err)) << err;
    return o;
}


static string D(const string& a, const string& b, const Options& o = Options(), int* rc = nullptr)
{
    ostringstream out;
    bool differs = computeDiff(parseText(a), parseText(b), o, out);
    if (rc) *rc = differs ? 1 : 0;
    return out.str();
}

static string D(const string& a, const string& b, const string& flags)
{
    return D(a, b, Opts(flags));
}


static string Join(const vector<string>& lines)
{
    string s;
    for (const string& l : lines) s += l + "\n";
    return s;
}


static int LcsLen(const vector<int>& a, const vector<int>& b)
{
    vector<vector<int>> dp(a.size() + 1, vector<int>(b.size() + 1, 0));
    for (size_t i = 1; i <= a.size(); ++i)
        for (size_t j = 1; j <= b.size(); ++j)
            dp[i][j] = a[i - 1] == b[j - 1] ? dp[i - 1][j - 1] + 1 : max(dp[i - 1][j], dp[i][j - 1]);
    return dp[a.size()][b.size()];
}



static vector<string> ApplyNormalDiff(const vector<string>& a, const string& text, bool& ok)
{
    ok = true;
    vector<string> res;
    size_t pos = 0;
    istringstream in(text);
    string line;

    auto parseRange = [](const string& s, int& x, int& y)
    {
        size_t c = s.find(',');
        x = stoi(s.substr(0, c));
        y = c == string::npos ? x : stoi(s.substr(c + 1));
    };

    while (getline(in, line))
    {
        size_t p = line.find_first_of("acd");
        if (p == string::npos) { ok = false; return res; }

        char op = line[p];
        int l1, l2, r1, r2;
        parseRange(line.substr(0, p), l1, l2);
        parseRange(line.substr(p + 1), r1, r2);

        size_t startA = op == 'a' ? l1 : l1 - 1;
        while (pos < startA && pos < a.size()) res.push_back(a[pos++]);

        int del = op == 'a' ? 0 : l2 - l1 + 1;
        int add = op == 'd' ? 0 : r2 - r1 + 1;

        for (int k = 0; k < del; ++k)
        {
            if (!getline(in, line) || line.rfind("< ", 0) != 0) { ok = false; return res; }
            if (pos >= a.size() || a[pos] != line.substr(2)) { ok = false; return res; }
            ++pos;
        }
        if (op == 'c')
        {
            if (!getline(in, line) || line != "---") { ok = false; return res; }
        }
        for (int k = 0; k < add; ++k)
        {
            if (!getline(in, line) || line.rfind("> ", 0) != 0) { ok = false; return res; }
            res.push_back(line.substr(2));
        }
    }
    while (pos < a.size()) res.push_back(a[pos++]);
    return res;
}

static int CountChangeLines(const string& text)
{
    int c = 0;
    istringstream in(text);
    string l;
    while (getline(in, l))
        if (l.rfind("< ", 0) == 0 || l.rfind("> ", 0) == 0) ++c;
    return c;
}





TEST(ExpandTabs, SingleTabAfterOneChar)
{
    EXPECT_EQ(expandTabsStr("a\tb"), "a       b"); 
}

TEST(ExpandTabs, TabAtColumnZero)
{
    EXPECT_EQ(expandTabsStr("\t"), string(8, ' '));
}

TEST(ExpandTabs, TabAtColumnEightGivesFullWidth)
{
    EXPECT_EQ(expandTabsStr("12345678\tx"), "12345678" + string(8, ' ') + "x");
}

TEST(ExpandTabs, StartColumnShiftsStops)
{
    EXPECT_EQ(expandTabsStr("\t", 2), string(6, ' '));
}





TEST(Normalize, DefaultKeepsEverything)
{
    EXPECT_EQ(normalize("  A \t b  ", Options()), "  A \t b  ");
}

TEST(Normalize, IgnoreCase)
{
    EXPECT_EQ(normalize("HeLLo", Opts("i")), "hello");
}

TEST(Normalize, IgnoreAllSpaceRemovesEverything)
{
    EXPECT_EQ(normalize("  a \t b  c ", Opts("w")), "abc");
}

TEST(Normalize, IgnoreSpaceChangeCollapsesRuns)
{
    EXPECT_EQ(normalize("a   \t b", Opts("b")), "a b");
}

TEST(Normalize, IgnoreSpaceChangeDropsTrailing)
{
    EXPECT_EQ(normalize("a b   ", Opts("b")), "a b");
}

TEST(Normalize, IgnoreSpaceChangeKeepsLeadingAsSingleSpace)
{
    EXPECT_EQ(normalize("    a", Opts("b")), " a");
}

TEST(Normalize, IgnoreTrailingOnlyTrims)
{
    EXPECT_EQ(normalize("  a  b \t", Opts("Z")), "  a  b");
}

TEST(Normalize, IgnoreTabExpansionTurnsTabsIntoSpaces)
{
    EXPECT_EQ(normalize("a\tb", Opts("E")), "a       b");
}

TEST(Normalize, AllSpaceWinsOverSpaceChange)
{
    EXPECT_EQ(normalize("a  b", Opts("wb")), "ab");
}





TEST(BlankLine, EmptyIsAlwaysBlank)
{
    EXPECT_TRUE(isBlankLine("", "", Options()));
}

TEST(BlankLine, SpacesAreNotBlankWithoutWhitespaceOptions)
{
    EXPECT_FALSE(isBlankLine("  ", "  ", Options()));
}

TEST(BlankLine, SpacesAreBlankWithIgnoreAllSpace)
{
    Options o = Opts("w");
    EXPECT_TRUE(isBlankLine("  ", normalize("  ", o), o));
}





TEST(ParseText, EmptyText)
{
    FileData f = parseText("");
    EXPECT_EQ(f.lines.size(), 0u);
    EXPECT_FALSE(f.noNewlineAtEnd);
}

TEST(ParseText, SingleLineWithNewline)
{
    FileData f = parseText("a\n");
    EXPECT_EQ(f.lines, vector<string>({"a"}));
    EXPECT_FALSE(f.noNewlineAtEnd);
}

TEST(ParseText, SingleLineWithoutNewline)
{
    FileData f = parseText("a");
    EXPECT_EQ(f.lines, vector<string>({"a"}));
    EXPECT_TRUE(f.noNewlineAtEnd);
}

TEST(ParseText, TwoLinesNoTrailingNewline)
{
    FileData f = parseText("a\nb");
    EXPECT_EQ(f.lines, vector<string>({"a", "b"}));
    EXPECT_TRUE(f.noNewlineAtEnd);
}

TEST(ParseText, OnlyNewlineIsOneEmptyLine)
{
    FileData f = parseText("\n");
    EXPECT_EQ(f.lines, vector<string>({""}));
    EXPECT_FALSE(f.noNewlineAtEnd);
}





TEST(RangeStr, SingleNumber)
{
    EXPECT_EQ(rangeStr(5, 5), "5");
}

TEST(RangeStr, Range)
{
    EXPECT_EQ(rangeStr(3, 7), "3,7");
}





static void ExpectValidMatches(const vector<int>& a, const vector<int>& b,
                               const vector<pair<int, int>>& m)
{
    int pi = -1, pj = -1;
    for (auto& p : m)
    {
        ASSERT_TRUE(p.first >= 0 && p.first < (int)a.size());
        ASSERT_TRUE(p.second >= 0 && p.second < (int)b.size());
        EXPECT_EQ(a[p.first], b[p.second]);
        EXPECT_GT(p.first, pi);
        EXPECT_GT(p.second, pj);
        pi = p.first;
        pj = p.second;
    }
}

TEST(Myers, BothEmpty)
{
    EXPECT_TRUE(myersMatches({}, {}).empty());
}

TEST(Myers, IdenticalSequences)
{
    vector<int> a = {1, 2, 3, 4};
    auto m = myersMatches(a, a);
    ASSERT_EQ(m.size(), 4u);
    for (int i = 0; i < 4; ++i) EXPECT_EQ(m[i], make_pair(i, i));
}

TEST(Myers, CompletelyDifferent)
{
    EXPECT_TRUE(myersMatches({1, 2, 3}, {4, 5, 6}).empty());
}

TEST(Myers, SubsequenceIsFoundFully)
{
    vector<int> a = {1, 2, 3, 4}, b = {2, 4};
    auto m = myersMatches(a, b);
    EXPECT_EQ(m, Matches({{1, 0}, {3, 1}}));
}

TEST(Myers, ReversedSequenceHasLcsOne)
{
    vector<int> a = {1, 2, 3, 4, 5}, b = {5, 4, 3, 2, 1};
    auto m = myersMatches(a, b);
    EXPECT_EQ((int)m.size(), 1);
    ExpectValidMatches(a, b, m);
}

TEST(Myers, RepeatedValues)
{
    vector<int> a = {1, 1, 1, 1}, b = {1, 1};
    auto m = myersMatches(a, b);
    EXPECT_EQ((int)m.size(), 2);
    ExpectValidMatches(a, b, m);
}

TEST(Myers, OneInsertionInTheMiddle)
{
    vector<int> a = {1, 2, 3, 4, 5}, b = {1, 2, 9, 3, 4, 5};
    auto m = myersMatches(a, b);
    EXPECT_EQ((int)m.size(), 5);
    ExpectValidMatches(a, b, m);
}

TEST(Myers, RandomMatchesDpLcsLength)
{
    mt19937 rng(12345);
    for (int iter = 0; iter < 400; ++iter)
    {
        int alpha = 2 + rng() % 6;
        int n = rng() % 40, m = rng() % 40;
        vector<int> a(n), b(m);
        for (int& x : a) x = rng() % alpha;
        for (int& x : b) x = rng() % alpha;

        auto res = myersMatches(a, b);
        ExpectValidMatches(a, b, res);
        ASSERT_EQ((int)res.size(), LcsLen(a, b));
    }
}

TEST(Myers, SimilarSequencesMatchDpLcsLength)
{
    mt19937 rng(777);
    for (int iter = 0; iter < 200; ++iter)
    {
        int n = 50 + rng() % 100;
        vector<int> a(n);
        for (int& x : a) x = rng() % 10;
        vector<int> b = a;
        for (int e = rng() % 8; e > 0; --e)
        {
            int op = rng() % 3;
            if (op == 0 && !b.empty()) b.erase(b.begin() + rng() % b.size());
            else if (op == 1) b.insert(b.begin() + rng() % (b.size() + 1), 100 + rng() % 5);
            else if (!b.empty()) b[rng() % b.size()] = 200 + rng() % 5;
        }
        auto res = myersMatches(a, b);
        ExpectValidMatches(a, b, res);
        ASSERT_EQ((int)res.size(), LcsLen(a, b));
    }
}





TEST(Diff, IdenticalFilesGiveNoOutput)
{
    int rc = -1;
    EXPECT_EQ(D("a\nb\n", "a\nb\n", Options(), &rc), "");
    EXPECT_EQ(rc, 0);
}

TEST(Diff, AppendOneLine)
{
    EXPECT_EQ(D("a\n", "a\nb\n"), "1a2\n> b\n");
}

TEST(Diff, PrependLine)
{
    EXPECT_EQ(D("b\n", "a\nb\n"), "0a1\n> a\n");
}

TEST(Diff, DeleteLastLine)
{
    EXPECT_EQ(D("a\nb\n", "a\n"), "2d1\n< b\n");
}

TEST(Diff, DeleteRange)
{
    EXPECT_EQ(D("a\nb\nc\nd\n", "a\nd\n"), "2,3d1\n< b\n< c\n");
}

TEST(Diff, ChangeSingleLine)
{
    EXPECT_EQ(D("a\n", "b\n"), "1c1\n< a\n---\n> b\n");
}

TEST(Diff, ChangeRangeIntoLongerRange)
{
    EXPECT_EQ(D("a\nb\n", "x\ny\nz\n"), "1,2c1,3\n< a\n< b\n---\n> x\n> y\n> z\n");
}

TEST(Diff, TwoSeparateHunks)
{
    EXPECT_EQ(D("a\nb\nc\nd\ne\n", "a\nB\nc\nd\nE\n"),
              "2c2\n< b\n---\n> B\n5c5\n< e\n---\n> E\n");
}

TEST(Diff, EmptyFirstFile)
{
    EXPECT_EQ(D("", "a\nb\n"), "0a1,2\n> a\n> b\n");
}

TEST(Diff, EmptySecondFile)
{
    EXPECT_EQ(D("a\nb\n", ""), "1,2d0\n< a\n< b\n");
}

TEST(Diff, SingleBlankLineVersusEmptyFile)
{
    EXPECT_EQ(D("\n", ""), "1d0\n< \n");
}

TEST(Diff, BlankLineInsertion)
{
    EXPECT_EQ(D("a\nb\n", "a\n\nb\n"), "1a2\n> \n");
}

TEST(Diff, DiffIsCaseSensitiveByDefault)
{
    EXPECT_EQ(D("Hello\n", "hello\n"), "1c1\n< Hello\n---\n> hello\n");
}

TEST(Diff, WhitespaceMattersByDefault)
{
    EXPECT_NE(D("a b\n", "a  b\n"), "");
}





TEST(NoNewline, MissingVersusPresent)
{
    EXPECT_EQ(D("a", "a\n"),
              "1c1\n< a\n\\ No newline at end of file\n---\n> a\n");
}

TEST(NoNewline, PresentVersusMissing)
{
    EXPECT_EQ(D("a\n", "a"),
              "1c1\n< a\n---\n> a\n\\ No newline at end of file\n");
}

TEST(NoNewline, BothMissingAndEqual)
{
    EXPECT_EQ(D("a\nb", "a\nb"), "");
}

TEST(NoNewline, BothMissingAndDifferent)
{
    EXPECT_EQ(D("a\nb", "a\nc"),
              "2c2\n< b\n\\ No newline at end of file\n---\n> c\n\\ No newline at end of file\n");
}





TEST(OptI, IgnoresCase)
{
    int rc = -1;
    EXPECT_EQ(D("Hello\n", "hello\n", Opts("i"), &rc), "");
    EXPECT_EQ(rc, 0);
}

TEST(OptI, StillFindsRealDifferences)
{
    EXPECT_EQ(D("A\nb\n", "a\nc\n", "i"), "2c2\n< b\n---\n> c\n");
}

TEST(OptI, OutputKeepsOriginalText)
{
    EXPECT_EQ(D("Hello X\n", "hello Y\n", "i"), "1c1\n< Hello X\n---\n> hello Y\n");
}

TEST(OptW, IgnoresAllWhitespace)
{
    EXPECT_EQ(D("a b c\n", "abc\n", "w"), "");
}

TEST(OptW, StillFindsRealDifferences)
{
    EXPECT_EQ(D("a b\n", "a c\n", "w"), "1c1\n< a b\n---\n> a c\n");
}

TEST(OptB, TreatsRunsOfSpacesAsOne)
{
    EXPECT_EQ(D("a  b\n", "a b\n", "b"), "");
}

TEST(OptB, DoesNotRemoveSpaceBetweenWordsCompletely)
{
    EXPECT_NE(D("a b\n", "ab\n", "b"), "");
}

TEST(OptB, IgnoresTrailingSpace)
{
    EXPECT_EQ(D("a b  \n", "a b\n", "b"), "");
}

TEST(OptZ, IgnoresTrailingSpace)
{
    EXPECT_EQ(D("a  \n", "a\n", "Z"), "");
}

TEST(OptZ, DoesNotIgnoreLeadingSpace)
{
    EXPECT_NE(D("  a\n", "a\n", "Z"), "");
}

TEST(OptBigB, IgnoresInsertedBlankLine)
{
    int rc = -1;
    EXPECT_EQ(D("a\nb\n", "a\n\nb\n", Opts("B"), &rc), "");
    EXPECT_EQ(rc, 0);
}

TEST(OptBigB, WithoutOptionBlankLineIsReported)
{
    EXPECT_NE(D("a\nb\n", "a\n\nb\n"), "");
}

TEST(OptBigB, HunkWithNonBlankLineIsStillPrinted)
{
    EXPECT_NE(D("a\n\nb\n", "a\nc\n", "B"), "");
}

TEST(OptBigB, WhitespaceOnlyLineIsNotBlankWithoutOtherOptions)
{
    EXPECT_NE(D("a\nb\n", "a\n  \nb\n", "B"), "");
}

TEST(OptBigB, WhitespaceOnlyLineIsBlankWithW)
{
    EXPECT_EQ(D("a\nb\n", "a\n  \nb\n", "Bw"), "");
}

TEST(OptE, TabEqualsSpaces)
{
    EXPECT_EQ(D("a\tb\n", "a       b\n", "E"), "");
}

TEST(OptE, TabIsNotEqualToOneSpace)
{
    EXPECT_NE(D("a\tb\n", "a b\n", "E"), "");
}

TEST(OptT, ExpandsTabsInOutput)
{
    EXPECT_EQ(D("a\tb\n", "a\tc\n", "t"),
              "1c1\n< a       b\n---\n> a       c\n");
}

TEST(OptT, ColumnsStartFromZeroWithoutPrefix)
{
    EXPECT_EQ(D("  C\t\n", "x\n", "t"),
              "1c1\n<   C     \n---\n> x\n");
}

TEST(OptCombined, IgnoreCaseAndAllSpace)
{
    EXPECT_EQ(D("Hello  World\n", "helloworld\n", "iw"), "");
}

TEST(OptCombined, CaseAndSpaceChange)
{
    EXPECT_EQ(D("A  B\n", "a b\n", "ib"), "");
}

TEST(OptCombined, NoNewlineIsStillDetectedWithW)
{
    EXPECT_NE(D("a", "a\n", "w"), "");
}

TEST(OptCombined, AllOptionsTogetherOnEqualText)
{
    EXPECT_EQ(D("Hello\t World  \n\nX\n", "hello world\nx\n", "iEZbwBt"), "");
}





TEST(Args, EachShortOptionSetsItsFlag)
{
    Options o;
    EXPECT_TRUE(Opts("i").ignoreCase);
    EXPECT_TRUE(Opts("E").ignoreTabExpansion);
    EXPECT_TRUE(Opts("Z").ignoreTrailing);
    EXPECT_TRUE(Opts("b").ignoreSpaceChange);
    EXPECT_TRUE(Opts("w").ignoreAllSpace);
    EXPECT_TRUE(Opts("B").ignoreBlankLines);
    EXPECT_TRUE(Opts("t").expandTabs);
    (void)o;
}

TEST(Args, CombinedShortOptions)
{
    Options o = Opts("iwB");
    EXPECT_TRUE(o.ignoreCase);
    EXPECT_TRUE(o.ignoreAllSpace);
    EXPECT_TRUE(o.ignoreBlankLines);
    EXPECT_FALSE(o.expandTabs);
}

TEST(Args, LongOptions)
{
    Options o; vector<string> f; string e;
    vector<string> args = {"--ignore-case", "--ignore-tab-expansion", "--ignore-trailing-space",
                           "--ignore-space-change", "--ignore-all-space", "--ignore-blank-lines",
                           "--expand-tabs", "a", "b"};
    EXPECT_TRUE(parseArgs(args, o, f, e));
    EXPECT_TRUE(o.ignoreCase && o.ignoreTabExpansion && o.ignoreTrailing && o.ignoreSpaceChange &&
                o.ignoreAllSpace && o.ignoreBlankLines && o.expandTabs);
}

TEST(Args, UnknownShortOptionFails)
{
    Options o; vector<string> f; string e;
    EXPECT_FALSE(parseArgs({"-q", "a", "b"}, o, f, e));
    EXPECT_NE(e.find("invalid option"), string::npos);
}

TEST(Args, UnknownLongOptionFails)
{
    Options o; vector<string> f; string e;
    EXPECT_FALSE(parseArgs({"--nope", "a", "b"}, o, f, e));
    EXPECT_NE(e.find("unrecognized option"), string::npos);
}

TEST(Args, NoFilesFails)
{
    Options o; vector<string> f; string e;
    EXPECT_FALSE(parseArgs({}, o, f, e));
    EXPECT_NE(e.find("Usage"), string::npos);
}

TEST(Args, ThreeFilesFails)
{
    Options o; vector<string> f; string e;
    EXPECT_FALSE(parseArgs({"a", "b", "c"}, o, f, e));
}

TEST(Args, DoubleDashEndsOptions)
{
    Options o; vector<string> f; string e;
    EXPECT_TRUE(parseArgs({"--", "-i", "b"}, o, f, e));
    EXPECT_FALSE(o.ignoreCase);
    EXPECT_EQ(f, vector<string>({"-i", "b"}));
}

TEST(Args, SingleDashIsAFilename)
{
    Options o; vector<string> f; string e;
    EXPECT_TRUE(parseArgs({"-", "b"}, o, f, e));
    EXPECT_EQ(f[0], "-");
}





class RunDiff : public ::testing::Test
{
protected:
    fs::path dir;

    void SetUp() override
    {
        string tmpl = (fs::temp_directory_path() / "difftestXXXXXX").string();
        vector<char> buf(tmpl.begin(), tmpl.end());
        buf.push_back('\0');
        ASSERT_TRUE(mkdtemp(buf.data()) != nullptr);
        dir = buf.data();
    }

    void TearDown() override
    {
        error_code ec;
        fs::remove_all(dir, ec);
    }

    string Write(const string& name, const string& content)
    {
        fs::path p = dir / name;
        ofstream f(p, ios::binary);
        f << content;
        return p.string();
    }

    int Run(const vector<string>& args, string& out, string& err, const string& stdinText = "")
    {
        istringstream in(stdinText);
        ostringstream o, e;
        int rc = runDiff(args, in, o, e);
        out = o.str();
        err = e.str();
        return rc;
    }
};

TEST_F(RunDiff, IdenticalFilesReturnZero)
{
    string a = Write("a", "x\ny\n"), b = Write("b", "x\ny\n"), out, err;
    EXPECT_EQ(Run({a, b}, out, err), 0);
    EXPECT_EQ(out, "");
    EXPECT_EQ(err, "");
}

TEST_F(RunDiff, DifferentFilesReturnOne)
{
    string a = Write("a", "x\n"), b = Write("b", "y\n"), out, err;
    EXPECT_EQ(Run({a, b}, out, err), 1);
    EXPECT_EQ(out, "1c1\n< x\n---\n> y\n");
}

TEST_F(RunDiff, MissingFirstFileReturnsTwo)
{
    string b = Write("b", "y\n"), out, err;
    EXPECT_EQ(Run({(dir / "none").string(), b}, out, err), 2);
    EXPECT_NE(err.find("No such file"), string::npos);
    EXPECT_EQ(out, "");
}

TEST_F(RunDiff, MissingSecondFileReturnsTwo)
{
    string a = Write("a", "y\n"), out, err;
    EXPECT_EQ(Run({a, (dir / "none").string()}, out, err), 2);
    EXPECT_NE(err.find("none"), string::npos);
}

TEST_F(RunDiff, NoArgumentsReturnsTwo)
{
    string out, err;
    EXPECT_EQ(Run({}, out, err), 2);
    EXPECT_NE(err.find("Usage"), string::npos);
}

TEST_F(RunDiff, OptionsAreApplied)
{
    string a = Write("a", "Hello\n"), b = Write("b", "hello\n"), out, err;
    EXPECT_EQ(Run({a, b}, out, err), 1);
    EXPECT_EQ(Run({"-i", a, b}, out, err), 0);
}

TEST_F(RunDiff, StdinAsFirstFile)
{
    string b = Write("b", "x\ny\n"), out, err;
    EXPECT_EQ(Run({"-", b}, out, err, "x\nz\n"), 1);
    EXPECT_EQ(out, "2c2\n< z\n---\n> y\n");
}

TEST_F(RunDiff, StdinAsSecondFile)
{
    string a = Write("a", "x\ny\n"), out, err;
    EXPECT_EQ(Run({a, "-"}, out, err, "x\ny\nz\n"), 1);
    EXPECT_EQ(out, "2a3\n> z\n");
}

TEST_F(RunDiff, FileWithoutTrailingNewline)
{
    string a = Write("a", "x"), b = Write("b", "x\n"), out, err;
    EXPECT_EQ(Run({a, b}, out, err), 1);
    EXPECT_NE(out.find("No newline at end of file"), string::npos);
}






static void CheckRoundTrip(const vector<string>& a, const vector<string>& b, const Options& o = Options())
{
    string ta = Join(a), tb = Join(b);
    string out = D(ta, tb, o);

    bool ok;
    vector<string> restored = ApplyNormalDiff(a, out, ok);
    ASSERT_TRUE(ok) << "bad diff output:\n" << out;
    ASSERT_EQ(restored, b);

    
    map<string, int> ids;
    auto conv = [&](const vector<string>& v)
    {
        vector<int> r;
        for (auto& s : v) r.push_back(ids.emplace(s, (int)ids.size()).first->second);
        return r;
    };
    int lcs = LcsLen(conv(a), conv(b));
    ASSERT_EQ(CountChangeLines(out), (int)(a.size() + b.size()) - 2 * lcs);
}

static vector<string> RandomLines(mt19937& rng, int n, int alpha)
{
    vector<string> v(n);
    for (auto& s : v) s = "l" + to_string(rng() % alpha);
    return v;
}

TEST(Prop, RandomSmallAlphabetRoundTrip)
{
    mt19937 rng(1);
    for (int i = 0; i < 300; ++i)
        CheckRoundTrip(RandomLines(rng, rng() % 30, 2), RandomLines(rng, rng() % 30, 2));
}

TEST(Prop, RandomMediumAlphabetRoundTrip)
{
    mt19937 rng(2);
    for (int i = 0; i < 300; ++i)
        CheckRoundTrip(RandomLines(rng, rng() % 50, 6), RandomLines(rng, rng() % 50, 6));
}

TEST(Prop, RandomLargeAlphabetRoundTrip)
{
    mt19937 rng(3);
    for (int i = 0; i < 200; ++i)
        CheckRoundTrip(RandomLines(rng, rng() % 60, 100), RandomLines(rng, rng() % 60, 100));
}

TEST(Prop, SmallEditsRoundTrip)
{
    mt19937 rng(4);
    for (int i = 0; i < 200; ++i)
    {
        vector<string> a = RandomLines(rng, 20 + rng() % 80, 15), b = a;
        for (int e = rng() % 6; e > 0; --e)
        {
            int op = rng() % 3;
            if (op == 0 && !b.empty()) b.erase(b.begin() + rng() % b.size());
            else if (op == 1) b.insert(b.begin() + rng() % (b.size() + 1), "new" + to_string(rng() % 4));
            else if (!b.empty()) b[rng() % b.size()] = "chg" + to_string(rng() % 4);
        }
        CheckRoundTrip(a, b);
    }
}

TEST(Prop, IgnoreCaseRoundTripOnMixedCase)
{
    mt19937 rng(7);
    for (int i = 0; i < 100; ++i)
    {
        auto a = RandomLines(rng, rng() % 30, 4);
        auto b = a;
        for (auto& s : b)
            if (rng() % 2) s[0] = 'L';
        EXPECT_EQ(D(Join(a), Join(b), "i"), "");
    }
}

TEST(Prop, WhitespaceNoiseIgnoredWithW)
{
    mt19937 rng(8);
    for (int i = 0; i < 100; ++i)
    {
        auto a = RandomLines(rng, rng() % 30, 5);
        auto b = a;
        for (auto& s : b)
        {
            if (rng() % 2) s = "  " + s;
            if (rng() % 2) s += " \t ";
            if (rng() % 2) s.insert(1, " ");
        }
        EXPECT_EQ(D(Join(a), Join(b), "w"), "");
    }
}





TEST(Perf, LargeSimilarFilesAreFast)
{
    mt19937 rng(9);
    vector<string> a(100000);
    for (size_t i = 0; i < a.size(); ++i) a[i] = "line " + to_string(i);
    vector<string> b = a;
    for (int e = 0; e < 20; ++e)
    {
        size_t p = rng() % b.size();
        if (e % 2) b.erase(b.begin() + p);
        else b.insert(b.begin() + p, "new" + to_string(e));
    }

    auto t0 = chrono::steady_clock::now();
    string out = D(Join(a), Join(b));
    double sec = chrono::duration<double>(chrono::steady_clock::now() - t0).count();

    EXPECT_LT(sec, 5.0);
    EXPECT_EQ(CountChangeLines(out), 20);
}

TEST(Perf, CompletelyDifferentFiles)
{
    vector<string> a(1500), b(1500);
    for (int i = 0; i < 1500; ++i)
    {
        a[i] = "a" + to_string(i);
        b[i] = "b" + to_string(i);
    }
    string out = D(Join(a), Join(b));
    EXPECT_EQ(CountChangeLines(out), 3000);
}

TEST(Perf, EditsAtBothEndsOfLargeFile)
{
    vector<string> a(50000);
    for (size_t i = 0; i < a.size(); ++i) a[i] = "row " + to_string(i);
    vector<string> b = a;
    b.front() = "changed first";
    b.back() = "changed last";
    string out = D(Join(a), Join(b));
    EXPECT_EQ(CountChangeLines(out), 4);
}