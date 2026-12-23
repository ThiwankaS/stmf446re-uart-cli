add_library(drivers INTERFACE)
target_include_directories(drivers INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_SOURCE_DIR}/platform
)
target_link_libraries(drivers INTERFACE core)