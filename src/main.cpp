// CrystalViewer WASM 애플리케이션의 실행 진입점이다.
// 이 파일은 세부 기능 구현보다 GLFW, ImGui, Emscripten 런타임을 초기화하고
// 매 프레임 렌더링 제어권을 App::Render()로 위임하는 부트스트랩 역할을 담당한다.
#include "app.h"            // 앱 전체 UI, 스타일, 창 렌더링을 조율하는 오케스트레이터
#include "font_manager.h"   // ImGui context 이후 초기화되는 폰트 관리자
#include "mesh_manager.h"   // Mesh tree와 mesh 상태를 관리하는 싱글턴

// GLFW
// WASM/WebGL 환경에서 OpenGL ES 3.0 및 확장 헤더를 사용하도록 GLFW include 방식을 지정한다.
#define GLFW_INCLUDE_ES3    // Include OpenGL ES 3.0 headers
#define GLFW_INCLUDE_GLEXT  // Include to OpenGL ES extension headers
#include <GLFW/glfw3.h>

// ImGui
// GLFW platform backend와 OpenGL renderer backend를 연결하기 위한 ImGui 구현체이다.
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

// Emscripten
// 브라우저 canvas 크기 조회, JS bridge, main loop 등록에 사용한다.
#include <emscripten/emscripten.h>
#include <emscripten/html5.h>

// Emscripten은 C 스타일 callback을 main loop로 요구하므로,
// C++ lambda 형태의 프레임 루프 본문을 파일 static std::function에 저장한다.
#include <functional>
static std::function<void()>            MainLoopForEmscriptenP;

// Emscripten main loop에서 호출되는 C callback 어댑터이다.
// 실제 프레임 처리는 MainLoopForEmscriptenP에 저장된 lambda가 수행한다.
static void MainLoopForEmscripten()     { MainLoopForEmscriptenP(); }

// main() 안에서 일반 루프처럼 읽히도록 만든 매크로 쌍이다.
// 내부적으로는 emscripten_set_main_loop()에 callback을 등록해 브라우저 이벤트 루프에 제어권을 넘긴다.
#define EMSCRIPTEN_MAINLOOP_BEGIN       MainLoopForEmscriptenP = [&]() { do
#define EMSCRIPTEN_MAINLOOP_END         while (0); }; emscripten_set_main_loop(MainLoopForEmscripten, 0, true)

#if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION

/////////////// for vscode resize /////////////////
// VSCode/WebView 빌드에서 JS resize callback이 접근할 GLFW window 포인터이다.
// window 소유권은 GLFW에 있고, 이 변수는 resize bridge용 참조만 보관한다.
static GLFWwindow* g_window = nullptr;

extern "C" {
    // VSCode/WebView 쪽에서 호출할 수 있도록 C linkage와 Emscripten export 보존을 지정한다.
    EMSCRIPTEN_KEEPALIVE
    void onBrowserResize(int w, int h) {
        // JS console에 resize 호출 정보를 남겨 WebView resize bridge 동작을 확인한다.
        EM_ASM({
            console.log("onBrowserResize called:", $0, $1);
        }, w, h);

        // 아직 GLFW window가 준비되지 않은 초기 상태에서는 resize 처리를 건너뛴다.
        if (!g_window) return;

        // 브라우저 canvas 크기 변화를 GLFW window 크기에 반영한다.
        glfwSetWindowSize(g_window, w, h);

        // ImGui의 display size와 framebuffer scale도 같은 크기 기준으로 갱신한다.
        ImGuiIO& io = ImGui::GetIO();
        io.DisplaySize = ImVec2((float)w, (float)h);
        io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);

        // OpenGL viewport를 새 canvas 크기에 맞춘다.
        glViewport(0, 0, w, h);
    }
}

#endif

// GLFW에서 전달되는 error code를 사람이 읽기 쉬운 로그로 풀어 기록한다.
// 가이드 기준으로는 callback 등록 시점이 중요하며, 일반적으로 glfwInit() 이전 등록을 고려할 수 있다.
void OnGlfwError(int errorCode, const char* description) {
    SPDLOG_ERROR("GLFW error (code {}}): {}", errorCode, description);
    
    switch (errorCode)
    {
    case GLFW_NOT_INITIALIZED:
        SPDLOG_ERROR("GLFW has not been initialized");
        break;
    case GLFW_NO_CURRENT_CONTEXT:
        SPDLOG_ERROR("No OpenGL context is current"); 
        break;
    case GLFW_INVALID_ENUM:
        SPDLOG_ERROR("Invalid enum value was passed");
        break;
    case GLFW_INVALID_VALUE:
        SPDLOG_ERROR("Invalid value was passed");
        break;
    case GLFW_OUT_OF_MEMORY:
        SPDLOG_ERROR("Memory allocation failed");
        break;
    case GLFW_API_UNAVAILABLE:
        SPDLOG_ERROR("The requested API is unavailable");
        break;
    case GLFW_VERSION_UNAVAILABLE:
        SPDLOG_ERROR("The requested OpenGL version is unavailable");
        break;
    case GLFW_PLATFORM_ERROR:
        SPDLOG_ERROR("A platform-specific error occurred");
        break;
    case GLFW_FORMAT_UNAVAILABLE:
        SPDLOG_ERROR("The requested format is unavailable");
        break;
    }
}

// CrystalViewer WASM 런타임의 실제 진입점이다.
// App, MeshManager, GLFW, ImGui, backend, App window 초기화 후 Emscripten main loop를 등록한다.
int main(int argc, char* argv[]) {
    // 애플리케이션 부트스트랩 시작을 로그로 남긴다.
    SPDLOG_DEBUG("Start Vtk-Workbench");

    // 앱 전체 UI와 렌더링 흐름을 조율하는 싱글턴을 준비한다.
    App& app = App::Instance();

    // Mesh 관련 전역 관리 상태를 초기화한다.
    // main에서는 직접 조작하지 않고, 이후 App과 viewer 계층에서 사용될 준비만 보장한다.
    MeshManager& meshManager = MeshManager::Instance();

    // GLFW를 초기화해 WebGL/OpenGL context 생성 기반을 마련한다.
    if (!glfwInit()) {
        glfwSetErrorCallback(OnGlfwError);
        return -1;
    }
    
    SPDLOG_DEBUG("GLFW initialized");

    // 생성할 OpenGL context의 기본 조건을 지정한다.
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);  // For MSAA

    // WASM에서는 HTML canvas의 현재 크기를 읽어 초기 window 크기로 사용한다.
    int width, height;
    emscripten_get_canvas_element_size("#canvas", &width, &height);

    // canvas 크기에 맞는 GLFW window와 OpenGL context를 생성한다.
    auto window = glfwCreateWindow(width, height, "VTK-Workbench", nullptr, nullptr);
    if (!window) {
        SPDLOG_ERROR("Failed to create glfw window");
        glfwTerminate();
        return -1;
    }

    // VSCode/WebView 빌드에서는 resize callback에서 사용할 window 포인터를 저장한다.
    #if defined(WB_VSCODE_EXTENSION) && WB_VSCODE_EXTENSION
    g_window = window;
    #endif

    // 이후 OpenGL 및 ImGui backend 초기화가 이 context를 대상으로 동작하도록 설정한다.
    glfwMakeContextCurrent(window);
    SPDLOG_DEBUG("GLFW window created");

    // 실제 생성된 OpenGL/WebGL context 버전을 로그로 남긴다.
    auto glVersion = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    SPDLOG_DEBUG("OpenGL context version: {}", glVersion);

    // ImGui context를 생성한다.
    // FontManager와 App 스타일 초기화는 반드시 이 이후에 수행되어야 한다.
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();

    // ImGui ini 자동 저장을 끄고 App의 명시적 저장/복원 경로를 사용하도록 한다.
    io.IniFilename = nullptr;

    // 키보드 탐색, Docking, multi-viewport 등 전역 ImGui 옵션을 설정한다.
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable;
    io.ConfigViewportsNoAutoMerge = false;
    io.ConfigViewportsNoTaskBarIcon = true;
    io.ConfigDockingTransparentPayload = true;

    // ImGui context 생성 이후 폰트 관리자를 초기화한다.
    FontManager& fontManager = FontManager::Instance();

    // App이 담당하는 초기 색상, 폰트 크기, 상세 ImGui 스타일을 적용한다.
    app.SetInitColorStyle();
    app.SetInitFontSize();
    app.SetDetailedStyle();

    // device pixel ratio에 맞춰 ImGui style 크기를 보정한다.
    ImGui::GetStyle().ScaleAllSizes(app.DevicePixelRatio());

    // WebGL2/OpenGL ES 렌더링 backend에서 사용할 GLSL 버전이다.
    const char* glsl_version = "#version 300 es";    // OpenGL ES for WebGL

    // ImGui platform/backend를 GLFW window와 OpenGL context에 연결한다.
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplGlfw_InstallEmscriptenCallbacks(window, "#canvas");
    ImGui_ImplOpenGL3_Init(glsl_version);

    // App이 관리하는 ImGui 기반 창들을 초기화한다.
    app.InitImGuiWindows();

    // 브라우저 이벤트 루프에 연결될 메인 프레임 루프를 등록한다.
    SPDLOG_DEBUG("Start main loop");
    EMSCRIPTEN_MAINLOOP_BEGIN
    {
        // GLFW 입력 및 window 이벤트를 처리한다.
        glfwPollEvents();

        // window가 비활성화/iconified 상태이면 짧게 대기하고 이번 프레임을 건너뛴다.
        if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0)
        {
            ImGui_ImplGlfw_Sleep(10);
            continue;
        }

        // 새 ImGui 프레임을 시작한다.
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // 실제 UI, DockSpace, viewer 렌더링은 App 계층으로 위임한다.
        app.Render();

        // ImGui draw command를 생성하고 OpenGL backend로 렌더링한다.
        ImGui::Render();
        
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // Multi-viewport가 활성화된 경우 추가 platform window를 갱신하고 렌더링한다.
        // 처리 중 current context가 바뀔 수 있으므로 백업 후 복원한다.
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            GLFWwindow* backup_current_context = glfwGetCurrentContext();
            ImGui::UpdatePlatformWindows();
            ImGui::RenderPlatformWindowsDefault();
            glfwMakeContextCurrent(backup_current_context);
        }

        // 현재 프레임의 back buffer를 화면에 표시한다.
        glfwSwapBuffers(window);
    }
    EMSCRIPTEN_MAINLOOP_END;

    // ImGui backend와 context를 생성 역순에 가깝게 정리한다.
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    // GLFW window/context와 GLFW 런타임을 정리한다.
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
