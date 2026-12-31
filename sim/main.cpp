// SPDX-License-Identifier: AGPL-3.0-or-later
#include <cmath>
#include <cstdio>
#include <GLFW/glfw3.h>
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "udp_listener.hpp"

namespace {

float g_yaw = 25.0f;
float g_pitch = 18.0f;
float g_dist = 4.6f;
bool g_dragging = false;
double g_last_x = 0.0, g_last_y = 0.0;

void mouse_btn_cb(GLFWwindow* win, int button, int action, int) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    if (button == GLFW_MOUSE_BUTTON_LEFT) {
        g_dragging = (action == GLFW_PRESS);
        glfwGetCursorPos(win, &g_last_x, &g_last_y);
    }
}

void cursor_pos_cb(GLFWwindow*, double x, double y) {
    if (!g_dragging) return;
    g_yaw += static_cast<float>(x - g_last_x) * 0.4f;
    g_pitch = std::clamp(g_pitch + static_cast<float>(y - g_last_y) * 0.4f, -80.0f, 80.0f);
    g_last_x = x;
    g_last_y = y;
}

void scroll_cb(GLFWwindow*, double, double yoff) {
    if (ImGui::GetIO().WantCaptureMouse) return;
    g_dist = std::clamp(g_dist - static_cast<float>(yoff) * 0.3f, 1.8f, 12.0f);
}

void set_perspective(float fov_deg, float aspect, float znear, float zfar) {
    float f = 1.0f / std::tan(fov_deg * 0.5f * 3.14159265f / 180.0f);
    float m[16] = {
        f / aspect, 0, 0, 0,
        0, f, 0, 0,
        0, 0, (zfar + znear) / (znear - zfar), -1,
        0, 0, (2.0f * zfar * znear) / (znear - zfar), 0
    };
    glLoadMatrixf(m);
}

void draw_box(float sx, float sy, float sz, float r, float g, float b) {
    float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
    glNormal3f(0, 0, 1);
    glVertex3f(-hx, -hy, hz); glVertex3f(hx, -hy, hz); glVertex3f(hx, hy, hz); glVertex3f(-hx, hy, hz);
    glNormal3f(0, 0, -1);
    glVertex3f(hx, -hy, -hz); glVertex3f(-hx, -hy, -hz); glVertex3f(-hx, hy, -hz); glVertex3f(hx, hy, -hz);
    glNormal3f(-1, 0, 0);
    glVertex3f(-hx, -hy, -hz); glVertex3f(-hx, -hy, hz); glVertex3f(-hx, hy, hz); glVertex3f(-hx, hy, -hz);
    glNormal3f(1, 0, 0);
    glVertex3f(hx, -hy, hz); glVertex3f(hx, -hy, -hz); glVertex3f(hx, hy, -hz); glVertex3f(hx, hy, hz);
    glNormal3f(0, 1, 0);
    glVertex3f(-hx, hy, hz); glVertex3f(hx, hy, hz); glVertex3f(hx, hy, -hz); glVertex3f(-hx, hy, -hz);
    glNormal3f(0, -1, 0);
    glVertex3f(-hx, -hy, -hz); glVertex3f(hx, -hy, -hz); glVertex3f(hx, -hy, hz); glVertex3f(-hx, -hy, hz);
    glEnd();
}

void draw_grid() {
    glColor3f(0.22f, 0.25f, 0.30f);
    glBegin(GL_LINES);
    for (int i = -6; i <= 6; ++i) {
        glVertex3f(static_cast<float>(i), -1.2f, -6.0f);
        glVertex3f(static_cast<float>(i), -1.2f, 6.0f);
        glVertex3f(-6.0f, -1.2f, static_cast<float>(i));
        glVertex3f(6.0f, -1.2f, static_cast<float>(i));
    }
    glEnd();
}

void render_scene(const festivitly::sim::SimTelemetry& tel, double time_s) {
    float lr = std::min(1.0f, (tel.led_color_.r + tel.led_color_.w * 0.6f) / 255.0f);
    float lg = std::min(1.0f, (tel.led_color_.g + tel.led_color_.w * 0.6f) / 255.0f);
    float lb = std::min(1.0f, (tel.led_color_.b + tel.led_color_.w * 0.6f) / 255.0f);

    draw_grid();

    constexpr int kPixels = 60;
    for (int i = 0; i < kPixels; ++i) {
        float ang = (static_cast<float>(i) / kPixels) * 2.0f * 3.14159265f;
        float wave = 0.75f + 0.25f * std::sin(ang * 4.0f - static_cast<float>(time_s) * 5.0f);
        glPushMatrix();
        glTranslatef(std::cos(ang) * 1.65f, -1.12f, std::sin(ang) * 1.65f);
        draw_box(0.09f, 0.09f, 0.09f, lr * wave, lg * wave, lb * wave);
        glPopMatrix();
    }

    glPushMatrix();
    glTranslatef(0.0f, -0.75f, 0.0f);
    draw_box(0.75f, 0.85f, 0.55f, 0.18f, 0.22f, 0.28f);
    glTranslatef(0.0f, 0.05f, 0.29f);
    draw_box(0.45f, 0.45f, 0.05f, lr, lg, lb);
    glPopMatrix();

    float l_arm_deg = tel.current_deg_[2] - 90.0f;
    glPushMatrix();
    glTranslatef(-0.52f, -0.45f, 0.0f);
    glRotatef(l_arm_deg, 0.0f, 0.0f, 1.0f);
    glTranslatef(-0.35f, 0.0f, 0.0f);
    draw_box(0.65f, 0.16f, 0.16f, 0.85f, 0.22f, 0.25f);
    glTranslatef(-0.36f, 0.0f, 0.0f);
    draw_box(0.18f, 0.22f, 0.18f, lr, lg, lb);
    glPopMatrix();

    float r_arm_deg = -(tel.current_deg_[3] - 90.0f);
    glPushMatrix();
    glTranslatef(0.52f, -0.45f, 0.0f);
    glRotatef(r_arm_deg, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.35f, 0.0f, 0.0f);
    draw_box(0.65f, 0.16f, 0.16f, 0.18f, 0.72f, 0.35f);
    glTranslatef(0.36f, 0.0f, 0.0f);
    draw_box(0.18f, 0.22f, 0.18f, lr, lg, lb);
    glPopMatrix();

    float pan_deg = tel.current_deg_[0] - 90.0f;
    float tilt_deg = tel.current_deg_[1] - 90.0f;
    glPushMatrix();
    glTranslatef(0.0f, -0.15f, 0.0f);
    glRotatef(pan_deg, 0.0f, 1.0f, 0.0f);
    glRotatef(tilt_deg, 1.0f, 0.0f, 0.0f);

    glTranslatef(0.0f, 0.35f, 0.0f);
    draw_box(0.62f, 0.56f, 0.56f, 0.90f, 0.86f, 0.80f);

    glPushMatrix();
    glTranslatef(-0.15f, 0.06f, 0.29f);
    draw_box(0.12f, 0.10f, 0.04f, lr, lg, lb);
    glTranslatef(0.30f, 0.0f, 0.0f);
    draw_box(0.12f, 0.10f, 0.04f, lr, lg, lb);
    glPopMatrix();

    glTranslatef(0.0f, 0.33f, 0.0f);
    draw_box(0.84f, 0.08f, 0.84f, 0.95f, 0.95f, 0.98f);
    glTranslatef(0.0f, 0.22f, 0.0f);
    draw_box(0.46f, 0.38f, 0.46f, 0.85f, 0.15f, 0.20f);
    glTranslatef(0.0f, 0.24f, 0.0f);
    draw_box(0.18f, 0.18f, 0.18f, lr, lg, lb);
    glPopMatrix();
}

} // namespace

int main() {
    if (!glfwInit()) return 1;

    GLFWwindow* window = glfwCreateWindow(1280, 800, "Festivitly 3D Kinematic Simulator (UDP :5568)", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetMouseButtonCallback(window, mouse_btn_cb);
    glfwSetCursorPosCallback(window, cursor_pos_cb);
    glfwSetScrollCallback(window, scroll_cb);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 120");

    festivitly::sim::SimTelemetry telemetry;
    telemetry.bind_port(5568);

    bool manual_override = false;
    double last_time = glfwGetTime();

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        double now = glfwGetTime();
        float dt = static_cast<float>(now - last_time);
        last_time = now;

        telemetry.poll_and_step(dt, manual_override);

        int fb_w = 0, fb_h = 0;
        glfwGetFramebufferSize(window, &fb_w, &fb_h);
        glViewport(0, 0, fb_w, fb_h);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.07f, 0.08f, 0.11f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glMatrixMode(GL_PROJECTION);
        set_perspective(45.0f, fb_h > 0 ? static_cast<float>(fb_w) / fb_h : 1.0f, 0.1f, 50.0f);

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        glTranslatef(0.0f, 0.15f, -g_dist);
        glRotatef(g_pitch, 1.0f, 0.0f, 0.0f);
        glRotatef(g_yaw, 0.0f, 1.0f, 0.0f);

        render_scene(telemetry, now);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::SetNextWindowPos(ImVec2(16, 16), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(340, 420), ImGuiCond_FirstUseEver);
        ImGui::Begin("Festivitly Live Telemetry");
        ImGui::Text("UDP Port 5568: %s", telemetry.is_bound() ? "LISTENING" : "BIND FAILED");
        ImGui::Text("Packets RX: %llu | Frame ID: %u",
                    static_cast<unsigned long long>(telemetry.packets_rx()),
                    telemetry.last_frame_id());
        ImGui::Separator();

        ImVec4 swatch(
            telemetry.led_color_.r / 255.0f,
            telemetry.led_color_.g / 255.0f,
            telemetry.led_color_.b / 255.0f,
            1.0f
        );
        ImGui::ColorButton("##rgbw_swatch", swatch, 0, ImVec2(40, 24));
        ImGui::SameLine();
        ImGui::Text("RGBW: (%u, %u, %u, %u)",
                    telemetry.led_color_.r, telemetry.led_color_.g,
                    telemetry.led_color_.b, telemetry.led_color_.w);

        ImGui::Separator();
        ImGui::Checkbox("Manual Servo Override", &manual_override);
        if (manual_override) {
            ImGui::SliderFloat("Ch0 Head Pan", &telemetry.target_deg_[0], 0.0f, 180.0f);
            ImGui::SliderFloat("Ch1 Head Tilt", &telemetry.target_deg_[1], 0.0f, 180.0f);
            ImGui::SliderFloat("Ch2 Left Arm", &telemetry.target_deg_[2], 0.0f, 180.0f);
            ImGui::SliderFloat("Ch3 Right Arm", &telemetry.target_deg_[3], 0.0f, 180.0f);
            int rgbw[4] = {
                telemetry.led_color_.r, telemetry.led_color_.g,
                telemetry.led_color_.b, telemetry.led_color_.w
            };
            if (ImGui::SliderInt4("RGBW Fill", rgbw, 0, 255)) {
                telemetry.led_color_.r = static_cast<uint8_t>(rgbw[0]);
                telemetry.led_color_.g = static_cast<uint8_t>(rgbw[1]);
                telemetry.led_color_.b = static_cast<uint8_t>(rgbw[2]);
                telemetry.led_color_.w = static_cast<uint8_t>(rgbw[3]);
            }
        } else {
            ImGui::Text("Ch0 Head Pan:  %.1f deg", telemetry.current_deg_[0]);
            ImGui::Text("Ch1 Head Tilt: %.1f deg", telemetry.current_deg_[1]);
            ImGui::Text("Ch2 Left Arm:  %.1f deg", telemetry.current_deg_[2]);
            ImGui::Text("Ch3 Right Arm: %.1f deg", telemetry.current_deg_[3]);
        }
        ImGui::Separator();
        ImGui::TextDisabled("Drag mouse to orbit • Scroll to zoom");
        ImGui::End();

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
