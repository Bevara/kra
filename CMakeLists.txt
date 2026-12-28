cmake_minimum_required(VERSION 3.7)
project(Filters)

include(filters.cmake)

add_definitions(-fpic -fvisibility=hidden)

SET(KRA_SRC
        ${CMAKE_CURRENT_SOURCE_DIR}/dmx_kra.c
        ${CMAKE_CURRENT_SOURCE_DIR}/kra_zip.c
)

# zlib is the one of the solver: only its header is needed here
set_source_files_properties(${CMAKE_CURRENT_SOURCE_DIR}/kra_zip.c PROPERTIES COMPILE_FLAGS "-sUSE_ZLIB=1")

SET(KRA_INC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

add_filter(kra
        "${KRA_SRC}"
        ""
        []
        ""
        "${KRA_INC}"
        ""
        "1")
