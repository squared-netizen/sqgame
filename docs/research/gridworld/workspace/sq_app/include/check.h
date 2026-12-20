// A tiny test helper. Include it AFTER `import std;`.
//
//   CHECK(a == b);     prints the file, line and condition if it is false, and keeps going
//   return finish("name");   0 if every CHECK passed, 1 otherwise (sqmake test reads this)
#pragma once

inline int g_failures = 0;

#define CHECK(...)                                                                                                     \
    do                                                                                                                 \
    {                                                                                                                  \
        if (!(__VA_ARGS__))                                                                                            \
        {                                                                                                              \
            std::println("FAIL {}:{}: {}", __FILE__, __LINE__, #__VA_ARGS__);                                          \
            ++g_failures;                                                                                              \
        }                                                                                                              \
    } while (false)

inline int finish(std::string_view name)
{
    std::println("{}: {}", name, g_failures == 0 ? "ok" : "FAILED");
    return g_failures == 0 ? 0 : 1;
}
