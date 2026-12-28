set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/icon.rc")
if (EXISTS "${APP_ICON_RESOURCE_WINDOWS}")
    message(STATUS "App icon resource found")
else ()
    unset(APP_ICON_RESOURCE_WINDOWS)
    message(STATUS "App icon resource not found!")
endif ()

# Add executable with settings based on configuration used
if (NOT BB_DEVELOPMENT AND WIN32)
    add_executable(Blightspire WIN32 "source/main.cpp" ${APP_ICON_RESOURCE_WINDOWS})
else ()
    add_executable(Blightspire "source/main.cpp")
endif ()

target_link_libraries(Blightspire
    PRIVATE CompilerFlags
    PRIVATE Engine
)

if (COMPILE_SHADERS)
    add_dependencies(Blightspire Shaders SlangShaders)
endif ()

target_compile_definitions(Blightspire PRIVATE GAME_SCRIPTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scripts")