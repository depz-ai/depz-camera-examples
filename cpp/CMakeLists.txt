# The C++ examples (C++17, depz/depz.hpp), built against an installed DEPZ SDK:
#
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/depz-sdk-native-0.10.0-linux-x86_64
#   cmake --build build
#
# The programs are named <example>_cpp, beside the C ones of ../c (robot_exposure has no C one).
cmake_minimum_required(VERSION 3.21)  # $<TARGET_RUNTIME_DLLS> (Windows)
project(depz_examples_cpp LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT TARGET depz::depz)
  find_package(depz REQUIRED CONFIG)
endif()
get_filename_component(DEPZ_EXAMPLES_SAMPLE "${CMAKE_CURRENT_LIST_DIR}/../data/sample_stereo.mkv" ABSOLUTE)

foreach(ex list_cameras open_frames replay_recording depth_to_disk robot_exposure)
  add_executable(${ex}_cpp ${ex}.cpp)
  target_compile_definitions(${ex}_cpp PRIVATE DEPZ_EXAMPLES_SAMPLE="${DEPZ_EXAMPLES_SAMPLE}")
  # depz.hpp wraps all three libraries: link depz_depth (it brings the other two).
  target_link_libraries(${ex}_cpp PRIVATE depz::depz_depth)
  if(WIN32)
    add_custom_command(TARGET ${ex}_cpp POST_BUILD
      COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_RUNTIME_DLLS:${ex}_cpp> $<TARGET_FILE_DIR:${ex}_cpp>
      COMMAND ${CMAKE_COMMAND} -E copy_directory "${depz_ENGINE_PLUGIN_DIR}" $<TARGET_FILE_DIR:${ex}_cpp>/depz-engines
      COMMAND_EXPAND_LISTS)
  endif()
endforeach()

# SLAM, a library of its own (../slam.cmake).
include("${CMAKE_CURRENT_LIST_DIR}/../slam.cmake")
if(DEPZ_SLAM_LIBRARY)
  add_executable(slam_walk_cpp slam_walk.cpp)
  target_compile_definitions(slam_walk_cpp PRIVATE DEPZ_EXAMPLES_SAMPLE="${DEPZ_EXAMPLES_SAMPLE}")
  target_link_libraries(slam_walk_cpp PRIVATE ${DEPZ_SLAM_LIBRARY} depz::depz_depth)
endif()
