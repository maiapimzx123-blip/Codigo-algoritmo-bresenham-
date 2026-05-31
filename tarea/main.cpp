

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <GLFW/glfw3.h>
#include <vector>
#include <cstdlib>   

#ifdef _WIN32
#pragma comment(lib, "opengl32.lib")   
#endif

struct Pixel {
    int   x, y;
    float r, g, b;
};

// Aqui guardamos TODOS los pixeles que se van a dibujar en pantalla.
static std::vector<Pixel> g_pixeles;

// -------------------------------------------------------------
//  ALGORITMO DE BRESENHAM PARA LINEAS
//  Funciona en cualquier direccion (los 8 octantes).
//  La idea: en vez de usar numeros decimales, decide pixel por
//  pixel usando solo sumas y restas (variable de error 'err').
// -------------------------------------------------------------
void bresenhamLinea(int x0, int y0, int x1, int y1,
                    float r, float g, float b)
{
    int dx = std::abs(x1 - x0);
    int dy = std::abs(y1 - y0);
    int sx = (x0 < x1) ? 1 : -1;   // direccion en x
    int sy = (y0 < y1) ? 1 : -1;   // direccion en y
    int err = dx - dy;

    while (true) {
        g_pixeles.push_back({ x0, y0, r, g, b });
        if (x0 == x1 && y0 == y1) break;   // llegamos al final
        int e2 = 2 * err;
        if (e2 > -dy) { err -= dy; x0 += sx; }
        if (e2 <  dx) { err += dx; y0 += sy; }
    }
}

// -------------------------------------------------------------
//  Dibuja los 8 puntos simetricos del circulo.
//  Calculando solo 1/8 del circulo y reflejandolo, ahorramos
//  muchisimo trabajo (esa es la gracia del algoritmo).
// -------------------------------------------------------------
static void puntosSimetricos(int xc, int yc, int x, int y,
                             float r, float g, float b)
{
    g_pixeles.push_back({ xc + x, yc + y, r, g, b });
    g_pixeles.push_back({ xc - x, yc + y, r, g, b });
    g_pixeles.push_back({ xc + x, yc - y, r, g, b });
    g_pixeles.push_back({ xc - x, yc - y, r, g, b });
    g_pixeles.push_back({ xc + y, yc + x, r, g, b });
    g_pixeles.push_back({ xc - y, yc + x, r, g, b });
    g_pixeles.push_back({ xc + y, yc - x, r, g, b });
    g_pixeles.push_back({ xc - y, yc - x, r, g, b });
}

// -------------------------------------------------------------
//  CIRCULO POR EL ALGORITMO DEL PUNTO MEDIO (Bresenham circular)
//  Igual que la linea: decide con sumas/restas (variable 'd')
//  si el siguiente pixel baja o no.
// -------------------------------------------------------------
void circuloPuntoMedio(int xc, int yc, int radio,
                       float r, float g, float b)
{
    int x = 0;
    int y = radio;
    int d = 1 - radio;
    puntosSimetricos(xc, yc, x, y, r, g, b);
    while (x < y) {
        x++;
        if (d < 0) {
            d += 2 * x + 1;
        } else {
            y--;
            d += 2 * (x - y) + 1;
        }
        puntosSimetricos(xc, yc, x, y, r, g, b);
    }
}

// -------------------------------------------------------------
//  RELLENO DEL CIRCULO
//  Usa la misma simetria, pero en vez de dibujar puntos
//  dibuja lineas horizontales (spans) entre los extremos.
// -------------------------------------------------------------
void circuloRelleno(int xc, int yc, int radio,
                    float r, float g, float b)
{
    int x = 0;
    int y = radio;
    int d = 1 - radio;

    // dibuja una linea horizontal de pixeles en la fila 'fila'
    auto span = [&](int xIzq, int xDer, int fila) {
        for (int i = xIzq; i <= xDer; i++)
            g_pixeles.push_back({ i, fila, r, g, b });
    };

    span(xc - y, xc + y, yc);   // linea central (diametro)
    while (x < y) {
        x++;
        if (d < 0) d += 2 * x + 1;
        else { y--; d += 2 * (x - y) + 1; }
        span(xc - x, xc + x, yc + y);
        span(xc - x, xc + x, yc - y);
        span(xc - y, xc + y, yc + x);
        span(xc - y, xc + y, yc - x);
    }
}

// =============================================================
//                          MAIN
// 
int main()
{
    // ---- 1) Iniciar GLFW y crear la ventana ----
    if (!glfwInit()) return -1;

    GLFWwindow* window = glfwCreateWindow(
        1000, 700, "Proyecto - Bresenham + ImGui",
        nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);   // sincronizacion vertical (vsync)

    // ---- 2) Iniciar Dear ImGui ----
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    // ---- 3) Variables que controla la interfaz ----
    float color[3]      = { 1.0f, 1.0f, 1.0f };   // color actual (blanco)

    int lineaP1[2]      = { 150, 150 };           // punto inicial de la linea
    int lineaP2[2]      = { 450, 400 };           // punto final de la linea

    int circuloCentro[2] = { 650, 350 };          // centro del circulo
    int circuloRadio     = 120;                   // radio del circulo
    bool rellenar        = false;                 // relleno si/no

    // ---- 4) Bucle principal ----
    while (!glfwWindowShouldClose(window))
    {
        glfwPollEvents();

        // --- Nuevo frame de ImGui ---
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // --- Panel de controles ---
        ImGui::Begin("Controles");

        ImGui::Text("Color de la figura:");
        ImGui::ColorEdit3("##color", color);
        if (ImGui::Button("Aplicar color a TODO lo dibujado")) {
            for (Pixel& p : g_pixeles) { p.r = color[0]; p.g = color[1]; p.b = color[2]; }
        }

        ImGui::Separator();
        ImGui::Text("LINEA (Bresenham)");
        ImGui::InputInt2("Punto 1 (x,y)", lineaP1);
        ImGui::InputInt2("Punto 2 (x,y)", lineaP2);
        if (ImGui::Button("Pintar Linea")) {
            bresenhamLinea(lineaP1[0], lineaP1[1],
                           lineaP2[0], lineaP2[1],
                           color[0], color[1], color[2]);
        }

        ImGui::Separator();
        ImGui::Text("CIRCULO (Punto medio)");
        ImGui::InputInt2("Centro (x,y)", circuloCentro);
        ImGui::InputInt("Radio", &circuloRadio);
        ImGui::Checkbox("Rellenar circulo", &rellenar);
        if (ImGui::Button("Pintar Circulo")) {
            if (circuloRadio > 0) {
                if (rellenar)
                    circuloRelleno(circuloCentro[0], circuloCentro[1],
                                   circuloRadio, color[0], color[1], color[2]);
                else
                    circuloPuntoMedio(circuloCentro[0], circuloCentro[1],
                                      circuloRadio, color[0], color[1], color[2]);
            }
        }

        ImGui::Separator();
        if (ImGui::Button("Limpiar pantalla")) {
            g_pixeles.clear();
        }
        ImGui::Text("Pixeles dibujados: %d", (int)g_pixeles.size());

        ImGui::End();

        // --- Render ---
        ImGui::Render();

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);

        glClearColor(0.10f, 0.10f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // Sistema de coordenadas en PIXELES, con el origen (0,0)
        // en la esquina superior izquierda.
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, w, h, 0, -1, 1);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        // Dibujamos nuestros pixeles uno por uno
        glPointSize(2.0f);
        glBegin(GL_POINTS);
        for (const Pixel& p : g_pixeles) {
            glColor3f(p.r, p.g, p.b);
            glVertex2i(p.x, p.y);
        }
        glEnd();

        // La interfaz se dibuja ENCIMA de todo
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    //  Limpieza
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
