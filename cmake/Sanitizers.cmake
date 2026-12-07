# AddressSanitizer + UndefinedBehaviourSanitizer (apply globally, deps included,
# so that every object file is instrumented consistently).
if(AEROFLEET_ENABLE_SANITIZERS AND NOT MSVC)
  message(STATUS "Sanitizers enabled (address, undefined)")
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()
