set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${OUTPUT_DIR}/Engine/bin")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${OUTPUT_DIR}/Engine/lib")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${OUTPUT_DIR}/Engine/lib")

add_subdirectory(RHI)
add_subdirectory(Core)