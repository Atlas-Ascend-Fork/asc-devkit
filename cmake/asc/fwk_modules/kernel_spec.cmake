# ----------------------------------------------------------------------------------------------------------
# Copyright (c) 2025 Huawei Technologies Co., Ltd.
# This program is free software, you can redistribute it and/or modify it under the terms and conditions of
# CANN Open Software License Agreement Version 2.0 (the "License").
# Please refer to the License for details. You may not use this file except in compliance with the License.
# THIS SOFTWARE IS PROVIDED ON AN "AS IS" BASIS, WITHOUT WARRANTIES OF ANY KIND, EITHER EXPRESS OR IMPLIED,
# INCLUDING BUT NOT LIMITED TO NON-INFRINGEMENT, MERCHANTABILITY, OR FITNESS FOR A PARTICULAR PURPOSE.
# See LICENSE in the root of the software repository for the full text of the License.
# ----------------------------------------------------------------------------------------------------------
set_property(GLOBAL PROPERTY _ASCENDC_KERNEL_SPEC_BUILDER "${CMAKE_CURRENT_LIST_DIR}/util/ascendc_build_kernel_spec.py")

function(_ascendc_check_kernel_spec_args)
  if(SPEC_UNPARSED_ARGUMENTS)
    message(FATAL_ERROR "Unknown Kernel Spec arguments: ${SPEC_UNPARSED_ARGUMENTS}")
  endif()
  if(SPEC_KEYWORDS_MISSING_VALUES)
    message(FATAL_ERROR "Missing Kernel Spec values: ${SPEC_KEYWORDS_MISSING_VALUES}")
  endif()
endfunction()

function(ascendc_prepare_kernel_spec)
  cmake_parse_arguments(SPEC "" "TARGET;WORK_DIR" "DEPENDS" ${ARGN})
  _ascendc_check_kernel_spec_args()
  add_custom_target(${SPEC_TARGET}
    COMMAND "${CMAKE_COMMAND}" -E remove -f "${SPEC_WORK_DIR}/install.cmake"
    COMMAND "${CMAKE_COMMAND}" -E remove_directory "${SPEC_WORK_DIR}/input"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${SPEC_WORK_DIR}/input"
    DEPENDS ${SPEC_DEPENDS} VERBATIM)
endfunction()

function(ascendc_add_kernel_spec)
  get_property(_ASCENDC_KERNEL_SPEC_BUILDER GLOBAL PROPERTY _ASCENDC_KERNEL_SPEC_BUILDER)
  cmake_parse_arguments(SPEC "KEEP_TEMP"
    "TARGET;WORK_DIR;MODULE_NAME;INSTALL_DIR;SOURCE_ROOT;COPIED_SOURCE_ROOT"
    "DEPENDS" ${ARGN})
  _ascendc_check_kernel_spec_args()
  if(NOT SPEC_COPIED_SOURCE_ROOT)
    set(SPEC_COPIED_SOURCE_ROOT "${SPEC_SOURCE_ROOT}")
  endif()
  find_program(ASCENDC_KERNEL_SPEC_EXPORTER asc_compile_exporter
    HINTS "${ASCEND_CANN_PACKAGE_PATH}/tools/asc_compile_exporter" "${ASCEND_CANN_PACKAGE_PATH}/bin"
    NO_CMAKE_FIND_ROOT_PATH)
  find_program(_ASC_KERNEL_SPEC_MAKE NAMES make gmake NO_CMAKE_FIND_ROOT_PATH)
  set(resource_args --source-root "${SPEC_SOURCE_ROOT}" --copied-source-root "${SPEC_COPIED_SOURCE_ROOT}")
  if(DEFINED SPEC_MODULE_NAME)
    if(NOT SPEC_MODULE_NAME MATCHES "^[A-Za-z0-9_-]+$")
      message(FATAL_ERROR "Invalid Kernel Spec MODULE_NAME: ${SPEC_MODULE_NAME}")
    endif()
    list(APPEND resource_args --output "${SPEC_WORK_DIR}/op_jit/libopjit_${SPEC_MODULE_NAME}.so")
  endif()
  if(SPEC_KEEP_TEMP)
    list(APPEND resource_args --keep-temp)
  endif()
  if(NOT "${KERNEL_SPEC_JOBS}" STREQUAL "")
    list(APPEND resource_args --jobs "${KERNEL_SPEC_JOBS}")
  endif()
  if(ASCEND_SKIP_FAILED_COMPUTE_UNIT)
    list(APPEND resource_args --allow-failed)
  endif()
  set(install_script "${SPEC_WORK_DIR}/install.cmake")
  set(config_key "_ASCENDC_KERNEL_SPEC_ARGS_${SPEC_TARGET}")
  if(NOT "${${config_key}}" STREQUAL "${resource_args}")
    file(REMOVE "${install_script}")
    set(${config_key} "${resource_args}" CACHE INTERNAL "Kernel Spec resource arguments")
  endif()
  add_custom_target(${SPEC_TARGET}
    COMMAND "${ASCEND_PYTHON_EXECUTABLE}" "${_ASCENDC_KERNEL_SPEC_BUILDER}"
    ${resource_args} --work-dir "${SPEC_WORK_DIR}" --exporter "${ASCENDC_KERNEL_SPEC_EXPORTER}"
    --cxx "${CMAKE_CXX_COMPILER}" --make "${_ASC_KERNEL_SPEC_MAKE}"
    DEPENDS ${SPEC_DEPENDS} BYPRODUCTS "${install_script}" VERBATIM)
  install(CODE "
    if(NOT EXISTS \"${install_script}\")
      message(FATAL_ERROR \"Kernel Spec resources have not been successfully built\")
    endif()
    set(spec_destination \"${SPEC_INSTALL_DIR}\")
    if(NOT IS_ABSOLUTE \"\${spec_destination}\")
      set(spec_destination \"\${CMAKE_INSTALL_PREFIX}/\${spec_destination}\")
    endif()
    include(\"${install_script}\")
  ")
endfunction()

# SDK package integration
function(_ascendc_kernel_spec_compile_options package_name)
  get_property(kernel_spec_mode GLOBAL PROPERTY _ASC_PKG_${package_name}_KERNEL_SPEC_MODE)
  set(kernel_spec_options)
  set(kernel_spec_shell_options)
  if(kernel_spec_mode AND NOT kernel_spec_mode STREQUAL "None")
    get_property(kernel_spec_work GLOBAL PROPERTY _ASC_PKG_${package_name}_KERNEL_SPEC_BUILD_DIR)
    set(kernel_spec_options "--kernel-spec-mode=${kernel_spec_mode}"
      "--kernel-spec-dir=${kernel_spec_work}/input"
      "--kernel-spec-source-destination=${kernel_spec_source_destination}")
    foreach(option IN LISTS kernel_spec_options)
      string(REPLACE "'" "'\\''" escaped "${option}")
      string(APPEND kernel_spec_shell_options " '${escaped}'")
    endforeach()
  endif()
  set(kernel_spec_options "${kernel_spec_options}" PARENT_SCOPE)
  set(kernel_spec_shell_options "${kernel_spec_shell_options}" PARENT_SCOPE)
endfunction()

function(_ascendc_register_kernel_spec_target package_name kernel_target output_type)
  get_property(previous_target GLOBAL PROPERTY _ASC_PKG_${package_name}_KERNEL_TARGET)
  if(NOT "${previous_target}" STREQUAL "")
    message(FATAL_ERROR
      "KERNEL_SPEC_MODE: npu_op_package_add accepts only one KERNEL library per package. "
      "Package '${package_name}' already contains '${previous_target}', cannot add '${kernel_target}'.")
  endif()
  if(NOT output_type STREQUAL "RUN")
    message(FATAL_ERROR "KERNEL_SPEC_MODE currently supports RUN packages only")
  endif()
  get_property(spec_sources GLOBAL PROPERTY _ASC_PKG_${package_name}_ENABLE_SOURCE_PACKAGE)
  get_property(spec_binaries GLOBAL PROPERTY _ASC_PKG_${package_name}_ENABLE_BINARY_PACKAGE)
  if(NOT spec_sources OR NOT spec_binaries)
    message(FATAL_ERROR "KERNEL_SPEC_MODE requires source and binary packaging enabled")
  endif()
  set_property(GLOBAL PROPERTY _ASC_PKG_${package_name}_KERNEL_TARGET ${kernel_target})
endfunction()

# This target graph deliberately matches the existing always-run kernel producers.
# Fixed resource inputs are cleared before every producer.
function(_ascendc_add_kernel_spec_target package_name kernel_target)
  get_property(spec_work GLOBAL PROPERTY _ASC_PKG_${package_name}_KERNEL_SPEC_BUILD_DIR)
  set(prepare_target "${package_name}_kernel_spec_prepare")
  ascendc_prepare_kernel_spec(TARGET ${prepare_target} WORK_DIR "${spec_work}")
  foreach(producer IN LISTS KERNEL_COMPILE_TARGETS)
    add_dependencies(${producer} ${prepare_target})
  endforeach()
  set(spec_dependencies ${kernel_target}_copy_kernel_srcs ${prepare_target})
  foreach(soc IN LISTS ASCEND_COMPUTE_UNIT)
    list(APPEND spec_dependencies ${kernel_target}_ascendc_bin_${soc}_gen_ops_config)
  endforeach()
  adapt_install_path(INPUT_PATH "${kernel_spec_install_dir}" INPUT_TARGET ${package_name} OUTPUT_PATH spec_install)
  get_property(keep_temp GLOBAL PROPERTY "_ASC_KERNEL_SPEC_KEEP_TEMP_${auto_gen_path}")
  ascendc_add_kernel_spec(TARGET ${package_name}_kernel_spec WORK_DIR "${spec_work}"
    INSTALL_DIR "${spec_install}" ${kernel_spec_module} ${keep_temp}
    SOURCE_ROOT "${KERNEL_SRC_BASE}" COPIED_SOURCE_ROOT "${KERNEL_DYNAMIC_PATH}"
    DEPENDS ${spec_dependencies})
  add_dependencies(binary ${package_name}_kernel_spec)
endfunction()

function(_ascendc_kernel_spec_layout package_name source_path)
  get_filename_component(package_source "${source_path}" ABSOLUTE BASE_DIR "/")
  if(package_source MATCHES "^/opp/built-in/(.+)$" AND NOT IS_ABSOLUTE "${source_path}")
    set(source_destination "${CMAKE_MATCH_1}")
    set(kernel_spec_module MODULE_NAME "${package_name}" PARENT_SCOPE)
    set(install_dir "opp/built-in/op_impl/ai_core/tbe/op_jit/lib/linux/${CMAKE_SYSTEM_PROCESSOR}")
  else()
    get_property(vendor GLOBAL PROPERTY _ASC_PKG_${package_name}_VENDOR_NAME)
    set(kernel_spec_module "" PARENT_SCOPE)
    set(vendor_root "packages/vendors/${vendor}")
    set(install_dir "${vendor_root}/op_impl/ai_core/tbe/op_jit")
    file(RELATIVE_PATH source_destination "/${vendor_root}" "${package_source}")
    if(IS_ABSOLUTE "${source_path}" OR source_destination STREQUAL "" OR source_destination MATCHES "^[.][.](/|$)")
      message(FATAL_ERROR "KERNEL_SPEC_MODE requires PACKAGE_PATH under ${vendor_root}/, got '${source_path}'")
    endif()
  endif()
  set(kernel_spec_source_destination "${source_destination}" PARENT_SCOPE)
  set(kernel_spec_install_dir "${install_dir}" PARENT_SCOPE)
endfunction()

function(_ascendc_remove_kernel_spec_install package_name resource_dir library_name)
  adapt_install_path(INPUT_PATH "${resource_dir}" INPUT_TARGET ${package_name} OUTPUT_PATH cleanup_path)
  install(CODE "
    get_filename_component(spec_destination \"${cleanup_path}\" ABSOLUTE BASE_DIR \"\${CMAKE_INSTALL_PREFIX}\")
    file(REMOVE \"\$ENV{DESTDIR}\${spec_destination}/${library_name}\")
  ")
endfunction()
