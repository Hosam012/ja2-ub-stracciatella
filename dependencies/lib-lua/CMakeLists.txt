# \file dependencies/lib-lua/CMakeLists.txt

option(LOCAL_LUA_LIB "Download and build Lua instead of searching the system" ON)
if (NOT LOCAL_LUA_LIB)
    message(STATUS "Using system Lua")
    find_package(Lua "5.3" REQUIRED)
    if (NOT LUA_FOUND)
        message(FATAL_ERROR "Lua 5.3 not found")
    endif()

    set(LUA_INCLUDE_DIRS "${LUA_INCLUDE_DIR}" PARENT_SCOPE)

    add_library(lua INTERFACE)
    target_link_libraries(lua INTERFACE "${LUA_LIBRARY}")

    return()
endif()

message(STATUS "<lua>")

PROJECT(lua)

# create getter
set(SRC_DIR "${CMAKE_BINARY_DIR}/lib-lua/src")
configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/getter/CMakeLists.txt.in"
        "${CMAKE_CURRENT_BINARY_DIR}/getter/CMakeLists.txt"
        @ONLY
)

# execute getter with retry in case of transient network errors
execute_process(
    COMMAND ${CMAKE_COMMAND} . "-G${CMAKE_GENERATOR}" "-DCMAKE_SYSTEM_VERSION=${CMAKE_SYSTEM_VERSION}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/getter"
    RESULT_VARIABLE LUA_CFG_RES
)
if (NOT LUA_CFG_RES EQUAL 0)
    message(FATAL_ERROR "Failed to configure lua getter (exit ${LUA_CFG_RES})")
endif()

foreach(_attempt RANGE 1 3)
    execute_process(
        COMMAND ${CMAKE_COMMAND} --build "${CMAKE_CURRENT_BINARY_DIR}/getter"
        RESULT_VARIABLE LUA_GET_RES
    )
    if (LUA_GET_RES EQUAL 0 AND EXISTS "${SRC_DIR}/src/lua.h")
        break()
    endif()
    message(WARNING "lua download/extract attempt ${_attempt} failed (exit ${LUA_GET_RES}), retrying...")
endforeach()

if (NOT EXISTS "${SRC_DIR}/src/lua.h")
    message(FATAL_ERROR "lua sources missing (${SRC_DIR}/src/lua.h not found after retries)")
endif()


# include Lua source files in project
if(UNIX AND NOT MINGW AND NOT ANDROID)
    add_definitions("-DLUA_USE_POSIX")
endif()

set(LUA_INCLUDE_DIRS ${SRC_DIR}/src PARENT_SCOPE)

FILE(GLOB LUA_SRC "${SRC_DIR}/src/*.c")
LIST(REMOVE_ITEM LUA_SRC
    "${SRC_DIR}/src/lua.c"
    "${SRC_DIR}/src/luac.c")

ADD_LIBRARY(lua ${LUA_SRC})
message(STATUS "</lua>")