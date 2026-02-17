cmake_minimum_required(VERSION 3.16)

project(CartesiaPP VERSION 0.1.0 LANGUAGES CXX)

option(CARTESIAPP_BUILD_SAMPLES "Build CartesiaPP sample applications" OFF)

add_subdirectory(lib/cartesiapp)

if(CARTESIAPP_BUILD_SAMPLES)
  add_subdirectory(samples)
endif()