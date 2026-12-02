cmake_minimum_required(VERSION 3.21)
project(LogiNative VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Quick Gui Network)
qt_standard_project_setup(REQUIRES 6.5)

# --- C++ mock agent (replaces the Python one) ---
qt_add_executable(mockagent src/mock_agent.cpp)
target_link_libraries(mockagent PRIVATE Qt6::Core Qt6::Network)

# --- transport enums / HID collection mapping (no Qt dependency) ---
add_library(devioenums STATIC src/DevioEnums.cpp src/DevioEnums.h
                       src/HidppCodec.cpp src/HidppCodec.h)

enable_testing()
add_executable(devio_enums_test tests/devio_enums_test.cpp)
target_link_libraries(devio_enums_test PRIVATE devioenums)
add_test(NAME devio_enums COMMAND devio_enums_test)
add_executable(hidpp_codec_test tests/hidpp_codec_test.cpp)
target_link_libraries(hidpp_codec_test PRIVATE devioenums)
add_test(NAME hidpp_codec COMMAND hidpp_codec_test)

qt_add_executable(logiqt
    src/main.cpp
    src/AgentClient.cpp
    src/AgentClient.h
)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(logiqt
    URI LogiNative
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/Theme.qml
        qml/HomeView.qml
        qml/DeviceView.qml
    RESOURCES
        fonts/iconfont.ttf
        fonts/BrownPro-Regular.ttf
        fonts/BrownPro-Bold.ttf
        fonts/BrownPro-Light.ttf
)

target_link_libraries(logiqt PRIVATE Qt6::Quick Qt6::Gui devioenums)
