cmake_minimum_required(VERSION 3.20)

# Find dependencies via Conan
find_package(EnTT REQUIRED)
find_package(spdlog REQUIRED)
find_package(nlohmann_json REQUIRED)
find_package(SFML REQUIRED)

# Engine library (STATIC because we have .cpp files)
add_library(engine STATIC
    src/World.cpp
    src/GameState.cpp
    src/systems/MovementSystem.cpp
    src/systems/RenderSystemWrapper.cpp
    src/systems/BulletSystem.cpp
    src/systems/WeaponSystem.cpp
    src/systems/CollisionSystem.cpp
    src/systems/ExplosionSystem.cpp
    src/systems/PowerUpSystem.cpp
    src/systems/AdvancedEnemyBehaviorSystem.cpp
    src/systems/ChasingEnemyBehaviorSystem.cpp
    src/systems/EnemyShootingSystem.cpp
    src/systems/EnemyBoundarySystem.cpp
    src/GameConfigLoader.cpp
    src/GameFactory.cpp
    src/components/Sprite.cpp
    src/components/Gameplay.cpp
    src/components/Collision.cpp
)

# Include directories
target_include_directories(engine PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

# Link dependencies
target_link_libraries(engine PUBLIC
    EnTT::EnTT
    spdlog::spdlog
    nlohmann_json::nlohmann_json
    sfml::sfml
)

# C++20 standard
target_compile_features(engine PUBLIC cxx_std_20)

