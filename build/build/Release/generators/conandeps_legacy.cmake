message(STATUS "Conan: Using CMakeDeps conandeps_legacy.cmake aggregator via include()")
message(STATUS "Conan: It is recommended to use explicit find_package() per dependency instead")

find_package(asio)
find_package(EnTT)
find_package(spdlog)
find_package(SFML)
find_package(nlohmann_json)
find_package(GTest)

set(CONANDEPS_LEGACY  asio::asio  EnTT::EnTT  spdlog::spdlog  sfml::sfml  nlohmann_json::nlohmann_json  gtest::gtest )