set(APP_ICON_RESOURCE_WINDOWS "${CMAKE_CURRENT_SOURCE_DIR}/icon.rc")
if (EXISTS "${APP_ICON_RESOURCE_WINDOWS}")
    message(STATUS "App icon resource found")
else ()
    unset(APP_ICON_RESOURCE_WINDOWS)
    message(STATUS "App icon resource not found!")
endif ()

file(GLOB_RECURSE BLIGHTSPIRE_PUBLIC_HEADERS CONFIGURE_DEPENDS "source/public/*.hpp")
file(GLOB_RECURSE BLIGHTSPIRE_PRIVATE_HEADERS CONFIGURE_DEPENDS "source/private/*.hpp")
file(GLOB_RECURSE BLIGHTSPIRE_SOURCES CONFIGURE_DEPENDS "source/private/*.cpp")

# Add executable with settings based on configuration used
if (NOT BB_DEVELOPMENT AND WIN32)
    add_executable(Blightspire WIN32 "source/main.cpp" ${APP_ICON_RESOURCE_WINDOWS})
else ()
    add_executable(Blightspire "source/main.cpp")
endif ()

target_sources(Blightspire PRIVATE
    ${BLIGHTSPIRE_PUBLIC_HEADERS}
    ${BLIGHTSPIRE_PRIVATE_HEADERS}
    ${BLIGHTSPIRE_SOURCES}
)

target_include_directories(Blightspire PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/source/public"
    "${CMAKE_CURRENT_SOURCE_DIR}/source/private"
)

if(ENABLE_UNITY)
    target_enable_unity(Blightspire)
endif()

target_link_libraries(Blightspire
    PRIVATE CompilerFlags
    PRIVATE Engine
)

if (COMPILE_SHADERS)
    add_dependencies(Blightspire Shaders SlangShaders)
endif ()

target_compile_definitions(Blightspire PRIVATE GAME_SCRIPTS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/scripts")