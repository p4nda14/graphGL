cmake_minimum_required(VERSION 3.15)
project(graphGL VERSION 1.0.0 LANGUAGES C CXX)   # C is needed for glad.c
 
include(GNUInstallDirs)
 
# Use the system GLFW if there is one, otherwise download it.
# (This is what lets Windows users build without installing anything extra.)
set(GRAPHGL_FETCHED_GLFW OFF)
find_package(glfw3 3.3 QUIET)
if(NOT TARGET glfw)
    include(FetchContent)
    set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(glfw
        GIT_REPOSITORY https://github.com/glfw/glfw.git
        GIT_TAG 3.4)
    FetchContent_MakeAvailable(glfw)
    set(GRAPHGL_FETCHED_GLFW ON)
endif()
 
add_library(graphGL
    src/graph.cpp
    includeLibs/glad/src/glad.c
)
add_library(graphGL::graphGL ALIAS graphGL)
 
target_compile_features(graphGL PUBLIC cxx_std_17)
 
target_include_directories(graphGL
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/src
        ${CMAKE_CURRENT_SOURCE_DIR}/includeLibs/glad/include
        ${CMAKE_CURRENT_SOURCE_DIR}/includeLibs/glm
)
 
 
target_link_libraries(graphGL PRIVATE glfw ${CMAKE_DL_LIBS})
 
set_target_properties(graphGL PROPERTIES
    VERSION ${PROJECT_VERSION}
    SOVERSION ${PROJECT_VERSION_MAJOR}
)
 
 
option(GRAPHGL_RUN_PREPROCESSOR "Run shader preprocessor (dev only)" OFF)
 
if(GRAPHGL_RUN_PREPROCESSOR)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_custom_target(run_preprocessor ALL
        COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/includeLibs/includeShader/main.py
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
    add_dependencies(graphGL run_preprocessor)
endif()
 
if(NOT GRAPHGL_FETCHED_GLFW)
install(TARGETS graphGL
    EXPORT graphGLTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
 
install(EXPORT graphGLTargets
    FILE graphGLTargets.cmake
    NAMESPACE graphGL::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/graphGL
)
 
include(CMakePackageConfigHelpers)
 
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/graphGLConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
 
configure_package_config_file(
    cmake/graphGLConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/graphGLConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/graphGL
)
 
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/graphGLConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/graphGLConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/graphGL
)
endif()
 
option(GRAPHGL_BUILD_EXAMPLES "Build the example program" ON)
if(GRAPHGL_BUILD_EXAMPLES AND EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/example/wave.cpp)
    add_executable(wave example/wave.cpp)
    target_link_libraries(wave PRIVATE graphGL)
endif()
