cmake_minimum_required(VERSION 3.16)
project(xex_dashboard_core LANGUAGES CXX)

add_library(xex_dashboard_core
    core/DashboardState.cpp
    core/ShowcaseLibrary.cpp
)

target_include_directories(xex_dashboard_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/core)
set_target_properties(xex_dashboard_core PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

add_executable(xex_dashboard_core_tests tests/DashboardStateTests.cpp)
target_link_libraries(xex_dashboard_core_tests PRIVATE xex_dashboard_core)
set_target_properties(xex_dashboard_core_tests PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

enable_testing()
add_test(NAME dashboard_state COMMAND xex_dashboard_core_tests)

add_executable(xex_dashboard_design_spec_tests tests/DesignSpecTests.cpp)
target_include_directories(xex_dashboard_design_spec_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/xbox360)
set_target_properties(xex_dashboard_design_spec_tests PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
add_test(NAME design_spec COMMAND xex_dashboard_design_spec_tests)

# Compile the platform adapter against declaration-only host stubs. This catches
# ordinary C++98 errors without pretending to replace the proprietary XDK linker.
add_library(xex_dashboard_xdk_syntax OBJECT
    xbox360/GodLauncher.cpp
    xbox360/LibraryScanner.cpp
    xbox360/ResidentRuntimeLoader.cpp
    xbox360/Renderer.cpp
    xbox360/StorageMounts.cpp
    xbox360/XexDashboard.cpp
)
target_include_directories(xex_dashboard_xdk_syntax PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stubs
    ${CMAKE_CURRENT_SOURCE_DIR}/core
    ${CMAKE_CURRENT_SOURCE_DIR}/xbox360
)
target_compile_definitions(xex_dashboard_xdk_syntax PRIVATE XEX_DASHBOARD_HOST_SYNTAX=1)
set_target_properties(xex_dashboard_xdk_syntax PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)

add_library(xex_dashboard_runtime_xdk_syntax OBJECT
    xbox360/runtime/RetroRuntime.cpp
    xbox360/runtime/TitleFingerprint.cpp
)
target_include_directories(xex_dashboard_runtime_xdk_syntax PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/tests/stubs
)
target_compile_definitions(xex_dashboard_runtime_xdk_syntax PRIVATE XEX_DASHBOARD_HOST_SYNTAX=1)
set_target_properties(xex_dashboard_runtime_xdk_syntax PROPERTIES
    CXX_STANDARD 98
    CXX_STANDARD_REQUIRED YES
    CXX_EXTENSIONS NO
)
