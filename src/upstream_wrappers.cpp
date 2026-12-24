// SPDX-License-Identifier: GPL-3.0-only
#include "gcrt/recomp.h"
extern "C" int cr_vi_credit_begin(gc_ctx*);
extern "C" void cr_vi_credit_end(gc_ctx*);
extern "C" int cr_matrix_try(gc_ctx*);
extern "C" int cr_pos_upload_try(gc_ctx*);
extern "C" int cr_nrm_upload_try(gc_ctx*);
extern "C" __attribute__((visibility("default"))) void wrap_CrViCredit(gc_ctx* c, gc_func original) {
    if (!cr_vi_credit_begin(c)) { original(c); cr_vi_credit_end(c); }
}
extern "C" __attribute__((visibility("default"))) void wrap_CrMatrix(gc_ctx* c, gc_func original) {
    if (!cr_matrix_try(c)) original(c);
}
extern "C" __attribute__((visibility("default"))) void wrap_CrPosUpload(gc_ctx* c, gc_func original) {
    if (!cr_pos_upload_try(c)) original(c);
}
extern "C" __attribute__((visibility("default"))) void wrap_CrNrmUpload(gc_ctx* c, gc_func original) {
    if (!cr_nrm_upload_try(c)) original(c);
}
