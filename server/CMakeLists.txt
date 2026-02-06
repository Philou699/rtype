cmake_minimum_required(VERSION 3.20)

# Find dependencies via Conan
find_package(asio REQUIRED)

# Server executable
add_executable(server
    src/main.cpp
    src/UdpServer.cpp
    src/count_point.cpp
    src/ServerCommon.cpp
    src/ServerHandlers.cpp
    src/ServerPong.cpp
    src/ServerSync.cpp
    src/ServerGameplay.cpp
)

# Link dependencies
target_link_libraries(server PRIVATE
    asio::asio
    engine
)

# C++20 standard
target_compile_features(server PRIVATE cxx_std_20)

# Set output directory
set_target_properties(server PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)
