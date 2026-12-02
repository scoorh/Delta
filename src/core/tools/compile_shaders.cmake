file(GLOB_RECURSE SHADER_FILES
        "${SOURCE_DIR}/*.comp"
        "${SOURCE_DIR}/*.vert"
        "${SOURCE_DIR}/*.frag"
)
file(MAKE_DIRECTORY "${DEST_DIR}")

get_filename_component(COMPILED_DATA_DIR "${DEST_DIR}" DIRECTORY)
set(SHADER_INCLUDE_DIR "${COMPILED_DATA_DIR}/shader_include")
file(MAKE_DIRECTORY "${SHADER_INCLUDE_DIR}")
execute_process(
        COMMAND "${PYTHON_EXECUTABLE}" -B "${CMAKE_CURRENT_LIST_DIR}/shader_constants.py"
        "${SHADER_HEADER}" "${SHADER_INCLUDE_DIR}/shader_constants.glsl"
        COMMAND_ERROR_IS_FATAL ANY
)

find_program(GLSLC glslc
        HINTS "$ENV{VULKAN_SDK}/Bin"
)

foreach(SHADER ${SHADER_FILES})
    get_filename_component(SHADER_NAME ${SHADER} NAME)
    set(OUT_FILE "${DEST_DIR}/${SHADER_NAME}.spv")

    message(STATUS "Compiling shader: ${SHADER_NAME}")

    execute_process(
            COMMAND "${GLSLC}" --target-env=vulkan1.3 "-I${SHADER_INCLUDE_DIR}" "${SHADER}" -o "${OUT_FILE}"
            RESULT_VARIABLE RESULT
    )

    if(NOT RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to compile shader: ${SHADER}")
    endif()

endforeach ()
