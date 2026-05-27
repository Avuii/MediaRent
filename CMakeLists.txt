cmake_minimum_required(VERSION 3.19)
project(MediaRent LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets Sql)

qt_standard_project_setup()

qt_add_executable(MediaRent
    WIN32 MACOSX_BUNDLE
    main.cpp
    mediarent.cpp
    mediarent.h
    mediarent.ui
)

qt_add_resources(MediaRent "app_icons"
    PREFIX "/icons"
    BASE "icons"
    FILES
        icons/add.png
        icons/add-user.png
        icons/cancel.png
        icons/delete.png
        icons/export.png
        icons/extend.png
        icons/refresh.png
        icons/return.png
        icons/rent.png
        icons/save.png
        icons/search.png
)

target_link_libraries(MediaRent
    PRIVATE
        Qt::Core
        Qt::Widgets
        Qt::Sql
)

install(TARGETS MediaRent
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY  DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET MediaRent
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)

install(SCRIPT ${deploy_script})