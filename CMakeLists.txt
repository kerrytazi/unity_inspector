cmake_minimum_required(VERSION 3.13)
project("unity_inspector")

# You can find this version in .exe -> Properties -> Details -> Product version
set(ICMF_UNITY_VERSION 2022.3.22f2)
add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/../Il2CppModFramework" "Il2CppModFramework")

config_mod(unity_inspector)

# Add pch to speed up compilation of mod
target_precompile_headers(unity_inspector PRIVATE src/pch.hpp)

# To make includes from src easier
target_include_directories(unity_inspector PRIVATE "src")

# Set our mod as startup project.
# So we can simply Ctrl+Shift+B to build it
set_property(DIRECTORY "${CMAKE_CURRENT_LIST_DIR}" PROPERTY VS_STARTUP_PROJECT unity_inspector)

set(UNITY_INSPECTOR_DEBUG_GAME "" CACHE STRING "Game name for debugging")

if(NOT UNITY_INSPECTOR_DEBUG_GAME STREQUAL "")
	message(STATUS "UNITY_INSPECTOR_DEBUG_GAME: ${UNITY_INSPECTOR_DEBUG_GAME}")

	set_target_properties(unity_inspector PROPERTIES
		VS_DEBUGGER_COMMAND "$<TARGET_FILE:dll_injector>"
		VS_DEBUGGER_COMMAND_ARGUMENTS "--target-name ${UNITY_INSPECTOR_DEBUG_GAME} --dll-name $<TARGET_FILE:unity_inspector>"
		VS_DEBUGGER_ATTACH "false"
	)
endif()
