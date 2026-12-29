cmake_minimum_required(VERSION 3.25)

project(survival_game LANGUAGES C CXX) # GLFW is written in C
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(Engine)
# add_subdirectory(Game) # remove the first # when Game/main.cpp exists
