#include "testing.h"

#include <cstdio>
#include <exception>
#include <vector>

namespace
{

struct TestCase
{
    const char* name;
    TestFunction function;
};

std::vector<TestCase>& AllTests()
{
    static std::vector<TestCase> tests;
    return tests;
}

int s_failures = 0;

} // namespace

TestRegistrar::TestRegistrar(const char* name, TestFunction function)
{
    AllTests().push_back({ name, function });
}

void ReportFailure(const char* file, int line, const char* expression)
{
    ++s_failures;
    std::printf("    %s:%d: %s\n", file, line, expression);
}

Board MakeBoard(std::initializer_list<std::string_view> rows)
{
    Board board(static_cast<int>(rows.size()), static_cast<int>(rows.begin()->size()));
    int row = 0;
    for (const std::string_view line : rows)
    {
        for (int col = 0; col < board.Cols(); ++col)
        {
            const char symbol = line.at(static_cast<std::size_t>(col));
            board.At({ row, col }) = symbol == '.' ? Tile{} : Tile{ symbol - 'A' };
        }
        ++row;
    }
    return board;
}

Board MakeDeadBoard(int rows, int cols)
{
    // Equal colors in a row or column are always 3 cells apart, so one swap can never line up three.
    Board board(rows, cols);
    for (int row = 0; row < rows; ++row)
    {
        for (int col = 0; col < cols; ++col)
            board.At({ row, col }) = Tile{ (row + col) % 3 };
    }
    return board;
}

int main()
{
    int failedTests = 0;
    for (const TestCase& test : AllTests())
    {
        const int failuresBefore = s_failures;
        try
        {
            test.function();
        }
        catch (const std::exception& error)
        {
            ReportFailure(test.name, 0, error.what());
        }
        const bool passed = s_failures == failuresBefore;
        failedTests += passed ? 0 : 1;
        std::printf("[%s] %s\n", passed ? " ok " : "FAIL", test.name);
    }
    std::printf("%d of %d tests failed\n", failedTests, static_cast<int>(AllTests().size()));
    return failedTests == 0 ? 0 : 1;
}
