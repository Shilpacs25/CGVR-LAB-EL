# CMake generated Testfile for 
# Source directory: D:/Projects/cgvrel/TileWeaver
# Build directory: D:/Projects/cgvrel/TileWeaver/build_msvc
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test([=[SanityCheck]=] "D:/Projects/cgvrel/TileWeaver/build_msvc/bin/TileWeaverTests.exe")
set_tests_properties([=[SanityCheck]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/cgvrel/TileWeaver/CMakeLists.txt;204;add_test;D:/Projects/cgvrel/TileWeaver/CMakeLists.txt;0;")
subdirs("_deps/glfw-build")
subdirs("_deps/glm-build")
