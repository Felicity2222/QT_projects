# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles/TileMapAdapters_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/TileMapAdapters_autogen.dir/ParseCache.txt"
  "CMakeFiles/TileMapApp_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/TileMapApp_autogen.dir/ParseCache.txt"
  "CMakeFiles/TileMapCore_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/TileMapCore_autogen.dir/ParseCache.txt"
  "CMakeFiles/TileMapUseCases_autogen.dir/AutogenUsed.txt"
  "CMakeFiles/TileMapUseCases_autogen.dir/ParseCache.txt"
  "TileMapAdapters_autogen"
  "TileMapApp_autogen"
  "TileMapCore_autogen"
  "TileMapUseCases_autogen"
  "tests/CMakeFiles/TileMapTests_autogen.dir/AutogenUsed.txt"
  "tests/CMakeFiles/TileMapTests_autogen.dir/ParseCache.txt"
  "tests/TileMapTests_autogen"
  )
endif()
