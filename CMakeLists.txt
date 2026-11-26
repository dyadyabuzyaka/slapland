cmake_minimum_required(VERSION 3.16)

project(slapland VERSION 0.8 LANGUAGES CXX)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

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

target_compile_definitions(slapland PRIVATE
    SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")

set(RESOURCE_FILES
    LICENSE.txt
    README.txt
    hi-melody-cyrillic.otf
    slapland.png
    slapland_screenshot1.png
    slapland_screenshot2.png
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

install(TARGETS slapland DESTINATION bin)

foreach(file IN LISTS RESOURCE_FILES)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${file}")
        install(FILES "${file}" DESTINATION bin)
    endif()
endforeach()

install(FILES slapland.desktop DESTINATION share/applications)

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/slapland.png")
    install(FILES slapland.png
            DESTINATION share/icons/hicolor/256x256/apps
            RENAME slapland.png)
endif()
