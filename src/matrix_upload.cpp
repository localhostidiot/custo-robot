// SPDX-License-Identifier: GPL-3.0-only
#include "gx_matrix.hpp"
#include <cstdlib>
#include <cstring>
namespace {
bool enabled() {
    static const bool on=[]{
        const char* v=std::getenv("GCRT_MATRIX_UPLOAD");
        return v && !std::strcmp(v,"1");
    }();
    return on;
}
}
extern "C" int cr_pos_upload_try(gc_ctx* c) { return enabled() && try_gx_matrix<false>(c); }
extern "C" int cr_nrm_upload_try(gc_ctx* c) { return enabled() && try_gx_matrix<true>(c); }
