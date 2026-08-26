cmake_minimum_required(VERSION 3.19)
project(Systemd-Monitor LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets LinguistTools)

qt_standard_project_setup()

qt_add_executable(Systemd-Monitor
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    daemonlistreader.h daemonlistreader.cpp
    daemonlistreader.h daemonlistreader.cpp
    daemonclassifier.h daemonclassifier.cpp
    metricaggregator.h
    metricaggregator.cpp


)

# У CMakeLists.txt
qt_add_resources(Systemd-Monitor "resources"
    FILES
        style.qss
)

qt_add_translations(
    TARGETS Systemd-Monitor
    TS_FILES Systemd-Monitor_uk_UA.ts
)

target_link_libraries(Systemd-Monitor
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS Systemd-Monitor
    BUNDLE  DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET Systemd-Monitor
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
