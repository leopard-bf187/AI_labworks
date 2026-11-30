# Standalone AI Lab 5 application. The Krystallic Engine itself is prebuilt.
# Its public headers are in /public and Windows import libraries/DLLs in /build.

if(NOT WIN32)
    message(FATAL_ERROR "AI_Lab5: the included prebuilt Krystallic libraries are Windows-only.")
endif()

# Debug: Win64d, Checked: Win64c, Release: Win64 (and corresponding architectures).
set(LAB5_KRYSTALLIC_COMPONENTS core engine filesys platform render_dx11 render_gl4 stdlib)
set(LAB5_KRYSTALLIC_TARGETS)

foreach(component IN LISTS LAB5_KRYSTALLIC_COMPONENTS)
    set(imported_target "Lab5_Krystallic_${component}")
    add_library(${imported_target} SHARED IMPORTED GLOBAL)
    set_property(TARGET ${imported_target} PROPERTY IMPORTED_CONFIGURATIONS Debug Checked Release)

    foreach(config IN ITEMS Debug Checked Release)
        string(TOUPPER "${config}" config_upper)
        KrystallicGetConfigSuffix("${config}" config_suffix)

        set(lib_dir "${CMAKE_SOURCE_DIR}/build/${KRYSTALLIC_PLATFORM}${config_suffix}")
        set(import_lib "${lib_dir}/${component}.lib")
        set(runtime_dll "${lib_dir}/${component}.dll")

        if(NOT EXISTS "${import_lib}" OR NOT EXISTS "${runtime_dll}")
            message(FATAL_ERROR "AI_Lab5: missing prebuilt ${component} (${config}) in ${lib_dir}")
        endif()

        set_target_properties(${imported_target} PROPERTIES "IMPORTED_IMPLIB_${config_upper}" "${import_lib}" "IMPORTED_LOCATION_${config_upper}" "${runtime_dll}")
    endforeach()

    list(APPEND LAB5_KRYSTALLIC_TARGETS ${imported_target})
endforeach()

# Keep the project configurable while the application is still being designed.
# The placeholder becomes a real executable once main.cpp has been added.
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/main.cpp")
    add_custom_target(AI_Lab5 ALL COMMAND "${CMAKE_COMMAND}" -E echo "AI_Lab5: add src_lab5/main.cpp to build the executable." VERBATIM)
    message(STATUS "AI_Lab5: main.cpp is not present; created a placeholder build target.")
    return()
endif()

file(GLOB_RECURSE LAB5_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB_RECURSE LAB5_HEADERS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.h")

add_executable(AI_Lab5 ${LAB5_SOURCES} ${LAB5_HEADERS})
SetCppMode(AI_Lab5)
SetWarnings(AI_Lab5)
if(MSVC)
    target_compile_options(AI_Lab5 PRIVATE /utf-8)
endif()
SetEngineTargetLayout(AI_Lab5)

target_include_directories(AI_Lab5 PRIVATE "${CMAKE_SOURCE_DIR}/public" "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(AI_Lab5 PRIVATE ${LAB5_KRYSTALLIC_TARGETS})

# Both IDE launches and installed builds use resources relative to the executable.
set_target_properties(AI_Lab5 PROPERTIES VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:AI_Lab5>")

foreach(imported_target IN LISTS LAB5_KRYSTALLIC_TARGETS)
    add_custom_command(TARGET AI_Lab5 POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:${imported_target}>" "$<TARGET_FILE_DIR:AI_Lab5>" VERBATIM)
    install(FILES "$<TARGET_FILE:${imported_target}>" DESTINATION "${SRC_FINAL_ENGINE_DIR}")
endforeach()

if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../SBoxData")
    add_custom_command(TARGET AI_Lab5 POST_BUILD COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/../SBoxData" "$<TARGET_FILE_DIR:AI_Lab5>/SBoxData" VERBATIM)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../SBoxData" DESTINATION "${SRC_FINAL_ENGINE_DIR}")
endif()
