cmake_minimum_required(VERSION 3.15)
project(AlertTests C)
enable_testing()
get_filename_component(ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.." ABSOLUTE)
add_executable(alert-tests test_alerts.c
  ${ROOT}/obc/app/sys/alerts/obc_alerts.c
  ${ROOT}/interfaces/obc_gs_interface/telemetry/obc_gs_telemetry_pack.c
  ${ROOT}/interfaces/obc_gs_interface/telemetry/obc_gs_telemetry_unpack.c
  ${ROOT}/interfaces/data_pack_unpack/data_pack_utils.c
  ${ROOT}/interfaces/data_pack_unpack/data_unpack_utils.c)
target_include_directories(alert-tests PRIVATE
  ${ROOT}/obc/app/sys/alerts ${ROOT}/obc/app/sys/time
  ${ROOT}/obc/app/modules/telemetry_mgr ${ROOT}/obc/app/drivers/ds3232
  ${ROOT}/obc/shared/obc_errors ${ROOT}/interfaces/obc_gs_interface/telemetry
  ${ROOT}/interfaces/obc_gs_interface/common ${ROOT}/interfaces/data_pack_unpack)
target_compile_options(alert-tests PRIVATE -Wall -Wextra -Wno-unused-parameter -Werror -UNDEBUG)
add_test(NAME alert-tests COMMAND alert-tests)

find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_test(NAME alert-python-layout COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/test_python_layout.py)
