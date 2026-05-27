cmake_minimum_required(VERSION 3.21)

project(CrashAnalyzerAndroid VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Qt6 6.8 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2 Concurrent)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(CrashAnalyzerAndroid
    src/main.cpp
    src/CrashAnalyzerController.cpp
    src/CrashAnalyzerController.h
    src/MissingModuleModel.cpp
    src/MissingModuleModel.h
    src/ReportLineModel.cpp
    src/ReportLineModel.h
    resources/app-icons.qrc
    resources/CrashAnalyzerAndroid.rc
)

qt_add_qml_module(CrashAnalyzerAndroid
    URI CrashAnalyzer
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(CrashAnalyzerAndroid
    PRIVATE
        Qt6::Concurrent
        Qt6::Core
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Qt6::QuickControls2
)

set_target_properties(CrashAnalyzerAndroid PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)
