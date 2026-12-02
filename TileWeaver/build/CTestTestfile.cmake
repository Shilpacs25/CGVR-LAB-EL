# CMake generated Testfile for 
# Source directory: D:/Projects/cgvrel/TileWeaver/TileWeaver
# Build directory: D:/Projects/cgvrel/TileWeaver/TileWeaver/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
add_test("SanityCheck" "D:/Projects/cgvrel/TileWeaver/TileWeaver/build/bin/TileWeaverTests.exe")
set_tests_properties("SanityCheck" PROPERTIES  _BACKTRACE_TRIPLES "D:/Projects/cgvrel/TileWeaver/TileWeaver/CMakeLists.txt;198;add_test;D:/Projects/cgvrel/TileWeaver/TileWeaver/CMakeLists.txt;0;")
subdirs("_deps/glfw-build")
subdirs("_deps/glm-build")
