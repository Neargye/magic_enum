cmake_minimum_required(VERSION 3.22...4.5)

if(MAGIC_ENUM_USE_MODULES AND CMAKE_VERSION VERSION_LESS "3.28")
  message(FATAL_ERROR "MAGIC_ENUM_USE_MODULES requires CMake >= 3.28")
endif()

if(MAGIC_ENUM_MODULE_IMPORT_STD AND MAGIC_ENUM_USE_MODULES AND NOT CMAKE_CXX_STANDARD)
  message(FATAL_ERROR "MAGIC_ENUM_MODULE_IMPORT_STD requires an explicit CMAKE_CXX_STANDARD")
endif()

project(
  magic_enum
  VERSION "0.10.0"
  HOMEPAGE_URL "https://github.com/Neargye/magic_enum"
  DESCRIPTION
    "A library that provides static reflection for enums, work with any enum type without any macro or boilerplate code."
  LANGUAGES CXX
)
set(CPACK_PACKAGE_VENDOR "Daniil Goncharov")

include(GNUInstallDirs)

set(MAGIC_ENUM_CMAKE_DIR "${CMAKE_CURRENT_LIST_DIR}/cmake")

option(MAGIC_ENUM_OPT_BUILD_EXAMPLES "Build magic_enum examples" ${PROJECT_IS_TOP_LEVEL})
option(MAGIC_ENUM_OPT_BUILD_TESTS "Build and perform magic_enum tests" ${PROJECT_IS_TOP_LEVEL})
option(MAGIC_ENUM_OPT_INSTALL "Generate and install magic_enum target" ${PROJECT_IS_TOP_LEVEL})
set(MAGIC_ENUM_VERIFY_INTERFACE_HEADER_SETS_DEFAULT OFF)
if(PROJECT_IS_TOP_LEVEL AND CMAKE_VERSION VERSION_GREATER_EQUAL "3.24")
  set(MAGIC_ENUM_VERIFY_INTERFACE_HEADER_SETS_DEFAULT ON)
endif()
option(
  MAGIC_ENUM_OPT_VERIFY_INTERFACE_HEADER_SETS
  "Verify that public magic_enum headers can be included independently"
  ${MAGIC_ENUM_VERIFY_INTERFACE_HEADER_SETS_DEFAULT}
)
unset(MAGIC_ENUM_VERIFY_INTERFACE_HEADER_SETS_DEFAULT)
option(MAGIC_ENUM_USE_MODULES "Build the magic_enum C++20 module target" OFF)
option(MAGIC_ENUM_MODULE_IMPORT_STD "Build the module target with import std" OFF)
option(MAGIC_ENUM_MODULE_WITH_FMT "Build the module target with {fmt} integration" OFF)
set(MAGIC_ENUM_MODULE_FMT_TARGET "fmt::fmt" CACHE STRING "{fmt} target linked by the module target, for example fmt::fmt or fmt::fmt-header-only")
option(MAGIC_ENUM_OPT_INSTALL_PACKAGE_XML "Include package.xml when installing" ${MAGIC_ENUM_OPT_INSTALL})

if(MAGIC_ENUM_MODULE_IMPORT_STD AND NOT MAGIC_ENUM_USE_MODULES)
  message(FATAL_ERROR "MAGIC_ENUM_MODULE_IMPORT_STD requires MAGIC_ENUM_USE_MODULES=ON")
endif()
if(MAGIC_ENUM_MODULE_WITH_FMT AND NOT MAGIC_ENUM_USE_MODULES)
  message(FATAL_ERROR "MAGIC_ENUM_MODULE_WITH_FMT requires MAGIC_ENUM_USE_MODULES=ON")
endif()
option(MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION "Test against an installed magic_enum CMake package" OFF)
option(MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION_PKGCONFIG "Test against an installed magic_enum pkg-config package" OFF)

if(MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION AND MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION_PKGCONFIG)
  message(FATAL_ERROR "MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION and MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION_PKGCONFIG are mutually exclusive")
endif()
if(MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION_PKGCONFIG AND MAGIC_ENUM_USE_MODULES)
  message(FATAL_ERROR "MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION_PKGCONFIG does not support MAGIC_ENUM_USE_MODULES")
endif()

set(MAGIC_ENUM_MODULE_CXX_STANDARD 20)
if(DEFINED CMAKE_CXX_STANDARD AND
   CMAKE_CXX_STANDARD GREATER MAGIC_ENUM_MODULE_CXX_STANDARD)
  set(MAGIC_ENUM_MODULE_CXX_STANDARD ${CMAKE_CXX_STANDARD})
endif()

if(MAGIC_ENUM_MODULE_IMPORT_STD)
  if(CMAKE_VERSION VERSION_LESS "3.31")
    message(FATAL_ERROR "MAGIC_ENUM_MODULE_IMPORT_STD requires CMake >= 3.31")
  endif()
  if(CMAKE_CXX_STANDARD LESS 23)
    message(FATAL_ERROR "MAGIC_ENUM_MODULE_IMPORT_STD requires CMAKE_CXX_STANDARD >= 23")
  endif()
  if(CMAKE_VERSION VERSION_LESS "4.5")
    if(NOT CMAKE_CXX_STANDARD IN_LIST CMAKE_CXX_COMPILER_IMPORT_STD)
      message(FATAL_ERROR
        "MAGIC_ENUM_MODULE_IMPORT_STD is not supported for C++${CMAKE_CXX_STANDARD} by the active toolchain. "
        "Set CMAKE_EXPERIMENTAL_CXX_IMPORT_STD before project() or use CMake 4.5+, and choose a supported standard."
      )
    endif()
  # CMake 4.5 removed CMAKE_CXX_COMPILER_IMPORT_STD and finds the metadata only for toolchains that support import std.
  elseif(NOT CMAKE_CXX_STDLIB_MODULES_JSON)
    message(FATAL_ERROR
      "MAGIC_ENUM_MODULE_IMPORT_STD is not supported by the active toolchain: ${CMAKE_CXX_COMPILER_IMPORT_STD_ERROR_MESSAGE}. "
      "Use a Ninja generator and a toolchain with import std support, or set CMAKE_CXX_STDLIB_MODULES_JSON."
    )
  endif()
  message(STATUS "magic_enum module: using import std")
endif()

# Selects import std for a module target and defines the given macro when it is used.
function(magic_enum_set_module_std target definition)
  # CMake 3.31 to 4.4 enable import std per target. CMake 4.5 removed CXX_MODULE_STD.
  if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.31" AND CMAKE_VERSION VERSION_LESS "4.5")
    set_property(TARGET ${target} PROPERTY CXX_MODULE_STD ${MAGIC_ENUM_MODULE_IMPORT_STD})
  endif()
  if(MAGIC_ENUM_MODULE_IMPORT_STD)
    target_compile_definitions(${target} PRIVATE ${definition})
    # TODO(CK): target_compile_features(${target} PUBLIC cxx_std_23)
  endif()
endfunction()

if(MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION OR MAGIC_ENUM_OPT_TEST_INSTALLED_VERSION_PKGCONFIG)
  enable_testing()
  add_subdirectory(test)
  return()
endif()

set(MAGIC_ENUM_INCLUDE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/include/magic_enum")
set(MAGIC_ENUM_MODULE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/module")
set(MAGIC_ENUM_EXPORT_NAMESPACE "${PROJECT_NAME}::")
set(MAGIC_ENUM_HEADERS
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_all.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_bitwise.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_containers.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_flags.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_format.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_fuse.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_iostream.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_switch.hpp"
    "${MAGIC_ENUM_INCLUDE_DIR}/magic_enum_utility.hpp"
)

add_library(${PROJECT_NAME} INTERFACE)
add_library(${MAGIC_ENUM_EXPORT_NAMESPACE}${PROJECT_NAME} ALIAS ${PROJECT_NAME})
target_compile_features(${PROJECT_NAME} INTERFACE cxx_std_17)
if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.23")
  target_sources(
    ${PROJECT_NAME}
    INTERFACE
      FILE_SET HEADERS
      BASE_DIRS "${PROJECT_SOURCE_DIR}/include"
      FILES ${MAGIC_ENUM_HEADERS}
  )
else()
  target_include_directories(
    ${PROJECT_NAME} INTERFACE $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
  )
endif()
if(MAGIC_ENUM_OPT_VERIFY_INTERFACE_HEADER_SETS)
  if(CMAKE_VERSION VERSION_LESS "3.24")
    message(FATAL_ERROR "MAGIC_ENUM_OPT_VERIFY_INTERFACE_HEADER_SETS requires CMake >= 3.24")
  endif()
  if(NOT MAGIC_ENUM_USE_MODULES)
    set_property(TARGET ${PROJECT_NAME} PROPERTY VERIFY_INTERFACE_HEADER_SETS ON)
  endif()
endif()

if(MAGIC_ENUM_MODULE_WITH_FMT)
  if(MAGIC_ENUM_MODULE_FMT_TARGET STREQUAL "")
    message(FATAL_ERROR "MAGIC_ENUM_MODULE_WITH_FMT requires MAGIC_ENUM_MODULE_FMT_TARGET to name a {fmt} target")
  endif()
  if(NOT TARGET "${MAGIC_ENUM_MODULE_FMT_TARGET}")
    find_package(fmt CONFIG REQUIRED)
  endif()
  if(NOT TARGET "${MAGIC_ENUM_MODULE_FMT_TARGET}")
    message(FATAL_ERROR "MAGIC_ENUM_MODULE_WITH_FMT requires target ${MAGIC_ENUM_MODULE_FMT_TARGET}. Set MAGIC_ENUM_MODULE_FMT_TARGET to an existing {fmt} target")
  endif()
  message(STATUS "magic_enum module: using ${MAGIC_ENUM_MODULE_FMT_TARGET}")
endif()

function(magic_enum_make_module_library name)
  add_library(${name} STATIC)
  set_target_properties(${name} PROPERTIES CXX_EXTENSIONS OFF CXX_SCAN_FOR_MODULES ON)
  target_sources(${name}
    PUBLIC
      FILE_SET CXX_MODULES
      BASE_DIRS "${MAGIC_ENUM_MODULE_DIR}"
      FILES "${MAGIC_ENUM_MODULE_DIR}/magic_enum.cppm"
  )
  target_link_libraries(${name} PUBLIC ${PROJECT_NAME})
  target_compile_features(${name} PUBLIC cxx_std_${MAGIC_ENUM_MODULE_CXX_STANDARD})
  # Clang 18 importers do not honor the header's enum conversion diagnostic pragma.
  target_compile_options(${name} INTERFACE
    "$<$<AND:$<COMPILE_LANG_AND_ID:CXX,Clang>,$<VERSION_GREATER_EQUAL:$<CXX_COMPILER_VERSION>,18>,$<VERSION_LESS:$<CXX_COMPILER_VERSION>,19>>:-Wno-enum-constexpr-conversion>"
  )
  if(CMAKE_CXX_COMPILER_ID MATCHES "Clang" AND NOT MAGIC_ENUM_MODULE_IMPORT_STD)
    target_compile_options(${name} PRIVATE -Wno-include-angled-in-module-purview)
  endif()
  if(ARGC GREATER 1)
    # Optional private definitions build test variants with custom magic_enum configurations.
    target_compile_definitions(${name} PRIVATE ${ARGN})
  endif()

  # Module-only definitions stay private. CMake exports them for installed module sources without propagating them to importers.
  if(MAGIC_ENUM_MODULE_WITH_FMT)
    # Use the {fmt} headers until fmt provides stable installed C++ module support.
    target_link_libraries(${name} PUBLIC "${MAGIC_ENUM_MODULE_FMT_TARGET}")
    target_compile_definitions(${name} PRIVATE MAGIC_ENUM_USE_FMT_HEADER)
  endif()

  magic_enum_set_module_std(${name} MAGIC_ENUM_USE_STD_MODULE)
endfunction()

if(MAGIC_ENUM_USE_MODULES)
  magic_enum_make_module_library(${PROJECT_NAME}_module)
  add_library(${MAGIC_ENUM_EXPORT_NAMESPACE}${PROJECT_NAME}_module ALIAS ${PROJECT_NAME}_module)
endif()

# CI sets this so the headers stay clean under the strict warnings users may enable.
set(MAGIC_ENUM_STRICT_WARNINGS)
if(MAGIC_ENUM_TEST_STRICT_WARNINGS)
  set(MAGIC_ENUM_STRICT_WARNINGS
      -Wconversion -Wsign-conversion -Wold-style-cast -Wundef -Wcast-qual -Wnon-virtual-dtor -Wimplicit-fallthrough)
  if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    list(APPEND MAGIC_ENUM_STRICT_WARNINGS -Wuseless-cast -Wduplicated-branches -Wduplicated-cond -Wlogical-op)
  else()
    list(APPEND MAGIC_ENUM_STRICT_WARNINGS -Wshadow-all -Wextra-semi -Wcomma -Wunreachable-code -Wnull-dereference)
  endif()
endif()

if(MAGIC_ENUM_OPT_BUILD_EXAMPLES)
  add_subdirectory(example)
endif()

if(MAGIC_ENUM_OPT_BUILD_TESTS)
  enable_testing()
  add_subdirectory(test)
endif()

if(MAGIC_ENUM_OPT_INSTALL)
  include(CPackComponent)
  include(CMakePackageConfigHelpers)

  if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.23")
    install(
      TARGETS "${PROJECT_NAME}"
      EXPORT ${PROJECT_NAME}
      FILE_SET HEADERS
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
    )
  else()
    install(TARGETS "${PROJECT_NAME}" EXPORT ${PROJECT_NAME})

    if(NOT DEFINED PROJECT_INCLUDE_HEADER_PATTERN)
      set(PROJECT_INCLUDE_HEADER_PATTERN "*")
    endif()
    install(
      DIRECTORY ${PROJECT_SOURCE_DIR}/include/${PROJECT_NAME}
      DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}"
      FILES_MATCHING
      PATTERN "${PROJECT_INCLUDE_HEADER_PATTERN}"
    )
  endif()

  set(MAGIC_ENUM_EXPORT_TARGETS "${PROJECT_NAME}")
  if(MAGIC_ENUM_USE_MODULES)
    install(
      TARGETS "${PROJECT_NAME}_module"
      EXPORT ${PROJECT_NAME}
      FILE_SET CXX_MODULES
        DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
      CXX_MODULES_BMI
        DESTINATION ""
    )
    list(APPEND MAGIC_ENUM_EXPORT_TARGETS "${PROJECT_NAME}_module")
  endif()

  set(CPACK_PACKAGE_NAME "${PROJECT_NAME}")
  set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Header-only C++17 library for static reflection of enums")
  set(CPACK_PACKAGE_DESCRIPTION "${PROJECT_DESCRIPTION}")
  # Distribution file names: libmagicenum-dev_<version>_all.deb and libmagicenum-devel-<version>-1.noarch.rpm.
  set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
  set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
  # Module packages are compiler and target specific.
  if(NOT MAGIC_ENUM_USE_MODULES)
    set(CPACK_DEBIAN_PACKAGE_ARCHITECTURE "all")
    set(CPACK_RPM_PACKAGE_ARCHITECTURE "noarch")
  endif()
  set(CPACK_DEBIAN_PACKAGE_NAME "libmagicenum-dev")
  set(CPACK_DEBIAN_PACKAGE_SECTION "libdevel")
  set(CPACK_RPM_PACKAGE_NAME "libmagicenum-devel")
  set(CPACK_RPM_PACKAGE_LICENSE "MIT")
  set(CPACK_RPM_PACKAGE_DESCRIPTION "${CPACK_PACKAGE_DESCRIPTION}")
  set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
  set(CPACK_PACKAGE_MAINTAINER "${CPACK_PACKAGE_VENDOR} <neargye@gmail.com>")
  set(CPACK_DEBIAN_PACKAGE_DEPENDS "")
  set(CPACK_DEBIAN_PACKAGE_MAINTAINER "${CPACK_PACKAGE_MAINTAINER}")
  set(CPACK_DEB_COMPONENT_INSTALL ON)
  set(CPACK_RPM_COMPONENT_INSTALL ON)
  set(CPACK_NSIS_COMPONENT_INSTALL ON)
  set(CPACK_DEBIAN_COMPRESSION_TYPE "xz")

  set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
  set(CPACK_RESOURCE_FILE_README "${CMAKE_CURRENT_SOURCE_DIR}/README.md")

  set(MAGIC_ENUM_CMAKE_CONFIG_INSTALL_DIR "${CMAKE_INSTALL_DATAROOTDIR}/cmake/${PROJECT_NAME}")
  set(MAGIC_ENUM_TARGETS_FILE_BASENAME "${PROJECT_NAME}Targets.cmake")
  set(MAGIC_ENUM_CMAKE_CONFIG_FILE "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}Config.cmake")
  set(MAGIC_ENUM_CMAKE_CONFIG_VERSION_FILE "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}ConfigVersion.cmake")

  set(MAGIC_ENUM_MODULE_EXPORT_ARGS)
  if(MAGIC_ENUM_USE_MODULES)
    set(MAGIC_ENUM_MODULE_EXPORT_ARGS CXX_MODULES_DIRECTORY "cxx-modules")
  endif()

  set(MAGIC_ENUM_FIND_DEPENDENCIES)
  if(MAGIC_ENUM_MODULE_WITH_FMT)
    string(APPEND MAGIC_ENUM_FIND_DEPENDENCIES
           "if(NOT TARGET \"${MAGIC_ENUM_MODULE_FMT_TARGET}\")\n  find_dependency(fmt CONFIG)\nendif()\n"
    )
  endif()

  export(
    TARGETS ${MAGIC_ENUM_EXPORT_TARGETS}
    NAMESPACE "${MAGIC_ENUM_EXPORT_NAMESPACE}"
    FILE "${CMAKE_CURRENT_BINARY_DIR}/${MAGIC_ENUM_TARGETS_FILE_BASENAME}"
    ${MAGIC_ENUM_MODULE_EXPORT_ARGS}
  )

  configure_package_config_file(
    "${MAGIC_ENUM_CMAKE_DIR}/${PROJECT_NAME}Config.cmake.in"
    "${MAGIC_ENUM_CMAKE_CONFIG_FILE}"
    INSTALL_DESTINATION "${MAGIC_ENUM_CMAKE_CONFIG_INSTALL_DIR}"
  )

  install(
    EXPORT "${PROJECT_NAME}"
    FILE "${MAGIC_ENUM_TARGETS_FILE_BASENAME}"
    NAMESPACE "${MAGIC_ENUM_EXPORT_NAMESPACE}"
    ${MAGIC_ENUM_MODULE_EXPORT_ARGS}
    DESTINATION "${MAGIC_ENUM_CMAKE_CONFIG_INSTALL_DIR}"
  )

  set(MAGIC_ENUM_ARCH_INDEPENDENT)
  if(NOT MAGIC_ENUM_USE_MODULES)
    set(MAGIC_ENUM_ARCH_INDEPENDENT ARCH_INDEPENDENT)
  endif()

  write_basic_package_version_file(
    "${MAGIC_ENUM_CMAKE_CONFIG_VERSION_FILE}"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY AnyNewerVersion ${MAGIC_ENUM_ARCH_INDEPENDENT}
  )
  install(FILES "${MAGIC_ENUM_CMAKE_CONFIG_FILE}" "${MAGIC_ENUM_CMAKE_CONFIG_VERSION_FILE}"
          DESTINATION "${MAGIC_ENUM_CMAKE_CONFIG_INSTALL_DIR}"
  )

  set(MAGIC_ENUM_PKG_CONFIG_INSTALL_DIR "${CMAKE_INSTALL_DATAROOTDIR}/pkgconfig")
  if(IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}" OR IS_ABSOLUTE "${MAGIC_ENUM_PKG_CONFIG_INSTALL_DIR}")
    # Absolute install directories cannot be expressed relative to the .pc file.
    set(MAGIC_ENUM_PC_PREFIX "${CMAKE_INSTALL_PREFIX}")
    set(MAGIC_ENUM_PC_INCLUDEDIR "${CMAKE_INSTALL_FULL_INCLUDEDIR}")
  else()
    # Relative to ${pcfiledir}, so relocated and DESTDIR installs keep working.
    file(RELATIVE_PATH MAGIC_ENUM_PC_PREFIX
      "${CMAKE_CURRENT_BINARY_DIR}/pkgconfig-root/${MAGIC_ENUM_PKG_CONFIG_INSTALL_DIR}"
      "${CMAKE_CURRENT_BINARY_DIR}/pkgconfig-root"
    )
    string(REGEX REPLACE "/$" "" MAGIC_ENUM_PC_PREFIX "${MAGIC_ENUM_PC_PREFIX}")
    set(MAGIC_ENUM_PC_PREFIX "\${pcfiledir}/${MAGIC_ENUM_PC_PREFIX}")
    set(MAGIC_ENUM_PC_INCLUDEDIR "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
  endif()
  # pkg-config splits Cflags on unescaped spaces.
  string(REPLACE " " "\\ " MAGIC_ENUM_PC_PREFIX "${MAGIC_ENUM_PC_PREFIX}")
  string(REPLACE " " "\\ " MAGIC_ENUM_PC_INCLUDEDIR "${MAGIC_ENUM_PC_INCLUDEDIR}")
  configure_file("${MAGIC_ENUM_CMAKE_DIR}/${PROJECT_NAME}.pc.in" "${PROJECT_NAME}.pc" @ONLY NEWLINE_STYLE UNIX)
  install(FILES "${CMAKE_CURRENT_BINARY_DIR}/${PROJECT_NAME}.pc"
          DESTINATION "${MAGIC_ENUM_PKG_CONFIG_INSTALL_DIR}"
  )

  install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
          DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
  )

  if(MAGIC_ENUM_OPT_INSTALL_PACKAGE_XML)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/package.xml"
            DESTINATION "${CMAKE_INSTALL_DATAROOTDIR}/${PROJECT_NAME}"
    )
  endif()

  # CPack writes its configuration to the top-level build directory, so a subproject must not replace the parent's packaging, see #418.
  if(PROJECT_IS_TOP_LEVEL)
    include(CPack)
  endif()
endif()
