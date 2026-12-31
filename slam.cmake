# The SLAM library for the examples slam_walk (c/, cpp/): DEPZ_SLAM_LIBRARY, or empty with a
# message. It is an archive of its own, depz-slam-native-<version>-<platform> of the SDK's
# release, unpacked over the SDK's (c/README.md); find_package(depz) has set depz_DIR. The
# Windows archive has no import library, a program there loads depz_slam.dll at run time: these
# two examples are for Linux and macOS.
set(DEPZ_SLAM_LIBRARY "")
if(NOT WIN32)
  get_filename_component(_depz_lib "${depz_DIR}/../.." ABSOLUTE)
  foreach(_name libdepz_slam.so.0 libdepz_slam.0.dylib)
    if(EXISTS "${_depz_lib}/${_name}")
      set(DEPZ_SLAM_LIBRARY "${_depz_lib}/${_name}")
    endif()
  endforeach()
endif()
if(NOT DEPZ_SLAM_LIBRARY)
  message(STATUS "slam_walk is not built: no SLAM library beside the SDK's (c/README.md; not on Windows)")
endif()
