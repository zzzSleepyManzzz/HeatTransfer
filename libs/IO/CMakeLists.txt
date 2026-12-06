add_library(IO
    src/StlReader.cpp
)

target_include_directories(IO
    PUBLIC include
)

target_link_libraries(IO
    PUBLIC Core

    PRIVATE Tracy::TracyClient
)

add_library(HeatTransfer::IO ALIAS IO)
