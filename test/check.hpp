// test/check.hpp: the engine tests' checks, with no test
// framework (sqgame's tests are plain programs: sqmake
// test runs each and counts a nonzero exit as a failure).
//
// Include it before `import std;`; it includes nothing.
//
//   CHECK(cond)       says where and what, and counts it
//   CHECK_EQ(a, b)    the same, showing both values
//   return checks_done("records_test");

#pragma once

inline int check_failures = 0;
inline int check_count = 0;

#define CHECK(cond)                                         \
    do                                                      \
    {                                                       \
        ++check_count;                                      \
        if (!(cond))                                        \
        {                                                   \
            ++check_failures;                               \
            std::println(std::cerr,                            \
                         "{}:{}: CHECK({}) failed",         \
                         __FILE__,                          \
                         __LINE__,                          \
                         #cond);                            \
        }                                                   \
    } while (false)

#define CHECK_EQ(a, b)                                      \
    do                                                      \
    {                                                       \
        ++check_count;                                      \
        /* copies: a reference into a temporary (an */      \
        /* expected's value()) would dangle here     */      \
        const auto check_a_ = (a);                          \
        const auto check_b_ = (b);                          \
        if (!(check_a_ == check_b_))                        \
        {                                                   \
            ++check_failures;                               \
            std::println(std::cerr,                            \
                         "{}:{}: CHECK_EQ({}, {}) failed: " \
                         "{} != {}",                        \
                         __FILE__,                          \
                         __LINE__,                          \
                         #a,                                \
                         #b,                                \
                         check_a_,                          \
                         check_b_);                         \
        }                                                   \
    } while (false)

#define checks_done(name)                                   \
    (std::println("{}: {} of {} checks passed",             \
                  name,                                     \
                  check_count - check_failures,             \
                  check_count),                             \
     check_failures == 0 ? 0 : 1)
