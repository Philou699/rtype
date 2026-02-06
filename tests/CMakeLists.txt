cmake_minimum_required(VERSION 3.20)

find_package(GTest REQUIRED)
find_package(nlohmann_json REQUIRED)

add_executable(unit_tests
    TestCollisionSystem.cpp
    TestMovementSystem.cpp
    TestBulletSystem.cpp
    TestWeaponSystem.cpp
    TestEnemyBoundarySystem.cpp
    TestPowerUpSystem.cpp
    TestEnemyShootingSystem.cpp
)

target_link_libraries(unit_tests PRIVATE
    engine
    GTest::gtest
    GTest::gtest_main
    nlohmann_json::nlohmann_json
)

include(GoogleTest)
gtest_discover_tests(unit_tests)
