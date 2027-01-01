include(CheckCXXCompilerFlag)

if(MSVC)
  set(MAGIC_ENUM_EXAMPLE_COMPILE_OPTIONS /W4 /WX)
  check_cxx_compiler_flag(/permissive- MAGIC_ENUM_EXAMPLE_HAS_PERMISSIVE_FLAG)
  if(MAGIC_ENUM_EXAMPLE_HAS_PERMISSIVE_FLAG)
    list(APPEND MAGIC_ENUM_EXAMPLE_COMPILE_OPTIONS /permissive-)
  endif()
elseif(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
  set(MAGIC_ENUM_EXAMPLE_COMPILE_OPTIONS -Wall -Wextra -Wshadow -pedantic-errors -Werror ${MAGIC_ENUM_STRICT_WARNINGS})
endif()

function(magic_enum_add_example target library standard)
  add_executable(${target} ${target}.cpp)
  set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES OFF)
  target_compile_features(${target} PRIVATE cxx_std_${standard})
  target_compile_options(${target} PRIVATE ${MAGIC_ENUM_EXAMPLE_COMPILE_OPTIONS})
  target_link_libraries(${target} PRIVATE ${library})
endfunction()

set(MAGIC_ENUM_EXAMPLES
    example
    enum_flag_example
    example_containers_array
    example_containers_bitset
    example_containers_set
    example_containers_set_lookup
    example_custom_name
    example_logging
    example_switch
)

foreach(MAGIC_ENUM_EXAMPLE IN LISTS MAGIC_ENUM_EXAMPLES)
  magic_enum_add_example(${MAGIC_ENUM_EXAMPLE} magic_enum::magic_enum 17)
endforeach()

if(MAGIC_ENUM_USE_MODULES)
  magic_enum_add_example(
    example_module_usage
    magic_enum::magic_enum_module
    ${MAGIC_ENUM_MODULE_CXX_STANDARD}
  )
  set_target_properties(example_module_usage PROPERTIES CXX_SCAN_FOR_MODULES ON)
  if(MAGIC_ENUM_MODULE_WITH_FMT)
    target_link_libraries(example_module_usage PRIVATE ${MAGIC_ENUM_MODULE_FMT_TARGET})
  endif()
  magic_enum_set_module_std(example_module_usage MAGIC_ENUM_TEST_IMPORT_STD)
endif()
