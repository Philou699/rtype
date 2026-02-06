cmake_minimum_required(VERSION 3.20)

# Force CMake to use Conan's packages instead of system packages
set(CMAKE_FIND_PACKAGE_PREFER_CONFIG TRUE)

# Find dependencies via Conan (will prefer Conan's version due to PREPEND)
# Note: SFML via Conan includes audio dependencies, but we check for Audio component
# If audio is disabled in conanfile.txt, we need to handle it differently
find_package(SFML REQUIRED COMPONENTS System Window Graphics)
find_package(asio REQUIRED)

# Audio dependencies: Use SFML's bundled dependencies on Windows, system libraries on Unix
if(WIN32)
    # On Windows, SFML via Conan should include all audio dependencies
    # If SFML Audio is available, use it; otherwise link to SFML's dependencies
    set(OPENAL_LIBRARIES "")
    set(VORBIS_LIBRARIES "")
    set(VORBISFILE_LIBRARIES "")
    set(FLAC_LIBRARIES "")
    set(OPENAL_INCLUDE_DIRS "")
    set(VORBIS_INCLUDE_DIRS "")
    set(VORBISFILE_INCLUDE_DIRS "")
    set(FLAC_INCLUDE_DIRS "")
else()
    # On Unix/Linux, use pkg-config to find system audio libraries
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(OPENAL REQUIRED openal)
    pkg_check_modules(VORBIS REQUIRED vorbis)
    pkg_check_modules(VORBISFILE REQUIRED vorbisfile)
    pkg_check_modules(FLAC REQUIRED flac)
endif()

# Audio dependencies: Use SFML's bundled dependencies on Windows, system libraries on Unix
if(WIN32)
    # On Windows, SFML via Conan should include all audio dependencies
    # If SFML Audio is available, use it; otherwise link to SFML's dependencies
    set(OPENAL_LIBRARIES "")
    set(VORBIS_LIBRARIES "")
    set(VORBISFILE_LIBRARIES "")
    set(FLAC_LIBRARIES "")
    set(OPENAL_INCLUDE_DIRS "")
    set(VORBIS_INCLUDE_DIRS "")
    set(VORBISFILE_INCLUDE_DIRS "")
    set(FLAC_INCLUDE_DIRS "")
else()
    # On Unix/Linux, use pkg-config to find system audio libraries
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(OPENAL REQUIRED openal)
    pkg_check_modules(VORBIS REQUIRED vorbis)
    pkg_check_modules(VORBISFILE REQUIRED vorbisfile)
    pkg_check_modules(FLAC REQUIRED flac)
endif()

# Client executable
add_executable(client
    src/main.cpp
    src/WindowManager.cpp
    src/Renderer.cpp
    src/TextureManager.cpp
    src/ResourceLoader.cpp
    src/AudioManager.cpp
    src/Button.cpp
    src/TextField.cpp
    src/MenuState.cpp
    src/MenuStateBackground.cpp
    src/MenuStateButtons.cpp
    src/MenuStateRendering.cpp
    src/LobbyState.cpp
    src/PongLobbyState.cpp
    src/OptionsState.cpp
    src/GameplayState.cpp
    src/GameplayStateBackground.cpp
    src/GameplayStateEffects.cpp
    src/GameplayStateInput.cpp
    src/GameplayStateNetwork.cpp
    src/GameplayStateRendering.cpp
    src/GameplayStateUI.cpp
    src/PongGameplayState.cpp
    src/NetworkManager.cpp
)

# Include directories
target_include_directories(client PRIVATE
    include
    ${CMAKE_SOURCE_DIR}/engine/include
)

# Link dependencies
target_link_libraries(client PRIVATE
    sfml-system
    sfml-window
    sfml-graphics
    engine
    asio::asio
)

# Add audio libraries only on Unix (Windows uses SFML's bundled dependencies)
if(UNIX AND NOT APPLE)
    target_link_libraries(client PRIVATE
        ${OPENAL_LIBRARIES}
        ${VORBIS_LIBRARIES}
        ${VORBISFILE_LIBRARIES}
        ${FLAC_LIBRARIES}
    )
    target_include_directories(client PRIVATE
        ${OPENAL_INCLUDE_DIRS}
        ${VORBIS_INCLUDE_DIRS}
        ${VORBISFILE_INCLUDE_DIRS}
        ${FLAC_INCLUDE_DIRS}
    )
endif()

# C++20 standard
target_compile_features(client PRIVATE cxx_std_20)

# Set output directory
set_target_properties(client PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin
)

