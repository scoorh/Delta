set(BLENDER_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/data")
file(GLOB_RECURSE BLENDER_FILES CONFIGURE_DEPENDS
        RELATIVE "${BLENDER_SOURCE_DIR}"
        "${BLENDER_SOURCE_DIR}/*.blend"
)

list(FILTER BLENDER_FILES EXCLUDE REGEX "(^|/)temporary/")
list(TRANSFORM BLENDER_FILES PREPEND "${BLENDER_SOURCE_DIR}/")

file(GLOB BLENDER_INSTALL_DIRS LIST_DIRECTORIES true "$ENV{ProgramFiles}/Blender Foundation/Blender *")
list(SORT BLENDER_INSTALL_DIRS COMPARE NATURAL ORDER DESCENDING)
find_program(BLENDER_EXECUTABLE NAMES blender HINTS ${BLENDER_INSTALL_DIRS} REQUIRED)

add_custom_target(export_meshes
        COMMAND "${BLENDER_EXECUTABLE}"
        --quiet --background --factory-startup --disable-autoexec --python-exit-code 1
        --python "${CMAKE_CURRENT_LIST_DIR}/blender_exporter.py"
        -- --sync "${COMPILED_RESOURCES_DIR}/mesh" ${BLENDER_FILES}
        COMMENT "Exporting Blender meshes"
        VERBATIM
)
