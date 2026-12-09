file(GLOB_RECURSE
   LANGULUS_MOD_ASCII_TEST_SOURCES 
   LIST_DIRECTORIES FALSE CONFIGURE_DEPENDS
   *.cpp
)

add_langulus_test(LangulusModASCIITest
   SOURCES        ${LANGULUS_MOD_ASCII_TEST_SOURCES}
   LIBRARIES      Langulus
                  $<$<NOT:$<BOOL:${WIN32}>>:pthread>
   DEPENDENCIES   LangulusModASCII
                  LangulusModFTXUI
                  LangulusModFileSystem
                  LangulusModAssetsGeometry
                  LangulusModPhysics
)

set_property(TARGET LangulusModASCIITest APPEND PROPERTY LINK_DEPENDS
   "$<TARGET_PROPERTY:LangulusModAssetsGeometry,SOURCE_DIR>/test/data/separate-indices.obj"
   "${CMAKE_CURRENT_SOURCE_DIR}/../demo/data/castle.obj"
   "${CMAKE_CURRENT_SOURCE_DIR}/data/shadow-fixture.obj"
)

add_custom_command(
   TARGET LangulusModASCIITest POST_BUILD
   COMMAND ${CMAKE_COMMAND} -E make_directory
      "$<TARGET_FILE_DIR:LangulusModASCIITest>/data/assets/meshes"
   COMMAND ${CMAKE_COMMAND} -E copy
      "$<TARGET_PROPERTY:LangulusModAssetsGeometry,SOURCE_DIR>/test/data/separate-indices.obj"
      "$<TARGET_FILE_DIR:LangulusModASCIITest>/data/assets/meshes/separate-indices.obj"
   COMMAND ${CMAKE_COMMAND} -E copy
      "${CMAKE_CURRENT_SOURCE_DIR}/../demo/data/castle.obj"
      "$<TARGET_FILE_DIR:LangulusModASCIITest>/data/assets/meshes/castle.obj"
   COMMAND ${CMAKE_COMMAND} -E copy
      "${CMAKE_CURRENT_SOURCE_DIR}/data/shadow-fixture.obj"
      "$<TARGET_FILE_DIR:LangulusModASCIITest>/data/assets/meshes/shadow-fixture.obj"
)