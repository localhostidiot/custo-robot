// SPDX-License-Identifier: GPL-3.0-only
#include "try_concat.hpp"
#include <cstdlib>
#include <cstring>

extern "C" int cr_matrix_try(gc_ctx* c) {
    static const bool enabled = [] {
        const char* value = std::getenv("GCRT_MATRIX_FAST");
        return value && std::strcmp(value,"1") == 0;
    }();
    return enabled && try_custom_robo_concat(c);
}
