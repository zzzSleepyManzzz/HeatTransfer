include(FetchContent)

FetchContent_Declare(implot3d
    GIT_REPOSITORY https://github.com/brenocq/implot3d.git
    GIT_TAG dc53089543240d167bee1740604e32ed7061e8c6 # v0.5
)
FetchContent_MakeAvailable(implot3d)

FetchContent_Declare(nfd
    GIT_REPOSITORY https://github.com/btzy/nativefiledialog-extended.git
    GIT_TAG 65b2f070a0fcfee0d453a64e770a217ab0b6ff4f # v1.4.1
)
set(NFD_PORTAL ON CACHE BOOL "Use xdg-desktop-portal instead of GTK")
set(NFD_WAYLAND OFF CACHE BOOL "Support Wayland on Linux")
FetchContent_MakeAvailable(nfd)

add_library(Visualisation
    src/ConditionEditor.cpp
    src/ConsoleLogger.cpp
    src/Renderer.cpp
    src/RendererModel.cpp
    src/RenderFrameData.cpp
    src/StatisticsData.cpp
    src/Slicer.cpp
    src/VolumeMesh.cpp
    src/VolumeMeshCache.cpp
    src/IPanel.cpp
    src/SidePanel.cpp
    src/PlotsPanel.cpp
    src/PartData.cpp
    src/PartTab.cpp
    src/OutlinePlotter.cpp
    src/MeshPlotter.cpp
    src/PlotAxes.cpp
    src/ViewControls.cpp
    src/PartConditions.cpp
    src/ConsolePanel.cpp
    src/MenuBar.cpp
    src/StatusBar.cpp
    src/Theme.cpp

    ${implot3d_SOURCE_DIR}/implot3d.cpp
    ${implot3d_SOURCE_DIR}/implot3d_items.cpp
    ${implot3d_SOURCE_DIR}/implot3d_meshes.cpp
)

# Get ImGui's base path and store it
get_target_property(IMGUI_BASE_DIR imgui::imgui INTERFACE_INCLUDE_DIRECTORIES)
set(IMGUI_BINDINGS "${IMGUI_BASE_DIR}/../res/bindings")
set(IMGUI_STDLIB "${IMGUI_BASE_DIR}/../res/misc/cpp")

target_sources(Visualisation PRIVATE
    "${IMGUI_BINDINGS}/imgui_impl_glfw.cpp"
    "${IMGUI_BINDINGS}/imgui_impl_opengl3.cpp"
    "${IMGUI_STDLIB}/imgui_stdlib.cpp"
)

set_source_files_properties(
    ${implot3d_SOURCE_DIR}/implot3d.cpp
    ${implot3d_SOURCE_DIR}/implot3d_items.cpp
    ${implot3d_SOURCE_DIR}/implot3d_meshes.cpp
    PROPERTIES COMPILE_OPTIONS "-w"
)

target_include_directories(Visualisation
    PUBLIC include
    PUBLIC "${IMGUI_BINDINGS}"
    PRIVATE "${IMGUI_STDLIB}"
)

target_include_directories(Visualisation SYSTEM
    PUBLIC "${implot3d_SOURCE_DIR}"
)

target_link_libraries(Visualisation
    PUBLIC SimulationRunner
    PUBLIC glfw
    PUBLIC glad::glad
    PUBLIC opengl::opengl
    PUBLIC imgui::imgui
    PUBLIC implot::implot

    PRIVATE nfd::nfd
    PRIVATE Tracy::TracyClient
    PRIVATE CompilerWarnings
)

target_compile_definitions(Visualisation
    PRIVATE VISUALISATION_ROOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
    PRIVATE FONTS_DIR="${PROJECT_SOURCE_DIR}/assets/fonts"
)

add_library(HeatTransfer::Visualisation ALIAS Visualisation)
