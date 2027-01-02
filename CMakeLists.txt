# Builds the C (c/) and C++ (cpp/) examples against an installed DEPZ SDK:
#
#   cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/depz-sdk-native-0.9.10-<platform>
#   cmake --build build
#   ctest --test-dir build        # every example on the sample recording
cmake_minimum_required(VERSION 3.21)  # $<TARGET_RUNTIME_DLLS> (Windows)
project(depz_examples LANGUAGES C CXX)
find_package(depz REQUIRED CONFIG)
message(STATUS "DEPZ SDK ${depz_VERSION}: ${depz_DIR}")
add_subdirectory(c)
add_subdirectory(cpp)

# The examples as tests: each must finish with exit 0 on the sample recording.
enable_testing()
set(out "${CMAKE_BINARY_DIR}/out")
file(MAKE_DIRECTORY "${out}/c" "${out}/cpp")
foreach(suffix "" "_cpp")
  if(suffix STREQUAL "")
    set(lang c)
  else()
    set(lang cpp)
  endif()
  add_test(NAME ${lang}.list_cameras COMMAND list_cameras${suffix})
  add_test(NAME ${lang}.open_frames COMMAND open_frames${suffix} --frames 10)
  add_test(NAME ${lang}.replay_recording COMMAND replay_recording${suffix})
  add_test(NAME ${lang}.depth_to_disk COMMAND depth_to_disk${suffix} "${out}/${lang}" --frames 3)
endforeach()
add_test(NAME cpp.robot_exposure COMMAND robot_exposure_cpp)  # C++ only
if(TARGET slam_walk)  # with the SLAM library beside the SDK's (slam.cmake)
  add_test(NAME c.slam_walk COMMAND slam_walk --save "${out}/c/walk.map")
  add_test(NAME cpp.slam_walk COMMAND slam_walk_cpp --save "${out}/cpp/walk.map")
endif()
