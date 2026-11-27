# CMake generated Testfile for 
# Source directory: /home/tony/Projects/gonhanh/platforms/linux
# Build directory: /home/tony/Projects/gonhanh/platforms/linux/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
include("/home/tony/Projects/gonhanh/platforms/linux/build/keycodemap_test_e3b0c442_include.cmake")
include("/home/tony/Projects/gonhanh/platforms/linux/build/rustbridge_test_e3b0c442_include.cmake")
add_test(headless_engine "/usr/bin/cmake" "-E" "env" "FCITX_ADDON_DIRS=/home/tony/Projects/gonhanh/platforms/linux/build" "FCITX_DATA_DIRS=/home/tony/Projects/gonhanh/platforms/linux/build/data:/usr/share" "LD_LIBRARY_PATH=/home/tony/Projects/gonhanh/platforms/linux/build" "/home/tony/Projects/gonhanh/platforms/linux/build/headless_engine_test" "--disable=all" "--enable=gonhanh")
set_tests_properties(headless_engine PROPERTIES  _CMAKE_TEST_BUILD_DEPENDS "/home/tony/Projects/gonhanh/platforms/linux/build/headless_engine_test" _BACKTRACE_TRIPLES "/home/tony/Projects/gonhanh/platforms/linux/CMakeLists.txt;175;add_test;/home/tony/Projects/gonhanh/platforms/linux/CMakeLists.txt;0;")
