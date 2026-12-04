
add_executable(AxoPlotl-Example-CustomObject
    main.cpp
    HexahedronObject.cpp
)

target_link_libraries(AxoPlotl-Example-CustomObject PUBLIC
    AxoPlotlCore   
)