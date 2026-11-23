
# The SDL3 libraries are found in this directory, and not in the sdlbackend directory that
# uses them, because imported targets are only visible in the directory where they are created
# and its subdirectories. This directory needs the targets to install the libraries below.
# On Android the targets are created by the top-level CMakeLists.txt.
if(NOT ANDROID)
    find_package(SDL3 REQUIRED)
    find_package(SDL3_image REQUIRED)
    find_package(SDL3_mixer REQUIRED)
endif()

# default values
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED True)

configure_file(build_config.hpp.in build_config.hpp @ONLY)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

if (MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -pedantic -Werror)
endif()

add_subdirectory(platform)
add_subdirectory(fredcore)
add_subdirectory(fredgame)
add_subdirectory(sdlbackend)

include(InstallRequiredSystemLibraries)

if(LINUX)
    set(CMAKE_EXE_LINKER_FLAGS "-static-libgcc -static-libstdc++")
endif()

if(ANDROID)
    add_library(main main.cpp)
    target_link_libraries(main fredgame fredcore sdlbackend)
else()
    add_executable(retro-fred main.cpp)
    target_link_libraries(retro-fred fredgame fredcore sdlbackend)

    if(EMSCRIPTEN)
        # The game runs in a web page: the main loop blocks waiting for events, so ASYNCIFY
        # lets it yield to the browser. The sprites and sounds are packed into a virtual
        # file system that is mounted at the root, where the game looks for them.
        # The saved files (configuration, high scores) are stored in the browser by
        # IDBFS (see SdlPlatform.cpp).
        set_target_properties(retro-fred PROPERTIES SUFFIX ".html")
        target_link_options(retro-fred PRIVATE
            -sASYNCIFY
            -sALLOW_MEMORY_GROWTH=1
            -sINITIAL_MEMORY=64MB
            -sEXIT_RUNTIME=1
            -lidbfs.js
            "--preload-file=${CMAKE_BINARY_DIR}/sprites@/sprites"
            "--preload-file=${CMAKE_BINARY_DIR}/sounds@/sounds"
            "--shell-file=${CMAKE_SOURCE_DIR}/emscripten/shell.html")
        set_property(TARGET retro-fred APPEND PROPERTY LINK_DEPENDS
            "${CMAKE_SOURCE_DIR}/emscripten/shell.html")
        install(FILES
                $<TARGET_FILE_DIR:retro-fred>/retro-fred.html
                $<TARGET_FILE_DIR:retro-fred>/retro-fred.js
                $<TARGET_FILE_DIR:retro-fred>/retro-fred.wasm
                $<TARGET_FILE_DIR:retro-fred>/retro-fred.data
                DESTINATION .)
    else()
        add_executable(autofred autofred.cpp)
        target_link_libraries(autofred fredgame fredcore sdlbackend)

        add_executable(sandbox
                       sandbox.cpp
                       Signal.hpp)
        target_link_libraries(sandbox fredcore sdlbackend)

        install(TARGETS
                retro-fred
                RUNTIME DESTINATION .)
    endif()
endif()

if(WIN32)
    # Configure retro-fred as a win32 executable (not a console application)
    set_property(TARGET retro-fred PROPERTY WIN32_EXECUTABLE True)

    # Add resources with application icon
    target_sources(fredcore PUBLIC resources/retro-fred.rc resources/resource.h)
    target_sources(sandbox PRIVATE resources/retro-fred.rc resources/resource.h)

    # Create a console version of the fred app, to allow command-line interaction
    add_executable(retro-fred-console main.cpp)
    target_link_libraries(retro-fred-console
                          fredgame fredcore sdlbackend)

    set(CMAKE_INSTALL_SYSTEM_RUNTIME_DESTINATION .)
    install(TARGETS
            retro-fred-console
            RUNTIME DESTINATION .)
    install(FILES
            $<TARGET_PROPERTY:SDL3::SDL3,IMPORTED_LOCATION>
            $<TARGET_PROPERTY:SDL3_image::SDL3_image,IMPORTED_LOCATION>
            $<TARGET_PROPERTY:SDL3_mixer::SDL3_mixer,IMPORTED_LOCATION>
            DESTINATION .)
endif()
