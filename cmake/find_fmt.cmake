cmake_policy(VERSION 3.24)

macro(fmt_provide_dependency method, depName)
    # we use a shared $CPM_SOURCE_CACHE
    include(cmake/CPM.cmake)

    if("${depName}" STREQUAL "fmt")
        cpmaddpackage(
            NAME fmt
            GITHUB_REPOSITORY fmtlib/fmt
            GIT_TAG main
            GIT_SHALLOW ON
            VERSION 12.2.2
            EXCLUDE_FROM_ALL OFF
            SYSTEM ON
            OPTIONS FMT_INSTALL
        )
        set(${dep_name}_FOUND TRUE)
    endif()
endmacro()

# Accepts find_package() only
cmake_language(
    SET_DEPENDENCY_PROVIDER fmt_provide_dependency
    SUPPORTED_METHODS FIND_PACKAGE
)
