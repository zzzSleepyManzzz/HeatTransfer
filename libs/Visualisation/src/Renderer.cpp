#include "HeatTransfer/Visualisation/Renderer.h"

static_assert(sizeof(ImDrawIdx) == 4, "ImDrawIdx must be 32-bit to match conan_profile");

namespace HeatTransfer::Visualisation
{
    Renderer::Renderer()
    {
        Init();
    }

    Renderer::~Renderer()
    {
        Shutdown();
    }

    void Renderer::Init()
    {
        // Initialize GLFW
        if (!glfwInit())
        {
            std::cerr << "Failed to initialize GLFW" << std::endl;
            return;
        }

        // Setup OpenGL version
        const char* glsl_version = SetupOpenGLVersion();

        // Create window
        if (!OpenWindow())
            return;

        if (!LoadOpenGL())
            return;

        // Setup context
        CreateContexts();

        // Setup style
        SetupStyle();

        // Setup backend
        SetupBackend(glsl_version);

        // Initialise renderer members
        CreatePanels();
    }

    const char* Renderer::SetupOpenGLVersion()
    {
#if defined(__APPLE__)
        // GL 3.2 + GLSL 150 (MacOS)
        const char* glsl_version = "#version 150";
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // 3.2+ only
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);           // Required on MacOS
#else
        // GL 3.0 + GLSL 130 (Windows and Linux)
        const char* glsl_version = "#version 130";
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
#endif

        return glsl_version;
    }

    bool Renderer::OpenWindow()
    {
        GLFWmonitor* primaryMonitor = glfwGetPrimaryMonitor();
        const GLFWvidmode* mode = glfwGetVideoMode(primaryMonitor);

        int screenWidth = mode->width;
        int screenHeight = mode->height;

        _window = glfwCreateWindow(screenWidth, screenHeight, "Heat Transfer", nullptr, nullptr);

        if (!_window)
        {
            std::cerr << "Failed to create GLFW window" << std::endl;
            glfwTerminate();
            return false;
        }
        glfwMaximizeWindow(_window);
        glfwMakeContextCurrent(_window);

        return true;
    }

    bool Renderer::LoadOpenGL()
    {
        if (!gladLoadGL(glfwGetProcAddress))
        {
            std::cerr << "Failed to init GLAD" << std::endl;
            return false;
        }
        glfwSwapInterval(1); // Enable vsync - easier CPU load

        return true;
    }

    void Renderer::CreateContexts()
    {
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImPlot::CreateContext();
        ImPlot3D::CreateContext();
    }

    void Renderer::SetupStyle()
    {
        Theme::ApplyCharcoal();

        const auto dpiScale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor());

        ImGuiStyle& style = ImGui::GetStyle();
        style.FontSizeBase = 17.0f; // 13 (default) -> 17 pixels, before DPI scaling
        style.ScaleAllSizes(dpiScale);
        style.FontScaleDpi = dpiScale;

        Theme::LoadFonts();
    }

    void Renderer::SetupBackend(const char* glsl_version)
    {
        ImGui_ImplGlfw_InitForOpenGL(_window, true);
        ImGui_ImplOpenGL3_Init(glsl_version);
    }

    void Renderer::CreatePanels()
    {
        auto consoleLogger = std::make_shared<ConsoleLogger>();
        auto setupState = std::make_shared<SetupState>();

        _menuBar = std::make_shared<MenuBar>(consoleLogger, setupState, _window);
        _statusBar = std::make_shared<StatusBar>(consoleLogger, setupState);
        _sidePanel = std::make_shared<SidePanel>(consoleLogger, setupState);
        _plotsPanel = std::make_shared<PlotsPanel>(consoleLogger, setupState);
        _consolePanel = std::make_shared<ConsolePanel>(consoleLogger);
    }

    void Renderer::Render(std::shared_ptr<RendererModel> model)
    {
        // Start frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Show panels

        _menuBar->Render(model);
        _statusBar->Render(model);
        _sidePanel->Render(model);
        _plotsPanel->Render(model);
        _consolePanel->Render(model);

        // Render
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(_window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Swap buffers
        glfwSwapBuffers(_window);
    }

    bool Renderer::ShouldClose() const
    {
        return glfwWindowShouldClose(_window);
    }

    void Renderer::PollEvents()
    {
        glfwPollEvents();
    }

    void Renderer::Shutdown()
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();

        ImPlot3D::DestroyContext();
        ImPlot::DestroyContext();
        ImGui::DestroyContext();

        glfwDestroyWindow(_window);
        glfwTerminate();
    }
}