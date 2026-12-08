# CMake generated Testfile for 
# Source directory: C:/Users/hossa/Desktop/graphics-3D-Game/tests/member3
# Build directory: C:/Users/hossa/Desktop/graphics-3D-Game/output/camera-review
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test(camera_contract "C:/Users/hossa/Desktop/graphics-3D-Game/output/camera-review/camera_numerical.exe")
set_tests_properties(camera_contract PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/hossa/Desktop/graphics-3D-Game/tests/member3/CMakeLists.txt;30;add_test;C:/Users/hossa/Desktop/graphics-3D-Game/tests/member3/CMakeLists.txt;0;")
add_test(camera_extended_regression "C:/Users/hossa/Desktop/graphics-3D-Game/output/camera-review/camera_regression.exe")
set_tests_properties(camera_extended_regression PROPERTIES  _BACKTRACE_TRIPLES "C:/Users/hossa/Desktop/graphics-3D-Game/tests/member3/CMakeLists.txt;31;add_test;C:/Users/hossa/Desktop/graphics-3D-Game/tests/member3/CMakeLists.txt;0;")
subdirs("vendor/glfw")
