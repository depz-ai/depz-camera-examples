# The C and C++ examples, built against an installed DEPZ SDK (an unpacked
# depz-sdk-native-<version>-<platform> archive):
#
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/depz-sdk-native-0.10.0-linux-x86_64
#   cmake --build build
#
# (this file is c/CMakeLists.txt; the top-level CMakeLists.txt builds C and C++ together)
cmake_minimum_required(VERSION 3.21)  # $<TARGET_RUNTIME_DLLS> (Windows)
project(depz_examples_c LANGUAGES C)
set(CMAKE_C_STANDARD 99)

if(NOT TARGET depz::depz)
  find_package(depz REQUIRED CONFIG)
endif()
# The sample recording the examples replay when no camera is asked for.
get_filename_component(DEPZ_EXAMPLES_SAMPLE "${CMAKE_CURRENT_LIST_DIR}/../data/sample_stereo.mkv" ABSOLUTE)

foreach(ex list_cameras open_frames replay_recording depth_to_disk)
  add_executable(${ex} ${ex}.c)
  target_compile_definitions(${ex} PRIVATE DEPZ_EXAMPLES_SAMPLE="${DEPZ_EXAMPLES_SAMPLE}")
  if(ex STREQUAL depth_to_disk)
    target_link_libraries(${ex} PRIVATE depz::depz_depth)   # brings depz_inference and depz
  else()
    target_link_libraries(${ex} PRIVATE depz::depz)
  endif()
  # No RPATH on Windows: the SDK's DLLs beside the program, and with them the engine plugins'
  # folder (the SDK looks for its plugins in depz-engines\ beside depz_inference.dll).
  if(WIN32)
    add_custom_command(TARGET ${ex} POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${ex}> $<TARGET_FILE_DIR:${ex}>
      COMMAND ${CMAKE_COMMAND} -E copy_directory "${depz_ENGINE_PLUGIN_DIR}" $<TARGET_FILE_DIR:${ex}>/depz-engines
      COMMAND_EXPAND_LISTS)
  endif()
endforeach()

# SLAM, a library of its own (../slam.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/../slam.cmake")
if(DEPZ_SLAM_LIBRARY)
  add_executable(slam_walk slam_walk.c)
  target_compile_definitions(slam_walk PRIVATE DEPZ_EXAMPLES_SAMPLE="${DEPZ_EXAMPLES_SAMPLE}")
  target_link_libraries(slam_walk PRIVATE ${DEPZ_SLAM_LIBRARY} depz::depz)
endif()
