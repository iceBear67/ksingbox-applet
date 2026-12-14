add_library(ksingboxplugin MODULE
    clashclient.cpp
    clashclient.h
    connectionmodel.cpp
    connectionmodel.h
    ksingboxplugin.cpp
    ksingboxplugin.h
)

target_link_libraries(ksingboxplugin PRIVATE
    Qt6::Core
    Qt6::Network
    Qt6::Qml
    Qt6::WebSockets
)

set_target_properties(ksingboxplugin PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/package/contents/code
)
