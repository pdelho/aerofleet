add_executable(aerofleet_app main.cpp)
target_link_libraries(aerofleet_app PRIVATE aerofleet::core aerofleet_warnings)

# Copy runtime files next to the executable so it can be run from the build folder
# (this is also CLion's default working directory for the target).
add_custom_command(TARGET aerofleet_app POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/config $<TARGET_FILE_DIR:aerofleet_app>/config
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${PROJECT_SOURCE_DIR}/data   $<TARGET_FILE_DIR:aerofleet_app>/data
  COMMENT "Copying config/ and data/ next to aerofleet_app")
