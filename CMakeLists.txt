cmake_minimum_required(VERSION 3.20)
project(DataPersistence LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# MSVC: UTF-8 소스 파일 인코딩 명시 (한글 포함 파일 정상 처리)
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
)
FetchContent_MakeAvailable(nlohmann_json)

FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.14.0
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# 공유 라이브러리 (model + repository)
add_library(DataPersistenceLib
    src/model/Sample.cpp
    src/model/Order.cpp
    src/repository/SampleRepository.cpp
    src/repository/OrderRepository.cpp
)
target_include_directories(DataPersistenceLib PUBLIC src)
target_link_libraries(DataPersistenceLib PUBLIC nlohmann_json::nlohmann_json)

# 메인 실행 파일
add_executable(DataPersistence src/main.cpp)
target_link_libraries(DataPersistence DataPersistenceLib)

# 테스트 실행 파일
enable_testing()
add_executable(DataPersistenceTest
    test/SampleRepositoryTest.cpp
    test/OrderRepositoryTest.cpp
)
target_link_libraries(DataPersistenceTest
    DataPersistenceLib
    GTest::gtest_main
)

include(GoogleTest)
gtest_discover_tests(DataPersistenceTest)
