#pragma once

#include "core/board.h"

#include <initializer_list>
#include <string_view>

// Minimal test harness, to avoid one more third-party dependency.

using TestFunction = void (*)();

struct TestRegistrar
{
    TestRegistrar(const char* name, TestFunction function);
};

void ReportFailure(const char* file, int line, const char* expression);

#define TEST(name)                                      \
    static void name();                                 \
    static const TestRegistrar s_register_##name(#name, name); \
    static void name()

#define CHECK(...)                                          \
    do                                                      \
    {                                                       \
        if (!(__VA_ARGS__))                                 \
            ReportFailure(__FILE__, __LINE__, #__VA_ARGS__); \
    } while (false)

// One string per row, top row first: 'A' is color 0, 'B' is color 1, ..., '.' is an empty cell.
Board MakeBoard(std::initializer_list<std::string_view> rows);

// Board of any size without matches and without possible moves.
Board MakeDeadBoard(int rows, int cols);
