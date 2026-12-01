cmake_minimum_required(VERSION 3.20)
project(GameSwEng LANGUAGES C CXX RC)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(NOT WIN32 OR NOT MSVC)
    message(FATAL_ERROR "The game currently requires Windows and MSVC (Win32 fonts and monitoring).")
endif()
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_INSTALL OFF CACHE BOOL "" FORCE)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/glfw-3.4 EXCLUDE_FROM_ALL)
target_compile_options(glfw PRIVATE /utf-8)
add_executable(SimpleGame
    SimpleGame/PrototypeMain.cpp SimpleGame/GameApplication.cpp
    SimpleGame/Actor.cpp SimpleGame/SceneGraph.cpp SimpleGame/FunctionalActor.cpp
    SimpleGame/BatchRenderer.cpp SimpleGame/MeshCache.cpp SimpleGame/FrameProfiler.cpp
    SimpleGame/WorldMonitor.cpp SimpleGame/LifeSimulation.cpp SimpleGame/CharacterRig.cpp SimpleGame/StylizedRenderer.cpp SimpleGame/stdafx.cpp SimpleGame/MonitoringResources.rc)
target_compile_features(SimpleGame PRIVATE cxx_std_14)
target_compile_definitions(SimpleGame PRIVATE GLEW_STATIC UNICODE _UNICODE)
target_compile_options(SimpleGame PRIVATE /utf-8)
target_include_directories(SimpleGame PRIVATE SimpleGame)
if(CMAKE_SIZEOF_VOID_P EQUAL 8)
    set(GLEW_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/SimpleGame/Dependencies/x64/glew32s.lib")
else()
    set(GLEW_LIBRARY "${CMAKE_CURRENT_SOURCE_DIR}/SimpleGame/Dependencies/glew32s.lib")
endif()
target_link_libraries(SimpleGame PRIVATE glfw "${GLEW_LIBRARY}" opengl32 gdi32 user32 ws2_32 shell32)
target_link_options(SimpleGame PRIVATE
    "$<$<CONFIG:Release>:/SUBSYSTEM:WINDOWS>"
    "$<$<CONFIG:Release>:/ENTRY:mainCRTStartup>")

include(CTest)
if(BUILD_TESTING)
    add_executable(GameLogicTests tests/GameLogicTests.cpp
        SimpleGame/Actor.cpp SimpleGame/SceneGraph.cpp SimpleGame/FunctionalActor.cpp
        SimpleGame/BatchRenderer.cpp SimpleGame/MeshCache.cpp SimpleGame/FrameProfiler.cpp
        SimpleGame/WorldMonitor.cpp SimpleGame/LifeSimulation.cpp SimpleGame/CharacterRig.cpp SimpleGame/StylizedRenderer.cpp SimpleGame/stdafx.cpp SimpleGame/MonitoringResources.rc)
    target_compile_features(GameLogicTests PRIVATE cxx_std_14)
    target_compile_definitions(GameLogicTests PRIVATE GLEW_STATIC UNICODE _UNICODE)
    target_compile_options(GameLogicTests PRIVATE /utf-8)
    target_include_directories(GameLogicTests PRIVATE SimpleGame)
    target_link_libraries(GameLogicTests PRIVATE glfw "${GLEW_LIBRARY}" opengl32 gdi32 user32 ws2_32 shell32)
    add_test(NAME GameLogic COMMAND GameLogicTests)
    add_executable(LifeSimulationTests tests/LifeSimulationTests.cpp SimpleGame/LifeSimulation.cpp)
    target_compile_features(LifeSimulationTests PRIVATE cxx_std_14)
    target_compile_options(LifeSimulationTests PRIVATE /utf-8)
    target_include_directories(LifeSimulationTests PRIVATE SimpleGame)
    add_test(NAME LifeSimulation COMMAND LifeSimulationTests)
    add_executable(CharacterRigTests tests/CharacterRigTests.cpp SimpleGame/CharacterRig.cpp)
    target_compile_features(CharacterRigTests PRIVATE cxx_std_14)
    target_include_directories(CharacterRigTests PRIVATE SimpleGame)
    add_test(NAME CharacterRig COMMAND CharacterRigTests)
endif()
