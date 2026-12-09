###########################################################################
#   Project: bufr2synop                                                   #
#                                                                         #
#   Copyright (C) 2016-2024 by Guillermo Ballester Valor                  #
#   gbvalor@ogimet.com                                                    #
#                                                                         #
#   GNU General Public License v2 or above                                #
###########################################################################
# 
# CMalkeLists.txt file for bufr2synop/src/bufrdeco
#

INCLUDE_DIRECTORIES( ${CMAKE_BINARY_DIR} ${all_includes})

LINK_DIRECTORIES( ${dir_libs} )

# The sources are compiled once, into an object library, for both the shared library and a static one.
# Only the functions marked with BUFRDECO_API in bufrdeco.h are exported from the shared library
# (-fvisibility=hidden). The static one, with every function, is not installed: the unit tests use it
# to call internal functions.
add_library(bufrdeco_objects OBJECT bufrdeco.h bufrdeco_internal.h bufrdeco.c bufrdeco_read.c bufrdeco_tableB.c bufrdeco_tableC.c
        bufrdeco_tableD.c bufrdeco_utils.c bufrdeco_tree.c bufrdeco_data.c bufrdeco_compressed.c bufrdeco_f2.c 
        bufrdeco_print.c bufrdeco_memory.c bufrdeco_csv.c bufrdeco_wmo.c bufrdeco_print_html.c bufrdeco_json.c bufrdeco_offsets.c )
set_target_properties(bufrdeco_objects PROPERTIES POSITION_INDEPENDENT_CODE ON C_VISIBILITY_PRESET hidden)

add_library(bufrdeco SHARED $<TARGET_OBJECTS:bufrdeco_objects>)
target_link_libraries(bufrdeco m)

add_library(bufrdeco_static STATIC $<TARGET_OBJECTS:bufrdeco_objects>)
set_target_properties(bufrdeco_static PROPERTIES OUTPUT_NAME bufrdeco)
SET_TARGET_PROPERTIES (bufrdeco PROPERTIES 
                       VERSION ${PROJECT_VERSION} 
                       SOVERSION ${LIB_SOVERSION})
# macOS records SOVERSION as the compatibility version of the library, and its current version must
# not be lower (older dyld refuses to load it): N.minor.patch instead of the project version
if (APPLE)
  set_target_properties(bufrdeco PROPERTIES
                        MACHO_COMPATIBILITY_VERSION ${LIB_SOVERSION}
                        MACHO_CURRENT_VERSION ${LIB_SOVERSION}.${PROJECT_VERSION_MINOR}.${PROJECT_VERSION_PATCH})
endif()

INSTALL(FILES bufrdeco.h DESTINATION ${CMAKE_INSTALL_INCLUDEDIR} PERMISSIONS OWNER_WRITE OWNER_READ GROUP_READ WORLD_READ)
  
INSTALL(TARGETS bufrdeco DESTINATION ${CMAKE_INSTALL_LIBDIR})

configure_file(bufrdeco.pc.in ${CMAKE_CURRENT_BINARY_DIR}/bufrdeco.pc @ONLY)
INSTALL(FILES ${CMAKE_CURRENT_BINARY_DIR}/bufrdeco.pc DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
