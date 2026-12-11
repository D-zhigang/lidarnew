cmake_minimum_required(VERSION 3.16)
project(lidar_bridge LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
find_package(Threads REQUIRED)
add_library(lidar_bridge SHARED bridge.cpp
 leishen/ls_driver/GetLidarData.cpp
 leishen/ls_driver/GetLidarData_C16_v4_0.cpp
 leishen/ls_driver/GetLidarData_C32_v3_0.cpp
 leishen/ls_driver/GetLidarData_LS128.cpp)
target_include_directories(lidar_bridge PRIVATE rs_driver leishen/ls_driver)
target_compile_definitions(lidar_bridge PRIVATE DISABLE_PCAP_PARSE MLC_RAW_PACKET_ONLY)
target_link_libraries(lidar_bridge PRIVATE Threads::Threads)
if(WIN32)
 target_link_libraries(lidar_bridge PRIVATE ws2_32 iphlpapi)
 target_compile_definitions(lidar_bridge PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _USE_MATH_DEFINES)
 if(MSVC)
  set_property(TARGET lidar_bridge PROPERTY MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  target_compile_options(lidar_bridge PRIVATE /utf-8 /W3)
 endif()
endif()
install(TARGETS lidar_bridge RUNTIME DESTINATION . LIBRARY DESTINATION .)
