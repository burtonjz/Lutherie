# Set variables
set(SRC_DIR ${CMAKE_CURRENT_SOURCE_DIR}/src)

# Compiler flags
option(LUTHERIE_NATIVE_ARCH "Use -march=native (local builds only)" OFF)

if(LUTHERIE_NATIVE_ARCH)
    add_compile_options(-march=native)
else()
    add_compile_options(-march=x86-64-v3)
endif()

add_compile_options(-O3 -Wall -Wextra -Wpedantic -ffast-math)

find_package(PkgConfig REQUIRED)

pkg_check_modules(RTAUDIO REQUIRED rtaudio)
pkg_check_modules(RTMIDI REQUIRED rtmidi)
pkg_check_modules(KISSFFT REQUIRED kissfft-float)
pkg_check_modules(SPDLOG REQUIRED spdlog)
pkg_check_modules(SNDFILE REQUIRED sndfile)
pkg_check_modules(SAMPLERATE REQUIRED samplerate)

# Source files
file(GLOB SRC
    "${SRC_DIR}/*.cpp"
    "${SRC_DIR}/*/*.cpp"
)

add_executable(lutherie-backend
    ${SRC}
    ${SRC_DIR}/components/Components.hpp
)

# Ensure generated component headers exist before compilation
add_dependencies(lutherie-backend generate_components)

if(APPLE)
    set_target_properties(lutherie-backend PROPERTIES
        BUILD_RPATH "/opt/homebrew/lib"
        INSTALL_RPATH "/opt/homebrew/lib"
    )
endif()

if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    target_compile_definitions(lutherie-backend PUBLIC
        SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_DEBUG
        DEBUG_BUILD
    )
else()
    target_compile_definitions(lutherie-backend PUBLIC
        SPDLOG_ACTIVE_LEVEL=SPDLOG_LEVEL_INFO
    )
endif()

target_include_directories(lutherie-backend PRIVATE
    ${SRC_DIR}
    ${RTAUDIO_INCLUDE_DIRS}
    ${RTMIDI_INCLUDE_DIRS}
    ${SPDLOG_INCLUDE_DIRS}
)

target_link_libraries(lutherie-backend PRIVATE
    shared
    ${RTAUDIO_LIBRARIES}
    ${RTMIDI_LIBRARIES}
    ${KISSFFT_LIBRARIES}
    ${SPDLOG_LIBRARIES}
    ${SNDFILE_LIBRARIES}
    ${SAMPLERATE_LIBRARIES}
    m
)

target_link_options(lutherie-backend PRIVATE -pthread)

if(UNIX AND NOT APPLE)
    # Linux-specific linker flags
    target_link_options(lutherie-backend PRIVATE
        -Wl,-Bstatic
        -Wl,-Bdynamic
        -Wl,--as-needed
    )
endif()

install(TARGETS lutherie-backend
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)