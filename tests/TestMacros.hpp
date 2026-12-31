#pragma once

#include <cstdlib>
#include <iostream>

#define TEST_CHECK(cond)                                                              \
    do {                                                                              \
        if (!(cond)) {                                                                \
            std::cerr << "TEST_CHECK failed at " << __FILE__ << ":" << __LINE__      \
                      << " -> " << #cond << '\n';                                     \
            std::abort();                                                             \
        }                                                                             \
    } while (false)
