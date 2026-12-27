cmake_minimum_required(VERSION 3.25)
project(stellar_demo LANGUAGES CXX)

include(FetchContent)
FetchContent_Declare(stellar
    URL https://github.com/stescobedo92/stellar/releases/download/v0.2.0/stellar-0.2.0.tar.gz
    URL_HASH SHA512=7c1c46f23039a97f11667211e8d2294e7a1f8bcb841da2ad887d500ea73ff47b4d3dd40795dd1acedf44293bf77ccc0793af7ae4c6db79251aa999328e96fa1b
)
FetchContent_MakeAvailable(stellar)

add_executable(demo main.cpp)
target_link_libraries(demo PRIVATE stellar::stellar)
