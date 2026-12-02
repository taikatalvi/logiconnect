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

# --- transport enums and HID++ codecs (no Qt, no OS dependency; used by the client) ---
add_library(devioenums STATIC src/DevioEnums.cpp src/DevioEnums.h
                       src/HidppCodec.cpp src/HidppCodec.h)

# --- device layer: discovery, HID++ requests, button actions (no Qt) ---
add_library(hidcore STATIC src/hid/HidIo.h
                    src/hid/HidDescriptor.cpp src/hid/HidDescriptor.h
                    src/hid/HidEnum.h
                    src/hid/Hidpp.cpp src/hid/Hidpp.h
                    src/hid/Actions.cpp src/hid/Actions.h
                    src/hid/SimDevice.cpp src/hid/SimDevice.h)
target_link_libraries(hidcore PUBLIC devioenums)

if(NOT WIN32)
    # plain POSIX + sysfs; only used for discovery on Linux, unit-tested everywhere else
    target_sources(hidcore PRIVATE src/hid/Hidraw.cpp src/hid/Hidraw.h)
endif()
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    # hidraw + sysfs, uinput
    target_sources(hidcore PRIVATE src/hid/HidEnumLinux.cpp src/hid/InputLinux.cpp)
elseif(APPLE OR WIN32)
    # hidapi: a system copy if present, else the official release
    find_package(hidapi QUIET)
    if(NOT TARGET hidapi::hidapi)
        include(FetchContent)
        set(BUILD_SHARED_LIBS OFF)
        set(HIDAPI_WITH_TESTS OFF CACHE BOOL "" FORCE)
        set(HIDAPI_BUILD_HIDTEST OFF CACHE BOOL "" FORCE)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5)   # hidapi 0.14 declares CMake 3.1.3; CMake 4 needs >= 3.5
        FetchContent_Declare(hidapi
            GIT_REPOSITORY https://github.com/libusb/hidapi.git
            GIT_TAG hidapi-0.14.0
            GIT_SHALLOW TRUE)
        FetchContent_MakeAvailable(hidapi)
    endif()
    target_sources(hidcore PRIVATE src/hid/HidEnumHidapi.cpp)
    target_link_libraries(hidcore PRIVATE hidapi::hidapi)
    if(APPLE)
        enable_language(OBJCXX)
        target_sources(hidcore PRIVATE src/hid/InputMac.mm)
        target_link_libraries(hidcore PRIVATE "-framework ApplicationServices" "-framework AppKit")
    else()
        target_sources(hidcore PRIVATE src/hid/InputWin.cpp)
    endif()
else()
    target_sources(hidcore PRIVATE src/hid/HidEnumNone.cpp src/hid/InputNone.cpp)
endif()

# --- hidagent: direct HID++ backend serving LogiConn (or --simulate) ---
qt_add_executable(hidagent src/hidagent/main.cpp src/hidagent/HidBackend.cpp
                           src/hidagent/HidBackend.h src/LogiConnFrame.h src/SocketPath.h)
target_link_libraries(hidagent PRIVATE Qt6::Core Qt6::Network hidcore)

enable_testing()
add_executable(devio_enums_test tests/devio_enums_test.cpp)
target_link_libraries(devio_enums_test PRIVATE devioenums)
add_test(NAME devio_enums COMMAND devio_enums_test)
add_executable(hidpp_codec_test tests/hidpp_codec_test.cpp)
target_link_libraries(hidpp_codec_test PRIVATE devioenums)
add_test(NAME hidpp_codec COMMAND hidpp_codec_test)
add_executable(hid_device_test tests/hid_device_test.cpp)
target_link_libraries(hid_device_test PRIVATE hidcore)
add_test(NAME hid_device COMMAND hid_device_test)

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
        qml/ThemeToggle.qml
    RESOURCES
        fonts/iconfont.ttf
        fonts/BrownPro-Regular.ttf
        fonts/BrownPro-Bold.ttf
        fonts/BrownPro-Light.ttf
)

target_link_libraries(logiqt PRIVATE Qt6::Quick Qt6::Gui devioenums)
# GUI app: no console window on Windows
set_target_properties(logiqt PROPERTIES WIN32_EXECUTABLE TRUE)

# `cmake --install build --prefix ~/.local` puts hidagent and logiqt into ~/.local/bin
install(TARGETS hidagent logiqt
        RUNTIME DESTINATION bin
        BUNDLE DESTINATION bin)
# Windows / macOS: also copy the Qt libraries and QML modules next to the binaries
# (Linux uses the system Qt)
if(WIN32 OR APPLE)
    qt_generate_deploy_qml_app_script(TARGET logiqt OUTPUT_SCRIPT logiqt_deploy
                                      NO_UNSUPPORTED_PLATFORM_ERROR)
    qt_generate_deploy_app_script(TARGET hidagent OUTPUT_SCRIPT hidagent_deploy
                                  NO_UNSUPPORTED_PLATFORM_ERROR)
    install(SCRIPT ${logiqt_deploy})
    install(SCRIPT ${hidagent_deploy})
endif()
