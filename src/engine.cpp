#include "engine.h"
#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <numbers>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#undef APIENTRY // glad ya la define y windows.h la repite
#include <windows.h>
#endif

namespace {

// Los shaders se copian junto al ejecutable, así que no importa desde dónde se lance.
std::filesystem::path executableDir()
{
#ifdef _WIN32
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (length > 0 && length < MAX_PATH) return std::filesystem::path(path).parent_path();
#endif
    return std::filesystem::current_path();
}

#ifndef NDEBUG
void APIENTRY onGlMessage(GLenum, GLenum, GLuint, GLenum severity, GLsizei, const GLchar* text, const void*)
{
    if (severity != GL_DEBUG_SEVERITY_NOTIFICATION) std::cerr << "[OpenGL] " << text << '\n';
}
#endif

constexpr double degrees(double rad) { return rad * 180.0 / std::numbers::pi; }

} // namespace

Engine::~Engine()
{
    // El orden importa: los recursos de OpenGL necesitan el contexto todavía vivo.
    m_renderer3D.reset();
    m_renderer.reset();
    if (m_uiReady) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
    if (m_window) glfwDestroyWindow(m_window);
    if (m_glfwReady) glfwTerminate();
}

bool Engine::init(int width, int height, const std::string& name)
{
    glfwSetErrorCallback([](int, const char* text) { std::cerr << "[GLFW] " << text << '\n'; });
    if (!glfwInit()) return false;
    m_glfwReady = true;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
#ifndef NDEBUG
    glfwWindowHint(GLFW_OPENGL_DEBUG_CONTEXT, GLFW_TRUE);
#endif

    m_window = glfwCreateWindow(width, height, name.c_str(), nullptr, nullptr);
    if (!m_window) return false;
    glfwMakeContextCurrent(m_window);
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return false;
    glfwSwapInterval(1);

#ifndef NDEBUG
    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageCallback(onGlMessage, nullptr);
#endif

    try {
        m_renderer = std::make_unique<Renderer>(executableDir() / "shaders");
        glfwGetFramebufferSize(m_window, &m_width, &m_height);
        m_renderer->resize(m_width, m_height);
        m_renderer3D = std::make_unique<Renderer3D>(executableDir() / "shaders");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return false;
    }

    // El callback es una función C: recupera el objeto a través del puntero de usuario.
    glfwSetWindowUserPointer(m_window, this);
    glfwSetFramebufferSizeCallback(m_window, [](GLFWwindow* window, int w, int h) {
        auto* self = static_cast<Engine*>(glfwGetWindowUserPointer(window));
        self->m_width = w;
        self->m_height = h;
        self->m_renderer->resize(w, h);
    });

    float scale = 1.0f;
    glfwGetWindowContentScale(m_window, &scale, nullptr);
    m_options.pixelScale = scale;

    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    const char* font = "C:/Windows/Fonts/segoeui.ttf";
    if (std::filesystem::exists(font)) io.Fonts->AddFontFromFileTTF(font, 17.0f * scale);
    ImGui::StyleColorsDark();
    ImGuiStyle& style = ImGui::GetStyle();
    style.WindowRounding = 8.0f;
    style.FrameRounding = 4.0f;
    style.GrabRounding = 4.0f;
    style.WindowBorderSize = 0.0f;
    style.ItemSpacing = ImVec2(8.0f, 3.0f);
    style.FramePadding = ImVec2(4.0f, 2.0f);
    style.Colors[ImGuiCol_WindowBg] = ImVec4(0.03f, 0.04f, 0.07f, 0.88f);
    style.ScaleAllSizes(scale);
    ImGui_ImplGlfw_InitForOpenGL(m_window, true);
    ImGui_ImplOpenGL3_Init("#version 460 core");
    m_uiReady = true;
    applyPreset(m_preset);
    return true;
}

void Engine::run()
{
    double last = glfwGetTime();
    while (!glfwWindowShouldClose(m_window)) {
        glfwPollEvents();
        const double now = glfwGetTime();
        // Con tope, para que arrastrar la ventana no haga saltar la animación
        const float dt = float(std::min(now - last, 0.05));
        last = now;
        if (m_width == 0 || m_height == 0) { // minimizada
            glfwWaitEventsTimeout(0.1);
            continue;
        }
        update(dt);
        render();
    }
}

float Engine::worldPerPixel() const { return 2.0f * m_options.camera.halfHeight / float(m_height); }

glm::vec2 Engine::mouseWorld() const
{
    const ImVec2 mouse = ImGui::GetIO().MousePos;
    const glm::vec2 fromCenter(mouse.x - m_width * 0.5f, m_height * 0.5f - mouse.y);
    return m_options.camera.center + fromCenter * worldPerPixel();
}

void Engine::update(float dt)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    handleInput();
    if (m_showPanel) drawPanel();

    if (m_view == View::Space) {
        if (!m_paused) m_spaceTime += m_spaceSpeed * dt;
        if (m_autoOrbit) m_space.camera.yaw += 0.05f * dt;
        return;
    }

    if (!m_paused) m_options.time += m_speed * dt;
    if (m_dirty) {
        m_scene.rebuild();
        m_renderer->upload(m_scene.rays());
        m_dirty = false;
    }

    m_options.hovered = -1;
    const ImGuiIO& io = ImGui::GetIO();
    if (!io.WantCaptureMouse && !ImGui::IsMouseDown(ImGuiMouseButton_Left) && ImGui::IsMousePosValid())
        m_options.hovered = m_scene.nearestRay(mouseWorld(), 8.0f * m_options.pixelScale * worldPerPixel(),
                                              m_options.time);
    if (m_options.hovered >= 0) drawRayTooltip();
}

void Engine::render()
{
    if (m_view == View::Space) {
        m_space.rs = float(m_scene.settings.hole.radius());
        m_renderer3D->draw(m_width, m_height, m_space, m_post, m_spaceTime, m_autoOrbit);
    } else {
        m_renderer->draw(m_scene, m_options);
    }
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(m_window);
}

void Engine::setView(View view)
{
    m_view = view;
    m_draggingSource = m_draggingHole = false;
}

void Engine::applyPreset(int index)
{
    const BlackHolePreset& preset = blackHolePresets[index];
    m_preset = index;
    BlackHole& hole = m_scene.settings.hole;
    hole.mass = preset.mass;
    m_space.disc = preset.disc;
    m_space.camera.pitch = glm::radians(preset.pitchDegrees);
    m_space.camera.distance = preset.distanceRs * float(hole.radius());
    m_dirty = true;
}

void Engine::handleInput()
{
    if (!ImGui::GetIO().WantTextInput) {
        if (ImGui::IsKeyPressed(ImGuiKey_Tab, false)) setView(m_view == View::Space ? View::Flat : View::Space);
        if (ImGui::IsKeyPressed(ImGuiKey_Space, false)) m_paused = !m_paused;
        if (ImGui::IsKeyPressed(ImGuiKey_H, false)) m_showPanel = !m_showPanel;
        if (ImGui::IsKeyPressed(ImGuiKey_R, false)) (m_view == View::Space ? m_spaceTime : m_options.time) = 0.0f;
        if (ImGui::IsKeyPressed(ImGuiKey_Escape, false)) glfwSetWindowShouldClose(m_window, GLFW_TRUE);
        for (int i = 0; i < int(blackHolePresets.size()); ++i)
            if (ImGui::IsKeyPressed(ImGuiKey(ImGuiKey_1 + i), false)) applyPreset(i);
    }
    if (m_view == View::Space) handleSpaceInput();
    else handleFlatInput();
}

void Engine::handleSpaceInput()
{
    const ImGuiIO& io = ImGui::GetIO();
    OrbitCamera& camera = m_space.camera;
    const float rs = float(m_scene.settings.hole.radius());

    if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_C, false)) {
        const BlackHolePreset& preset = blackHolePresets[std::max(m_preset, 0)];
        camera = {};
        camera.pitch = glm::radians(preset.pitchDegrees);
        camera.distance = preset.distanceRs * rs;
    }
    if (!io.WantCaptureMouse) {
        camera.distance *= std::pow(0.92f, io.MouseWheel);
        if (ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            const float turn = 2.5f / float(m_height); // rad por píxel
            camera.yaw -= io.MouseDelta.x * turn;
            camera.pitch += io.MouseDelta.y * turn;
        }
    }
    // Un observador quieto solo existe fuera del horizonte; en el polo la cámara no sabría dónde es arriba.
    camera.distance = std::clamp(camera.distance, 2.0f * rs, 200.0f * rs);
    camera.pitch = std::clamp(camera.pitch, -1.55f, 1.55f);
}

void Engine::handleFlatInput()
{
    const ImGuiIO& io = ImGui::GetIO();
    Camera& camera = m_options.camera;
    SceneSettings& s = m_scene.settings;

    if (!io.WantTextInput && ImGui::IsKeyPressed(ImGuiKey_C, false)) camera = {};
    if (!ImGui::IsMouseDown(ImGuiMouseButton_Left)) m_draggingSource = m_draggingHole = false;
    if (io.WantCaptureMouse) return;

    if (io.MouseWheel != 0.0f) { // zoom hacia el cursor
        const glm::vec2 before = mouseWorld();
        camera.halfHeight = std::clamp(camera.halfHeight * std::pow(0.88f, io.MouseWheel), 0.5f, 60.0f);
        camera.center += before - mouseWorld();
    }

    if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        const glm::vec2 mouse = mouseWorld();
        const float grab = 16.0f * m_options.pixelScale * worldPerPixel();
        m_draggingSource = s.emitter == Emitter::PointSource && glm::length(mouse - glm::vec2(s.source)) < grab;
        m_draggingHole = !m_draggingSource
            && glm::length(mouse - glm::vec2(s.hole.position)) < std::max(float(s.hole.radius()), grab);
    }

    if (ImGui::IsMouseDown(ImGuiMouseButton_Left) && (io.MouseDelta.x != 0.0f || io.MouseDelta.y != 0.0f)) {
        const glm::vec2 delta = glm::vec2(io.MouseDelta.x, -io.MouseDelta.y) * worldPerPixel();
        if (m_draggingSource) s.source += delta;
        else if (m_draggingHole) s.hole.position += delta;
        else camera.center -= delta;
        m_dirty |= m_draggingSource || m_draggingHole;
    }
}

void Engine::drawPanel()
{
    const float scale = m_options.pixelScale;
    ImGui::SetNextWindowPos(ImVec2(m_width - 12.0f * scale, 12.0f * scale), ImGuiCond_Always, ImVec2(1.0f, 0.0f));
    ImGui::SetNextWindowSize(ImVec2(330.0f * scale, 0.0f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(0.0f, 0.0f), ImVec2(FLT_MAX, m_height - 24.0f * scale));
    ImGui::Begin("Agujero negro de Schwarzschild", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);
    ImGui::PushItemWidth(-115.0f * scale);

    int view = int(m_view);
    ImGui::RadioButton("Vista 2D", &view, int(View::Flat));
    ImGui::SameLine();
    ImGui::RadioButton("Vista 3D", &view, int(View::Space));
    if (View(view) != m_view) setView(View(view));
    ImGui::SameLine();
    ImGui::TextDisabled("(Tab)");

    drawHolePanel();
    if (m_view == View::Space) drawSpacePanel();
    else drawFlatPanel();

    ImGui::PopItemWidth();
    ImGui::End();
}

void Engine::drawHolePanel()
{
    BlackHole& hole = m_scene.settings.hole;
    ImGui::SeparatorText("Agujero negro");
    if (ImGui::BeginCombo("Modelo", m_preset < 0 ? "Personalizado" : blackHolePresets[m_preset].name)) {
        for (int i = 0; i < int(blackHolePresets.size()); ++i) {
            if (ImGui::Selectable(blackHolePresets[i].name, i == m_preset)) applyPreset(i);
            ImGui::SetItemTooltip("%s", blackHolePresets[i].info);
        }
        ImGui::EndCombo();
    }
    float mass = float(hole.mass);
    if (ImGui::SliderFloat("Masa", &mass, 0.1f, 2.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
        hole.mass = mass;
        m_preset = -1;
        m_dirty = true;
    }
    ImGui::Text("rs = %.2f   fotones = %.2f   b crít. = %.2f", hole.radius(), hole.photonSphere(),
                hole.criticalImpact());
}

void Engine::drawSpacePanel()
{
    DiscSettings& disc = m_space.disc;
    const float rs = float(m_scene.settings.hole.radius());

    ImGui::SeparatorText("Disco de acreción");
    bool changed = ImGui::Checkbox("Visible", &disc.enabled);
    ImGui::BeginDisabled(!disc.enabled);
    changed |= ImGui::SliderFloat("Radio int.", &disc.inner, 1.6f, 8.0f, "%.1f rs", ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::SliderFloat("Radio ext.", &disc.outer, 4.0f, 25.0f, "%.1f rs", ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::SliderFloat("Grosor", &disc.thickness, 0.015f, 0.3f, "%.3f", ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::SliderFloat("Densidad", &disc.density, 0.05f, 3.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::SliderFloat("Temperatura", &disc.temperature, 1500.0f, 25000.0f, "%.0f K",
                                  ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp);
    changed |= ImGui::SliderFloat("Doppler", &disc.doppler, 0.0f, 1.0f, "%.2f", ImGuiSliderFlags_AlwaysClamp);
    ImGui::SetItemTooltip("1 = físico: el lado que se acerca brilla más\n0 = sin efecto, como en la película");
    ImGui::EndDisabled();
    if (changed) m_preset = -1;

    ImGui::SeparatorText("Cámara");
    float distance = m_space.camera.distance / rs;
    if (ImGui::SliderFloat("Distancia", &distance, 2.0f, 100.0f, "%.1f rs", ImGuiSliderFlags_Logarithmic))
        m_space.camera.distance = distance * rs;
    float pitch = glm::degrees(m_space.camera.pitch);
    if (ImGui::SliderFloat("Inclinación", &pitch, -88.0f, 88.0f, "%.0f°")) m_space.camera.pitch = glm::radians(pitch);
    ImGui::SliderFloat("Campo", &m_space.camera.fov, 20.0f, 100.0f, "%.0f°", ImGuiSliderFlags_AlwaysClamp);
    ImGui::Checkbox("Girar sola", &m_autoOrbit);

    ImGui::SeparatorText("Imagen");
    ImGui::SliderFloat("Exposición", &m_post.exposure, 0.1f, 4.0f, "%.2f", ImGuiSliderFlags_Logarithmic);
    ImGui::SliderFloat("Resplandor", &m_post.bloom, 0.0f, 1.0f, "%.2f");
    ImGui::SliderFloat("Estrellas", &m_space.stars, 0.0f, 3.0f, "%.2f");
    ImGui::SliderFloat("Giro disco", &m_spaceSpeed, 0.0f, 20.0f, "%.1f");
    int quality = m_space.renderScale < 0.75f ? 0 : (m_space.renderScale < 1.25f ? 1 : 2);
    if (ImGui::Combo("Calidad", &quality, "Rápida\0Normal\0Alta\0")) {
        constexpr float scales[] = {0.5f, 1.0f, 1.5f};
        m_space.renderScale = scales[quality];
    }
    if (ImGui::Button(m_paused ? "Seguir" : "Pausar")) m_paused = !m_paused;
    ImGui::SameLine();
    ImGui::Text("%.0f FPS", ImGui::GetIO().Framerate);

    ImGui::Separator();
    ImGui::TextDisabled("Arrastrar: girar   Rueda: acercar");
    ImGui::TextDisabled("1-5: modelo   C: cámara   H: panel");
}

void Engine::drawFlatPanel()
{
    SceneSettings& s = m_scene.settings;
    const SceneStats& stats = m_scene.stats();

    ImGui::SeparatorText("Rayos");
    int emitter = int(s.emitter);
    if (ImGui::Combo("Emisor", &emitter, "Haz paralelo\0Fuente puntual\0Haz crítico\0")) {
        s.emitter = Emitter(emitter);
        m_options.time = 0.0f;
        m_dirty = true;
    }
    m_dirty |= ImGui::SliderInt("Cantidad", &s.rayCount, 1, 201, "%d", ImGuiSliderFlags_AlwaysClamp);
    if (s.emitter == Emitter::ParallelBeam) {
        float height = float(s.halfHeight);
        if (ImGui::SliderFloat("Semialtura", &height, 0.5f, 15.0f, "%.2f")) {
            s.halfHeight = height;
            m_dirty = true;
        }
    }

    ImGui::SeparatorText("Integración");
    int integrator = int(s.trace.integrator);
    if (ImGui::Combo("Método", &integrator, "Euler explícito\0Euler semi-implícito\0RK4\0")) {
        s.trace.integrator = Integrator(integrator);
        m_dirty = true;
    }
    float step = float(s.trace.dt);
    if (ImGui::SliderFloat("Paso dt", &step, 0.005f, 0.2f, "%.3f",
                           ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp)) {
        s.trace.dt = step;
        m_dirty = true;
    }

    ImGui::SeparatorText("Animación");
    ImGui::SliderFloat("Velocidad", &m_speed, 0.5f, 30.0f, "%.1f");
    ImGui::SliderFloat("Brillo", &m_options.glow, 0.0f, 2.0f, "%.2f");
    if (ImGui::Button(m_paused ? "Seguir" : "Pausar")) m_paused = !m_paused;
    ImGui::SameLine();
    if (ImGui::Button("Reiniciar")) m_options.time = 0.0f;
    ImGui::SameLine();
    ImGui::Checkbox("Guías", &m_options.guides);

    ImGui::SeparatorText("Resultados");
    ImGui::TextColored(ImVec4(1.0f, 0.55f, 0.35f, 1.0f), "Caen %d", stats.captured);
    ImGui::SameLine();
    ImGui::TextColored(ImVec4(0.45f, 0.75f, 1.0f, 1.0f), "Escapan %d", stats.escaped);
    if (stats.orbiting > 0) {
        ImGui::SameLine();
        ImGui::Text("Sin terminar %d", stats.orbiting);
    }
    ImGui::Text("Error de energía máx. %.1e", stats.maxEnergyError);
    ImGui::Text("Cálculo %.1f ms   %.0f FPS", stats.traceMs, ImGui::GetIO().Framerate);
    if (ImGui::Button("Valores de comprobación")) {
        s = {};
        m_options.time = 0.0f;
        m_preset = -1;
        m_dirty = true;
    }

    ImGui::Separator();
    ImGui::TextDisabled("Rueda: zoom   Arrastrar: mover");
    ImGui::TextDisabled("Arrastra el agujero para moverlo");
    if (s.emitter == Emitter::PointSource) ImGui::TextDisabled("Arrastra la fuente para moverla");
    ImGui::TextDisabled("1-5: modelo   R: reiniciar   H: panel");
}

void Engine::drawRayTooltip()
{
    const Ray& ray = m_scene.rays()[m_options.hovered];
    const double rs = m_scene.settings.hole.radius();

    ImGui::BeginTooltip();
    ImGui::Text("Rayo %d", m_options.hovered + 1);
    ImGui::Text("b = %.4f (%.3f rs)", ray.impactParameter(), ray.impactParameter() / rs);
    ImGui::Text("r mínimo = %.3f rs", ray.minRadius() / rs);
    if (ray.state() == Ray::State::Captured) {
        ImGui::TextUnformatted("Cae en el agujero");
    } else {
        ImGui::Text("Desviación = %.1f° (%.2f vueltas)", degrees(ray.deflection()),
                    ray.deflection() / (2.0 * std::numbers::pi));
        if (ray.impactParameter() > 0.0)
            ImGui::TextDisabled("Aprox. 2rs/b = %.1f°", degrees(2.0 * rs / ray.impactParameter()));
    }
    ImGui::EndTooltip();
}
