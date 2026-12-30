# CMake adds /EHsc to the default Windows flags. Remove it in this subtree
# before applying the engine policy so cl does not issue D9025 on every file.
string(REGEX REPLACE "(^| )[-/]EHsc( |$)" " " CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")

add_subdirectory(Core)
add_subdirectory(RHI)
