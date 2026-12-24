cmake_minimum_required(VERSION 3.25)

include(${CMAKE_CURRENT_LIST_DIR}/cmake/VigineFormatVersionFile.cmake)
vigineformat_read_version_file(${CMAKE_CURRENT_LIST_DIR}/VERSION)
project(VigineFormat VERSION ${VERSION_FILE_RELEASED} LANGUAGES C CXX)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${CMAKE_CURRENT_LIST_DIR}/VERSION)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED YES)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(VIGINEFORMAT_ROOT_DIR ${CMAKE_CURRENT_SOURCE_DIR})

option(VIGINEFORMAT_BUILD_TESTS "Build VigineFormat tests" ON)

# VigineUnitTest brings the tests and the checks a build may carry (VIGINE_SANITIZER, VIGINE_COVERAGE); it is
# found from CMAKE_PREFIX_PATH (<root>/install/<variant>).
if(VIGINEFORMAT_BUILD_TESTS OR VIGINE_SANITIZER OR VIGINE_COVERAGE)
    find_package(VigineUnitTest 0.1 REQUIRED)
endif()

if(NOT DEFINED CMAKE_BUILD_TYPE OR CMAKE_BUILD_TYPE STREQUAL "")
    set(CMAKE_BUILD_TYPE "Debug" CACHE STRING "Build type" FORCE)
endif()

# --- facade library ------------------------------------------------------
# Identify-then-parse for many file formats: content-first identification
# (magic bytes + structural probes, the extension only as a hint) and parsers
# that emit NEUTRAL models -- no third-party type ever appears in a public
# header, so backends can be swapped without touching consumers.
set(VIGINEFORMAT_SOURCES
    src/dataimporters.cpp
    src/datavalue.cpp
    src/diagramimporters.cpp
    src/diagrammodel.cpp
    src/identify.cpp
    src/importerfactories.cpp
    src/jsoncodec.cpp
    src/labeltext.cpp
    src/pdfimporter.cpp
    src/pointimporters.cpp
    src/tomlcodec.cpp)
list(TRANSFORM VIGINEFORMAT_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/)
file(GLOB VIGINEFORMAT_HEADERS CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/include/vigine/format/*.h)
# The PDF backend is always built: pdfio and its zlib are our forks inside this
# repository, compiled in and hidden. Nothing comes from the system, and a
# missing piece stops the configuration instead of switching the backend off.
foreach(vigineformat_required external/pdfio external/zlib external/json external/tomlplusplus external/rapidyaml)
    if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${vigineformat_required}/.git)
        message(FATAL_ERROR "VigineFormat needs the submodule ${vigineformat_required} checked out "
                            "(git submodule update --init ${vigineformat_required})")
    endif()
endforeach()

set(VIGINEFORMAT_GENERATED_INCLUDE ${CMAKE_CURRENT_BINARY_DIR}/generated)
# VigineFormat is a shared library: it exports only its own interfaces,
# factories and value types (marked VIGINEFORMAT_API); everything else,
# including the bundled third-party code, stays hidden inside.
add_library(VigineFormat SHARED ${VIGINEFORMAT_SOURCES} ${VIGINEFORMAT_HEADERS})
add_library(VigineFormat::VigineFormat ALIAS VigineFormat)

include(GenerateExportHeader)
generate_export_header(VigineFormat
    BASE_NAME VIGINEFORMAT
    EXPORT_MACRO_NAME VIGINEFORMAT_API
    EXPORT_FILE_NAME ${VIGINEFORMAT_GENERATED_INCLUDE}/vigine/format/vigineformat_export.h)

# Visibility, stated for every system rather than left to the defaults:
#  - hidden by default for C and C++ (a symbol is exported only when marked VIGINEFORMAT_API);
#  - inline member functions hidden as well;
#  - on Windows nothing is exported unless dllexport-marked (no export-all).
set_target_properties(VigineFormat PROPERTIES
    C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
    WINDOWS_EXPORT_ALL_SYMBOLS OFF
    POSITION_INDEPENDENT_CODE ON)
# A private STL member in an exported class is intended: the data is not part of the ABI contract.
if(MSVC)
    target_compile_options(VigineFormat PUBLIC /wd4251)
endif()

target_include_directories(VigineFormat
    PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    PUBLIC $<BUILD_INTERFACE:${VIGINEFORMAT_GENERATED_INCLUDE}>
    PUBLIC $<INSTALL_INTERFACE:include>
    # The third-party libraries stay implementation details of the .cpp
    # files; consumers never see them.
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/external/json/single_include
    PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/external/tomlplusplus/include)

# --- rapidyaml -------------------------------------------------------------
# The sources include <ryml/rapidyaml.hpp>, the single-header amalgamation. It
# is generated from the rapidyaml fork's own sources (its tools/amalgamate.py,
# every option stated) rather than compiled as a library: the amalgamation is
# byte-identical to the release header the code was written against, so the
# behaviour, including RYML_SINGLE_HDR_DEFINE_NOW in one translation unit,
# does not change.
# The Python is the one the recipe states; this file does not search for one.
if(NOT Python3_EXECUTABLE)
    message(FATAL_ERROR "VigineFormat needs Python3_EXECUTABLE (the amalgamation of rapidyaml runs it); "
                        "the build recipe (vigine.build.toml) states it for each system")
endif()
set(VIGINEFORMAT_RYML_HEADER ${VIGINEFORMAT_GENERATED_INCLUDE}/ryml/rapidyaml.hpp)
# The rapidyaml header is made again when any amalgamated source changes, a pointer move included.
file(GLOB_RECURSE VIGINEFORMAT_RYML_INPUTS CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/src/*.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/src_extra/*.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/src_extra/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/ext/c4core/src/*.hpp
    ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/ext/c4core/src/*.cpp)
add_custom_command(
    OUTPUT ${VIGINEFORMAT_RYML_HEADER}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${VIGINEFORMAT_GENERATED_INCLUDE}/ryml
    COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/tools/amalgamate.py
            ${VIGINEFORMAT_RYML_HEADER} --c4core --fastfloat --stl -e tree
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/external/rapidyaml/tools/amalgamate.py ${VIGINEFORMAT_RYML_INPUTS}
    VERBATIM)
add_custom_target(vigineformat_ryml_header DEPENDS ${VIGINEFORMAT_RYML_HEADER})
add_dependencies(VigineFormat vigineformat_ryml_header)

# --- PDF backend ----------------------------------------------------------
# zlib (our fork) and pdfio (a small plain-C library with no CMake of its own)
# compile straight into private static targets; the PDF backend is always on.
set(VIGINEFORMAT_ZLIB_SOURCES
    adler32.c compress.c crc32.c deflate.c gzclose.c gzlib.c gzread.c gzwrite.c
    infback.c inffast.c inflate.c inftrees.c trees.c uncompr.c zutil.c)
list(TRANSFORM VIGINEFORMAT_ZLIB_SOURCES PREPEND ${CMAKE_CURRENT_SOURCE_DIR}/external/zlib/)
add_library(vigineformat_zlib STATIC ${VIGINEFORMAT_ZLIB_SOURCES})
target_include_directories(vigineformat_zlib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/external/zlib)
set_target_properties(vigineformat_zlib PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON
                      C_VISIBILITY_PRESET hidden)
if(UNIX)
    target_compile_definitions(vigineformat_zlib PRIVATE Z_HAVE_UNISTD_H _LARGEFILE64_SOURCE=1)
endif()

file(GLOB VIGINEFORMAT_PDFIO_SOURCES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/external/pdfio/pdfio-*.c
    ${CMAKE_CURRENT_SOURCE_DIR}/external/pdfio/ttf.c)
if(NOT VIGINEFORMAT_PDFIO_SOURCES)
    message(FATAL_ERROR "VigineFormat: external/pdfio holds no sources")
endif()
add_library(vigineformat_pdfio STATIC ${VIGINEFORMAT_PDFIO_SOURCES})
target_link_libraries(vigineformat_pdfio PRIVATE vigineformat_zlib)
target_include_directories(vigineformat_pdfio PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/external/pdfio)
set_target_properties(vigineformat_pdfio PROPERTIES C_STANDARD 11 POSITION_INDEPENDENT_CODE ON
                      C_VISIBILITY_PRESET hidden)
add_dependencies(VigineFormat vigineformat_pdfio vigineformat_zlib)
target_include_directories(VigineFormat PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/external/pdfio)
# Both archives are compiled in and none of their symbols may leave the library:
#  - macOS: -load_hidden pulls each archive in with every symbol private;
#  - Linux: --exclude-libs,ALL keeps the archives' symbols out of the dynamic table;
#  - Windows: a DLL exports only dllexport-marked symbols, so the archives link in as they are.
if(APPLE)
    target_link_options(VigineFormat PRIVATE
        "LINKER:-load_hidden,$<TARGET_FILE:vigineformat_pdfio>"
        "LINKER:-load_hidden,$<TARGET_FILE:vigineformat_zlib>")
elseif(UNIX)
    target_link_libraries(VigineFormat PRIVATE vigineformat_pdfio vigineformat_zlib)
    target_link_options(VigineFormat PRIVATE "LINKER:--exclude-libs,ALL")
else()
    target_link_libraries(VigineFormat PRIVATE vigineformat_pdfio vigineformat_zlib)
endif()

# Linux: besides hiding the archive, a version script exports only the vigine
# symbols, so the standard library's weak template instantiations stay private
# too. macOS (-load_hidden above) and Windows (dllexport only) need no list.
if(UNIX AND NOT APPLE)
    target_link_options(VigineFormat PRIVATE "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/cmake/vigineformat.map")
    set_property(TARGET VigineFormat APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/cmake/vigineformat.map)
endif()

# --- package -------------------------------------------------------------
# Only our own headers and the library are installed; the third-party code is
# inside the shared library and none of its headers go out.
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)
install(TARGETS VigineFormat EXPORT VigineFormatTargets
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
install(FILES ${VIGINEFORMAT_HEADERS} ${VIGINEFORMAT_GENERATED_INCLUDE}/vigine/format/vigineformat_export.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/vigine/format)
set(VIGINEFORMAT_PACKAGE_DIR ${CMAKE_INSTALL_LIBDIR}/cmake/VigineFormat)
install(EXPORT VigineFormatTargets NAMESPACE VigineFormat:: FILE VigineFormatTargets.cmake
    DESTINATION ${VIGINEFORMAT_PACKAGE_DIR})
configure_package_config_file(cmake/VigineFormatConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/VigineFormatConfig.cmake
    INSTALL_DESTINATION ${VIGINEFORMAT_PACKAGE_DIR})
write_basic_package_version_file(${CMAKE_CURRENT_BINARY_DIR}/VigineFormatConfigVersion.cmake
    VERSION ${PROJECT_VERSION} COMPATIBILITY SameMajorVersion)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/VigineFormatConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/VigineFormatConfigVersion.cmake
    DESTINATION ${VIGINEFORMAT_PACKAGE_DIR})

# --- tests ---------------------------------------------------------------
if(VIGINEFORMAT_BUILD_TESTS)
    enable_testing()
    vigine_unit_add_tests(vigineformat-test SOURCES
        test/data_test.cpp
        test/datavalue_test.cpp
        test/diagram_test.cpp
        test/identify_test.cpp
        test/idatavalue_test.cpp
        test/jsoncodec_test.cpp
        test/pdf_test.cpp
        test/point_test.cpp
        test/tomlcodec_test.cpp)
    target_link_libraries(vigineformat-test PRIVATE VigineFormat::VigineFormat)

    # The library as the engine uses it, for the component scenarios of test/component/uses: a program, not a suite --
    # the scenarios run it with one command and read the JSON line it prints.
    add_executable(vigineformat_uses test/component/uses/program/main.cpp)
    target_link_libraries(vigineformat_uses PRIVATE VigineFormat::VigineFormat)

    # A reader of one file by each importer of the library, for the component scenarios of test/component/formats.
    add_executable(vigineformat_formats test/component/formats/program/main.cpp)
    target_link_libraries(vigineformat_formats PRIVATE VigineFormat::VigineFormat)

    # A module as the engine's kernel opens one, for the scenario that asks whether it catches the library's errors by type.
    add_library(vigineformat_usesmodule MODULE test/component/uses/program/module.cpp)
    target_link_libraries(vigineformat_usesmodule PRIVATE VigineFormat::VigineFormat)
    set_target_properties(vigineformat_usesmodule PROPERTIES PREFIX "" CXX_VISIBILITY_PRESET hidden VISIBILITY_INLINES_HIDDEN ON
        LIBRARY_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:vigineformat_uses>")
    if(NOT WIN32)
        set_target_properties(vigineformat_usesmodule PROPERTIES SUFFIX ".so")
    endif()
    if(UNIX AND NOT APPLE)
        target_link_options(vigineformat_usesmodule PRIVATE
            "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/test/component/uses/program/module.map")
    endif()
    target_link_libraries(vigineformat_uses PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(vigineformat_uses vigineformat_usesmodule)
endif()

# Once every target is declared, the tests included.
if(VigineUnitTest_FOUND)
    vigine_apply_quality(${PROJECT_SOURCE_DIR})
endif()
