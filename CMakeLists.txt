cmake_minimum_required(VERSION 3.28)
project(bounded_types VERSION 1.0.0 LANGUAGES CXX)

include(GNUInstallDirs)

set(BOUNDED_TYPES_HEADERS
    src/bounded_integer.hpp
)

add_library(bounded_types INTERFACE)
add_library(bounded_types::bounded_types ALIAS bounded_types)

target_compile_features(bounded_types INTERFACE cxx_std_23)

target_include_directories(bounded_types INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

option(BOUNDED_TYPES_BUILD_TESTS "Build unit tests" OFF)

if(BOUNDED_TYPES_BUILD_TESTS AND CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    enable_testing()
    add_subdirectory(tests)
endif()

if(CMAKE_PROJECT_NAME STREQUAL PROJECT_NAME)
    include(CMakePackageConfigHelpers)

    install(TARGETS bounded_types
        EXPORT bounded_types-targets
    )

    install(FILES
        ${BOUNDED_TYPES_HEADERS}
        DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/bounded_types
    )

    install(EXPORT bounded_types-targets
        FILE        bounded_types-targets.cmake
        NAMESPACE   bounded_types::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bounded_types
    )

    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/bounded_types-config-version.cmake"
        VERSION     ${PROJECT_VERSION}
        COMPATIBILITY SameMajorVersion
    )

    configure_package_config_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/bounded_types-config.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/bounded_types-config.cmake"
        INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bounded_types
    )

    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/bounded_types-config.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/bounded_types-config-version.cmake"
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/bounded_types
    )
endif()
