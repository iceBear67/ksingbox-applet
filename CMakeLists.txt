cmake_minimum_required(VERSION 3.21)

project(ksingbox-applet VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(ECM 6.0 REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${ECM_MODULE_PATH} ${CMAKE_MODULE_PATH})
include(KDEInstallDirs6)

find_package(Qt6 6.6 REQUIRED COMPONENTS Core Network WebSockets Qml)

add_subdirectory(src)

add_custom_target(stage-package ALL
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/package
        ${CMAKE_CURRENT_BINARY_DIR}/package
    COMMENT "Staging applet package"
)
add_dependencies(stage-package ksingboxplugin)

install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/package/
        DESTINATION ${KDE_INSTALL_DATADIR}/plasma/plasmoids/com.icybear.ksingbox
)
