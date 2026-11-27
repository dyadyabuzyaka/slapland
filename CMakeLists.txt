cmake_minimum_required(VERSION 3.16)

project(slapland VERSION 0.8 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

include(GNUInstallDirs)

find_package(Qt6 REQUIRED COMPONENTS Widgets Multimedia)

find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET
    libavformat
    libavcodec
    libavutil
    libswresample)

add_executable(slapland
    main.cpp
    audio.cpp audio.h
    characters.cpp characters.h
    ice_block.h
    particles.h
    sky.h
    snow.h
    ice_widgets.h
    game_core.h
)

target_include_directories(slapland PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(slapland PRIVATE
    Qt6::Widgets
    Qt6::Multimedia
    PkgConfig::FFMPEG)

if(WIN32 AND NOT BUILD_SHARED_LIBS)
    foreach(_pc IN ITEMS libavformat libavcodec libavutil libswresample)
        execute_process(
            COMMAND ${PKG_CONFIG_EXECUTABLE} --static --libs ${_pc}
            OUTPUT_VARIABLE _pc_out
            OUTPUT_STRIP_TRAILING_WHITESPACE
            ERROR_QUIET)
        if(_pc_out)
            string(REPLACE "-l" "" _pc_libs "${_pc_out}")
            separate_arguments(_pc_libs)
            target_link_libraries(slapland PRIVATE ${_pc_libs})
        endif()
        unset(_pc_out)
        unset(_pc_libs)
    endforeach()
    target_link_libraries(slapland PRIVATE mpg123)
endif()

if(WIN32)
    target_sources(slapland PRIVATE slapland.rc)
endif()

target_compile_definitions(slapland PRIVATE
    SLAPLAND_INSTALL_RESOURCE_DIR="${CMAKE_INSTALL_FULL_DATADIR}/slapland")

set(RESOURCE_FILES
    hi-melody-cyrillic.otf
    slapland.png
    music1.mp3
    music2.mp3
    music3.mp3
    music4.mp3
    music5.mp3
    gameover1.mp3
    victory1.mp3
    menu1.mp3
    slap1.wav
    slap2.wav
    slap3.wav
    combo1.wav
    creaky-snow1.wav)

foreach(file IN LISTS RESOURCE_FILES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
        add_custom_command(TARGET slapland POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/${file}"
                    "$<TARGET_FILE_DIR:slapland>/${file}")
    endif()
endforeach()

install(TARGETS slapland DESTINATION ${CMAKE_INSTALL_BINDIR})

foreach(file IN LISTS RESOURCE_FILES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
        install(FILES "${file}" DESTINATION ${CMAKE_INSTALL_DATADIR}/slapland)
    endif()
endforeach()

set(DOC_FILES
    LICENSE
    README.md
    CREDITS.txt
    SIL-OFL-1.1.txt)
foreach(file IN LISTS DOC_FILES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
        install(FILES "${file}" DESTINATION ${CMAKE_INSTALL_DOCDIR}/slapland)
    endif()
endforeach()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/slapland.desktop")
    install(FILES slapland.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
endif()
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/slapland.png")
    install(FILES slapland.png
            DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps)
endif()
