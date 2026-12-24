# SPDX-License-Identifier: GPL-3.0-only
# Include after adding the patched gc-recomp tree and the player's executable.
function(custom_robo_add_station target)
    if(NOT TARGET "${target}" OR NOT TARGET gcrt_frontend OR NOT TARGET gcbe_modules)
        message(FATAL_ERROR "The station renderer requires an executable, gcrt_frontend and gcbe_modules.")
    endif()
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" station_cpu)
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux" OR NOT station_cpu MATCHES "^(aarch64|arm64)$")
        message(FATAL_ERROR "The station renderer requires an AArch64 Linux target.")
    endif()
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_sources(${target} PRIVATE
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/vi_hook.cpp"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/frame_marker.cpp"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/world_skip.cpp"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/matrix_hook.cpp"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/matrix_upload.cpp"
        "${CMAKE_CURRENT_FUNCTION_LIST_DIR}/src/upstream_wrappers.cpp")
    target_link_libraries(${target} PRIVATE gcrt_frontend gcbe_modules)
    target_link_options(${target} PRIVATE
        "LINKER:--wrap=gcbe_functions"
        "LINKER:--export-dynamic-symbol=cr_vi_credit_begin"
        "LINKER:--export-dynamic-symbol=cr_vi_credit_end"
        "LINKER:--export-dynamic-symbol=cr_matrix_try"
        "LINKER:--export-dynamic-symbol=cr_pos_upload_try"
        "LINKER:--export-dynamic-symbol=cr_nrm_upload_try"
        "LINKER:--export-dynamic-symbol=wrap_CrViCredit"
        "LINKER:--export-dynamic-symbol=wrap_CrMatrix"
        "LINKER:--export-dynamic-symbol=wrap_CrPosUpload"
        "LINKER:--export-dynamic-symbol=wrap_CrNrmUpload")
endfunction()
