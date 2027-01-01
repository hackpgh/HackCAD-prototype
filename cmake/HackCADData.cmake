# Writes the bytes of the data files that are part of the core as lists of numbers, which C++ files include: the schema,
# so that the core checks commands against exactly the one that is published, the project types and the printers. Numbers, because
# compilers limit the length of a text. Not C++ files of their own: llvm-cov cannot read a library with an object file
# that has no functions.
set(HACKCAD_GENERATED "${PROJECT_BINARY_DIR}/generated")

# hackcad_embed(<name>.inc <file>...): the files one after another, each followed by a zero.
function(hackcad_embed target)
    set(numbers "")
    foreach(file IN LISTS ARGN)
        set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${file}")
        file(READ "${file}" bytes HEX)
        string(REGEX REPLACE "(..)" "0x\\1," bytes "${bytes}")
        string(APPEND numbers "${bytes}0,\n")
    endforeach()
    file(CONFIGURE OUTPUT "${HACKCAD_GENERATED}/${target}" CONTENT "${numbers}")
endfunction()

hackcad_embed(hc_schema.inc "${PROJECT_SOURCE_DIR}/include/hackcad/hc_schema.json")
hackcad_embed(profiles.inc "${PROJECT_SOURCE_DIR}/data/catalogue.json" "${PROJECT_SOURCE_DIR}/data/tool_sets.json"
    "${PROJECT_SOURCE_DIR}/data/profiles/woodworking.json" "${PROJECT_SOURCE_DIR}/data/profiles/print3d.json"
    "${PROJECT_SOURCE_DIR}/data/profiles/electronics.json" "${PROJECT_SOURCE_DIR}/data/profiles/machining.json"
    "${PROJECT_SOURCE_DIR}/data/common_tools.json")
hackcad_embed(printers.inc "${PROJECT_SOURCE_DIR}/data/printers/prusa-mk4.json" "${PROJECT_SOURCE_DIR}/data/printers/bambu-p1s-ams.json")
# The built-in library (R-LIB-001, R-LIB-003): every part file, in the order of their names. tests/core/library makes them.
file(GLOB HACKCAD_LIBRARY_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/library/*.json")
list(SORT HACKCAD_LIBRARY_FILES)
hackcad_embed(library.inc ${HACKCAD_LIBRARY_FILES})
# The built-in lumber and sheet goods (R-WOOD-001).
file(GLOB HACKCAD_STOCK_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/stock/*.json")
list(SORT HACKCAD_STOCK_FILES)
hackcad_embed(stock.inc ${HACKCAD_STOCK_FILES})
# The built-in cutting profiles (R-XCH-013 C2, C3).
hackcad_embed(cutting.inc "${PROJECT_SOURCE_DIR}/data/cutting/hackpgh-laser.json" "${PROJECT_SOURCE_DIR}/data/cutting/plain.json")
# The built-in table of ISO 286 fits (R-MACH-003); the file names its source.
hackcad_embed(fits.inc "${PROJECT_SOURCE_DIR}/data/fits/iso-286.json")
# The built-in table of threads, tap drills, clearance holes and heads (R-MACH-004, R-MACH-005); the file names its sources.
hackcad_embed(screw_holes.inc "${PROJECT_SOURCE_DIR}/data/holes/screw-holes.json")
# The built-in saw (R-WOOD-004 C4).
hackcad_embed(saws.inc "${PROJECT_SOURCE_DIR}/data/saws/table-saw.json")
# The built-in machine (R-CAM-004 C6).
hackcad_embed(machines.inc "${PROJECT_SOURCE_DIR}/data/machines/shapeoko-3-xl.json")
# The starter set of the tool library (R-CAM-005, R-CAM-007); each file names its sources.
file(GLOB HACKCAD_BIT_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/bits/*.json")
list(SORT HACKCAD_BIT_FILES)
hackcad_embed(bits.inc ${HACKCAD_BIT_FILES})
# The presets of the pin map (R-ELEC-032 C3).
file(GLOB HACKCAD_PRESET_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/presets/*.json")
list(SORT HACKCAD_PRESET_FILES)
hackcad_embed(presets.inc ${HACKCAD_PRESET_FILES})
# The boards that are ready to insert (R-ELEC-013).
file(GLOB HACKCAD_BOARD_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/board_templates/*.json")
list(SORT HACKCAD_BOARD_FILES)
hackcad_embed(board_templates.inc ${HACKCAD_BOARD_FILES})
# The templates of the start screen and the built-in sample projects (R-APP-015 C5, R-LIB-011 C4).
file(GLOB HACKCAD_STARTER_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/starters/*.json")
list(SORT HACKCAD_STARTER_FILES)
hackcad_embed(starters.inc ${HACKCAD_STARTER_FILES})
# The built-in tutorials (R-APP-021, R-APP-022).
file(GLOB HACKCAD_TUTORIAL_FILES CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/data/tutorials/*.json")
list(SORT HACKCAD_TUTORIAL_FILES)
hackcad_embed(tutorials.inc ${HACKCAD_TUTORIAL_FILES})
# Their texts once more, as lupdate finds texts only in source files (R-APP-027 C1). The app shows them with coreWords().
set(texts "")
foreach(file IN LISTS HACKCAD_TUTORIAL_FILES)
    file(STRINGS "${file}" lines ENCODING UTF-8 REGEX "\"(text|why|name|make|finished)\": \"")
    foreach(line IN LISTS lines)
        string(REGEX MATCH "\"(text|why|name|make|finished)\": (\"[^\"]*\")" found "${line}")
        string(REPLACE ";" "@semicolon@" found "${CMAKE_MATCH_2}") # which would end an entry of the list
        list(APPEND texts "    QT_TRANSLATE_NOOP(\"CoreWords\", ${found}),\n")
    endforeach()
endforeach()
list(REMOVE_DUPLICATES texts)
list(JOIN texts "" texts)
string(REPLACE "@semicolon@" ";" texts "${texts}")
file(CONFIGURE OUTPUT "${HACKCAD_GENERATED}/tutorial_texts.h" CONTENT
    "// Written by cmake/HackCADData.cmake from data/tutorials.\n#include <QtGlobal>\n[[maybe_unused]] constexpr const char *tutorialTexts[]{\n@texts@};\n" @ONLY)
# The built-in font (R-SKT-042 C9): the whole file as its makers release it, docs/dependencies.md.
hackcad_embed(font.inc "${PROJECT_SOURCE_DIR}/data/fonts/Inter-Bold.ttf")
