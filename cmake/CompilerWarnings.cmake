# Interface target carrying our warning flags. Link it to OUR targets only,
# never to third-party code (spdlog, gtest...) so their warnings stay quiet.
add_library(aerofleet_warnings INTERFACE)

if(MSVC)
  target_compile_options(aerofleet_warnings INTERFACE /W4 /permissive- /utf-8)
  if(AEROFLEET_WARNINGS_AS_ERRORS)
    target_compile_options(aerofleet_warnings INTERFACE /WX)
  endif()
else()
  target_compile_options(aerofleet_warnings INTERFACE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wsign-conversion
    -Wnon-virtual-dtor -Woverloaded-virtual -Wold-style-cast -Wcast-align)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    # GCC prints an informational ABI note when an alignas(32) type is passed by value
    # (we do it on purpose in the pointer/reference tour).
    target_compile_options(aerofleet_warnings INTERFACE -Wno-psabi)
  endif()
  if(AEROFLEET_WARNINGS_AS_ERRORS)
    target_compile_options(aerofleet_warnings INTERFACE -Werror)
  endif()
endif()
