add_library(IO
    src/StlReader.cpp
    src/VtkWriter.cpp
)

target_include_directories(IO
    PUBLIC include
)

target_link_libraries(IO
    PUBLIC Core

    PRIVATE Tracy::TracyClient
    PRIVATE CompilerWarnings
)

add_library(HeatTransfer::IO ALIAS IO)
