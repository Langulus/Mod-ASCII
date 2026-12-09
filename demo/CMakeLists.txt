add_langulus_app(LangulusModASCIIDemo
   SOURCES        Main.cpp
   LIBRARIES      Langulus
                  $<$<NOT:$<BOOL:${WIN32}>>:pthread>
   DEPENDENCIES   LangulusModASCII
                  LangulusModFTXUI
                  LangulusModFileSystem
                  LangulusModAssetsGeometry
                  LangulusModPhysics
                  LangulusModInputSDL
)

set_property(TARGET LangulusModASCIIDemo APPEND PROPERTY LINK_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/data/castle.obj"
)

# Make the data dir                                                     
add_custom_command(
    TARGET LangulusModASCIIDemo POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy
      "$<TARGET_PROPERTY:LangulusModASCIIDemo,SOURCE_DIR>/data/castle.obj"
      "$<TARGET_FILE_DIR:LangulusModASCIIDemo>/data/assets/meshes/castle.obj"
)