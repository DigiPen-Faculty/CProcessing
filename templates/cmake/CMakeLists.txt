# CProcessing starter project for Windows, Linux and macOS
#
# Build and run, from this folder:
#
#   cmake -B build
#   cmake --build build
#   cd build/bin
#   ./MyGame                (MyGame.exe on Windows)
#
# The game is built into build/bin, next to the CProcessing library and a
# copy of the assets folder. CProcessing looks for assets from the current
# working directory, and then next to the game, so it finds them there.
#
# Where CProcessing comes from:
#   - The release packages include a CProcessing folder next to this file,
#     with the library already built. It's used when it's there. (On
#     Windows it is built for Visual Studio's compiler, so use CLion's
#     Visual Studio toolchain, not MinGW.)
#   - Otherwise CProcessing is downloaded and built from source the first time
#     you configure. That needs an internet connection and, on Linux, the
#     development packages listed in CProcessing's BUILDING.md.

cmake_minimum_required(VERSION 3.20)

# The game's name, which is also the name of the program file
project(MyGame C)

# The game is every .c and .cpp file in this folder, so new files are built
# without changing this one. The exception is gamestate_template.c: it is a
# blank to copy and rename for each game state, not part of the game. To
# write the game in C++, rename main.c to main.cpp (C++ is only turned on
# when there is a .cpp file).
file(GLOB GAME_SOURCES CONFIGURE_DEPENDS *.c *.cpp)
list(FILTER GAME_SOURCES EXCLUDE REGEX "/gamestate_template[.]c$")
if(WIN32)
    # MyGame.rc gives the game its icon in Explorer, the taskbar and the title
    # bar, from icon.ico: see "Giving your game an icon" in the documentation
    enable_language(RC)
    list(APPEND GAME_SOURCES MyGame.rc)
endif()
if(GAME_SOURCES MATCHES "[.]cpp")
    enable_language(CXX)
endif()
add_executable(${PROJECT_NAME} ${GAME_SOURCES})

# C code is compiled as C11 on every compiler
set_target_properties(${PROJECT_NAME} PROPERTIES C_STANDARD 11 C_STANDARD_REQUIRED ON)

if(MSVC)
    # Read source files as UTF-8, so text such as "©" or accented letters
    # in a string draws correctly with CP_Font_DrawText
    target_compile_options(${PROJECT_NAME} PRIVATE /utf-8)
    # CMake 3.20 doesn't choose a C standard for Visual Studio, so say it here
    target_compile_options(${PROJECT_NAME} PRIVATE $<$<COMPILE_LANGUAGE:C>:/std:c11>)
endif()

# Warnings, as errors, the same as the Visual Studio template: the build
# stops at mistakes the compiler can see, such as a function used before it
# is declared, a variable used before it is set, or a number of the wrong
# kind given to printf. (An unused function parameter is allowed.)
if(MSVC)
    target_compile_options(${PROJECT_NAME} PRIVATE /W4 /WX /sdl /wd4100)
else()
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Werror -Wno-unused-parameter)
endif()

set(CPROCESSING_DIR "${CMAKE_CURRENT_SOURCE_DIR}/CProcessing")
if(EXISTS "${CPROCESSING_DIR}/inc/cprocessing.h")
    # Prebuilt CProcessing from a release package
    add_library(CProcessing SHARED IMPORTED)
    set_target_properties(CProcessing PROPERTIES
        INTERFACE_INCLUDE_DIRECTORIES "${CPROCESSING_DIR}/inc")
    if(WIN32)
        # lib/x64 and lib/x86, as in the Visual Studio template: the library
        # and its import library, with a Debug build named CProcessingd
        if(NOT MSVC)
            message(FATAL_ERROR
                "The prebuilt CProcessing is built with Visual Studio's compiler, "
                "and this build uses ${CMAKE_C_COMPILER_ID}. In CLion, add a Visual Studio "
                "toolchain (Settings > Build, Execution, Deployment > Toolchains) and "
                "choose it in the CMake profile.")
        endif()
        if(CMAKE_SIZEOF_VOID_P EQUAL 8)
            set(CPROCESSING_LIB_DIR "${CPROCESSING_DIR}/lib/x64")
        else()
            set(CPROCESSING_LIB_DIR "${CPROCESSING_DIR}/lib/x86")
        endif()
        set_target_properties(CProcessing PROPERTIES
            IMPORTED_LOCATION "${CPROCESSING_LIB_DIR}/CProcessing.dll"
            IMPORTED_IMPLIB "${CPROCESSING_LIB_DIR}/CProcessing.lib"
            IMPORTED_LOCATION_DEBUG "${CPROCESSING_LIB_DIR}/CProcessingd.dll"
            IMPORTED_IMPLIB_DEBUG "${CPROCESSING_LIB_DIR}/CProcessingd.lib")
    else()
        set_target_properties(CProcessing PROPERTIES
            IMPORTED_LOCATION "${CPROCESSING_DIR}/lib/${CMAKE_SHARED_LIBRARY_PREFIX}CProcessing${CMAKE_SHARED_LIBRARY_SUFFIX}")
    endif()
else()
    # Download CProcessing's source for this release and build it
    enable_language(CXX)    # CProcessing's audio library, SoLoud, is C++
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    include(FetchContent)
    FetchContent_Declare(cprocessing
        URL https://github.com/DigiPen-Faculty/CProcessing/archive/refs/tags/v3.1.0.tar.gz)
    FetchContent_MakeAvailable(cprocessing)
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE CProcessing)

# Put the game in build/bin. ($<0:> stops multi-configuration generators,
# such as Visual Studio's, from adding a Debug or Release subfolder.)
set(GAME_DIR "${CMAKE_BINARY_DIR}/bin")
set_target_properties(${PROJECT_NAME} PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${GAME_DIR}$<0:>"
    VS_DEBUGGER_WORKING_DIRECTORY "${GAME_DIR}")

if(WIN32)
    # A window without a console, like the Visual Studio template
    # (CP_System_ShowConsole opens one when it's wanted)
    set_target_properties(${PROJECT_NAME} PROPERTIES WIN32_EXECUTABLE TRUE)
    if(MSVC)
        target_link_options(${PROJECT_NAME} PRIVATE /ENTRY:mainCRTStartup)
    endif()
elseif(APPLE)
    set_target_properties(${PROJECT_NAME} PROPERTIES BUILD_RPATH "@loader_path")
else()
    set_target_properties(${PROJECT_NAME} PROPERTIES BUILD_RPATH "$ORIGIN")
    target_link_libraries(${PROJECT_NAME} PRIVATE m)
endif()

# Copy the CProcessing library and the assets folder next to the game
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:CProcessing>" "${GAME_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/assets" "${GAME_DIR}/assets"
    VERBATIM)
