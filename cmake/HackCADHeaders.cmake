# Every header of our own compiles alone (#179): one generated source per header, which includes it twice (the second
# time tests its guard), built with the include paths, definitions and libraries of the target the header belongs to.
# A header that compiles only after another one stops the target `headers_self_contained` (test build.header_self_contained).

# hackcad_check_headers(<check target> <owner target> <header>...): one object library that compiles each header alone.
function(hackcad_check_headers check owner)
    set(sources "")
    foreach(header IN LISTS ARGN)
        file(RELATIVE_PATH name "${CMAKE_SOURCE_DIR}" "${header}")
        string(MAKE_C_IDENTIFIER "${name}" name)
        set(source "${CMAKE_BINARY_DIR}/headers_alone/${check}/${name}.cpp")
        file(CONFIGURE OUTPUT "${source}" CONTENT "#include \"${header}\"\n#include \"${header}\"\n")
        list(APPEND sources "${source}")
    endforeach()
    add_library(${check} OBJECT EXCLUDE_FROM_ALL ${sources})
    get_target_property(libraries ${owner} LINK_LIBRARIES)
    target_link_libraries(${check} PRIVATE ${libraries} hackcad_warnings)
    target_include_directories(${check} PRIVATE $<TARGET_PROPERTY:${owner},INCLUDE_DIRECTORIES>)
    target_compile_definitions(${check} PRIVATE $<TARGET_PROPERTY:${owner},COMPILE_DEFINITIONS>)
endfunction()

# The headers under include/ and src/, each with the target whose include paths it is written for.
function(hackcad_add_header_checks)
    set(areas "include=hackcad_core" "src/core/kernel=hackcad_kernel" "src/core=hackcad_core" "src/report=hackcad_report")
    if(HACKCAD_BUILD_SHELL) # the renderer needs Dawn, the shell Qt
        list(APPEND areas "src/render=hackcad_renderer" "src/shell=hackcad_shell")
    else()
        list(APPEND areas "src/render=hackcad_scene")
    endif()
    set(taken "")
    set(checks "")
    foreach(area IN LISTS areas)
        string(REPLACE "=" ";" area "${area}")
        list(GET area 0 folder)
        list(GET area 1 owner)
        file(GLOB_RECURSE headers CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/${folder}/*.h")
        list(REMOVE_ITEM headers ${taken} "") # src/core/kernel comes before src/core
        if(NOT HACKCAD_BUILD_SHELL) # without the shell, only the headers of the part of the view that needs no Dawn
            list(FILTER headers EXCLUDE REGEX "/(renderer|render_support|renderer_inside|shaders)\\.h$")
        endif()
        list(APPEND taken ${headers})
        string(MAKE_C_IDENTIFIER "headers_${folder}" check)
        hackcad_check_headers(${check} ${owner} ${headers})
        list(APPEND checks ${check})
    endforeach()
    add_custom_target(headers_self_contained)
    add_dependencies(headers_self_contained ${checks})
endfunction()
