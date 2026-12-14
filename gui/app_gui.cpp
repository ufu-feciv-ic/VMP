#include "modelos.h"
#include "rotinas_nbr8800.h"
#include "verificador.h"
#include "catalogo.h"
#include "catalogo_completo.h"
#include "calculadora_cargas.h"
#include "geometria.h"
#include "estudo_caso.h"

#include "raylib.h"
#include "rlImGui.h"
#include "imgui.h"

#include <vector>
#include <string>
#include <algorithm>
#include <cmath>
#include <clocale>
#include <cstdio>

// Na versão web (Emscripten) não há fontes do Windows: usa-se a Roboto-Medium (Apache 2.0, distribuída com o
// Dear ImGui), empacotada no sistema de arquivos virtual em /fonts. Ela não tem o "⁶", daí a unidade do Cw.
#ifdef __EMSCRIPTEN__
#include <emscripten/html5.h>
static const char* const FONTE_WEB = "/fonts/Roboto-Medium.ttf";
static const char* const UNIDADE_CM6 = "cm^6";

// Cliques rápidos na web. O rlImGui consulta o estado do botão uma vez por quadro (IsMouseButtonPressed);
// no navegador, um toque curto (touchpad) pode apertar e soltar entre dois quadros, e o clique se perde.
// Aqui os eventos de botão do navegador vão direto para a fila de entrada do ImGui, que distribui
// "apertou" e "soltou" em quadros sucessivos. O ImGui ignora eventos repetidos, então o envio por
// quadro do rlImGui continua valendo sem gerar clique duplo.
static int botao_imgui(unsigned short botao_dom) {
    switch (botao_dom) {
        case 0: return ImGuiMouseButton_Left;
        case 1: return ImGuiMouseButton_Middle;
        case 2: return ImGuiMouseButton_Right;
        default: return -1;
    }
}

static EM_BOOL ao_mouse_web(int tipo, const EmscriptenMouseEvent* ev, void*) {
    const int b = botao_imgui(ev->button);
    if (b < 0 || ImGui::GetCurrentContext() == nullptr) return EM_FALSE;
    ImGuiIO& io = ImGui::GetIO();
    if (tipo == EMSCRIPTEN_EVENT_MOUSEDOWN) {
        io.AddMousePosEvent((float)ev->targetX, (float)ev->targetY);
        io.AddMouseButtonEvent(b, true);
    } else if (tipo == EMSCRIPTEN_EVENT_MOUSEUP) {
        io.AddMouseButtonEvent(b, false);
    }
    return EM_FALSE; // não consome o evento: a raylib continua recebendo-o
}

static void registrar_mouse_web() {
    emscripten_set_mousedown_callback("#canvas", nullptr, EM_TRUE, ao_mouse_web);
    // Soltura na janela inteira, para não perder o "soltou" fora do canvas
    emscripten_set_mouseup_callback(EMSCRIPTEN_EVENT_TARGET_WINDOW, nullptr, EM_TRUE, ao_mouse_web);
}
#else
static const char* const UNIDADE_CM6 = "cm⁶";
#endif

// ============================================================================
// SISTEMA DE TIPOGRAFIA DE ALTA DEFINIÇÃO (SEGOE UI / VETORIAL)
// ============================================================================
void desenhar_texto_nitido(Font font, const char* texto, float x, float y, float tamanho, Color cor) {
    if (font.texture.id > 0) {
        float sz = (font.baseSize > 0) ? (float)font.baseSize : tamanho;
        DrawTextEx(font, texto, Vector2{ roundf(x), roundf(y) }, sz, 1.0f, cor);
    } else {
        DrawText(texto, (int)roundf(x), (int)roundf(y), (int)tamanho, cor);
    }
}

float medir_largura_texto(Font font, const char* texto, float tamanho) {
    if (font.texture.id > 0) {
        float sz = (font.baseSize > 0) ? (float)font.baseSize : tamanho;
        return MeasureTextEx(font, texto, sz, 1.0f).x;
    }
    return (float)MeasureText(texto, (int)tamanho);
}

void carregar_fontes_imgui() {
    ImGuiIO& io = ImGui::GetIO();

    ImFontConfig cfg;
    cfg.OversampleH = 3;
    cfg.OversampleV = 2;
    cfg.PixelSnapH = true;

    static const ImWchar glyph_ranges[] = {
        0x0020, 0x00FF,
        0x0100, 0x017F,
        0x0370, 0x03FF,
        0x2010, 0x205E,
        0x2070, 0x209F,
        0x2200, 0x22FF,
        0
    };

    const char* candidatos[] = {
#ifdef __EMSCRIPTEN__
        FONTE_WEB,
#endif
        "C:\\Windows\\Fonts\\segoeui.ttf",
        "C:\\Windows\\Fonts\\calibri.ttf",
        "C:\\Windows\\Fonts\\arial.ttf"
    };

    bool carregada = false;
    for (const char* caminho : candidatos) {
        if (FileExists(caminho)) {
            io.Fonts->AddFontFromFileTTF(caminho, 17.5f, &cfg, glyph_ranges);
            carregada = true;
            break;
        }
    }

    if (!carregada) {
        io.Fonts->AddFontDefault();
    }
}

// ============================================================================
// CONFIGURAÇÃO DOS TEMAS VISUAIS: ESCURO (DARK SLATE) & CLARO (CLEAN WHITE)
// ============================================================================
void aplicar_tema_ui(bool escuro) {
    ImGuiIO& io = ImGui::GetIO();
    io.FontGlobalScale = 1.0f;

    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding    = 8.0f;
    style.ChildRounding     = 6.0f;
    style.FrameRounding     = 5.0f;
    style.PopupRounding     = 6.0f;
    style.ScrollbarRounding = 6.0f;
    style.GrabRounding      = 5.0f;
    style.TabRounding       = 5.0f;

    style.WindowPadding     = ImVec2(14.0f, 12.0f);
    style.FramePadding      = ImVec2(8.0f, 5.0f);
    style.ItemSpacing       = ImVec2(10.0f, 7.0f);
    style.ItemInnerSpacing  = ImVec2(6.0f, 5.0f);
    style.IndentSpacing     = 18.0f;
    style.ScrollbarSize     = 12.0f;

    ImVec4* colors = style.Colors;
    if (escuro) {
        colors[ImGuiCol_Text]                  = ImVec4(0.95f, 0.96f, 0.98f, 1.00f);
        colors[ImGuiCol_TextDisabled]          = ImVec4(0.55f, 0.58f, 0.65f, 1.00f);
        colors[ImGuiCol_WindowBg]              = ImVec4(0.12f, 0.14f, 0.18f, 0.98f);
        colors[ImGuiCol_ChildBg]               = ImVec4(0.14f, 0.16f, 0.21f, 0.95f);
        colors[ImGuiCol_PopupBg]               = ImVec4(0.13f, 0.15f, 0.20f, 0.98f);
        colors[ImGuiCol_Border]                = ImVec4(0.24f, 0.28f, 0.36f, 0.70f);
        colors[ImGuiCol_BorderShadow]          = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        colors[ImGuiCol_FrameBg]               = ImVec4(0.18f, 0.21f, 0.28f, 1.00f);
        colors[ImGuiCol_FrameBgHovered]        = ImVec4(0.24f, 0.28f, 0.38f, 1.00f);
        colors[ImGuiCol_FrameBgActive]         = ImVec4(0.28f, 0.34f, 0.46f, 1.00f);

        colors[ImGuiCol_TitleBg]               = ImVec4(0.10f, 0.12f, 0.16f, 1.00f);
        colors[ImGuiCol_TitleBgActive]         = ImVec4(0.15f, 0.20f, 0.28f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed]      = ImVec4(0.10f, 0.12f, 0.16f, 0.75f);

        colors[ImGuiCol_MenuBarBg]             = ImVec4(0.14f, 0.16f, 0.22f, 1.00f);
        colors[ImGuiCol_ScrollbarBg]           = ImVec4(0.10f, 0.12f, 0.16f, 0.60f);
        colors[ImGuiCol_ScrollbarGrab]         = ImVec4(0.28f, 0.33f, 0.44f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.35f, 0.42f, 0.55f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.42f, 0.50f, 0.65f, 1.00f);

        colors[ImGuiCol_CheckMark]             = ImVec4(0.26f, 0.65f, 0.98f, 1.00f);
        colors[ImGuiCol_SliderGrab]            = ImVec4(0.26f, 0.65f, 0.98f, 1.00f);
        colors[ImGuiCol_SliderGrabActive]      = ImVec4(0.38f, 0.74f, 1.00f, 1.00f);

        colors[ImGuiCol_Button]                = ImVec4(0.20f, 0.32f, 0.48f, 0.85f);
        colors[ImGuiCol_ButtonHovered]         = ImVec4(0.26f, 0.42f, 0.64f, 1.00f);
        colors[ImGuiCol_ButtonActive]          = ImVec4(0.32f, 0.50f, 0.76f, 1.00f);

        colors[ImGuiCol_Header]                = ImVec4(0.20f, 0.28f, 0.40f, 0.75f);
        colors[ImGuiCol_HeaderHovered]         = ImVec4(0.26f, 0.38f, 0.54f, 0.85f);
        colors[ImGuiCol_HeaderActive]          = ImVec4(0.30f, 0.44f, 0.62f, 1.00f);

        colors[ImGuiCol_Separator]             = ImVec4(0.24f, 0.28f, 0.36f, 0.70f);
        colors[ImGuiCol_SeparatorHovered]      = ImVec4(0.32f, 0.42f, 0.58f, 0.85f);
        colors[ImGuiCol_SeparatorActive]       = ImVec4(0.38f, 0.50f, 0.70f, 1.00f);

        colors[ImGuiCol_ResizeGrip]            = ImVec4(0.26f, 0.65f, 0.98f, 0.30f);
        colors[ImGuiCol_ResizeGripHovered]     = ImVec4(0.26f, 0.65f, 0.98f, 0.67f);
        colors[ImGuiCol_ResizeGripActive]      = ImVec4(0.26f, 0.65f, 0.98f, 0.95f);

        colors[ImGuiCol_Tab]                   = ImVec4(0.16f, 0.20f, 0.28f, 0.90f);
        colors[ImGuiCol_TabHovered]            = ImVec4(0.26f, 0.40f, 0.60f, 1.00f);
        colors[ImGuiCol_TabSelected]           = ImVec4(0.22f, 0.36f, 0.54f, 1.00f);
        colors[ImGuiCol_TabDimmed]             = ImVec4(0.12f, 0.15f, 0.20f, 0.90f);
        colors[ImGuiCol_TabDimmedSelected]     = ImVec4(0.18f, 0.24f, 0.34f, 1.00f);

        colors[ImGuiCol_PlotLines]             = ImVec4(0.61f, 0.61f, 0.61f, 1.00f);
        colors[ImGuiCol_PlotHistogram]         = ImVec4(0.20f, 0.75f, 0.45f, 1.00f);
        colors[ImGuiCol_TableHeaderBg]         = ImVec4(0.16f, 0.20f, 0.27f, 1.00f);
        colors[ImGuiCol_TableBorderStrong]     = ImVec4(0.24f, 0.30f, 0.40f, 1.00f);
        colors[ImGuiCol_TableBorderLight]      = ImVec4(0.20f, 0.24f, 0.32f, 0.70f);
        colors[ImGuiCol_TableRowBg]            = ImVec4(0.13f, 0.15f, 0.20f, 0.70f);
        colors[ImGuiCol_TableRowBgAlt]         = ImVec4(0.15f, 0.18f, 0.24f, 0.70f);
    } else {
        colors[ImGuiCol_Text]                  = ImVec4(0.10f, 0.13f, 0.18f, 1.00f);
        colors[ImGuiCol_TextDisabled]          = ImVec4(0.48f, 0.52f, 0.60f, 1.00f);
        colors[ImGuiCol_WindowBg]              = ImVec4(0.97f, 0.98f, 0.99f, 0.98f);
        colors[ImGuiCol_ChildBg]               = ImVec4(0.93f, 0.95f, 0.97f, 0.95f);
        colors[ImGuiCol_PopupBg]               = ImVec4(0.99f, 0.99f, 1.00f, 0.98f);
        colors[ImGuiCol_Border]                = ImVec4(0.76f, 0.81f, 0.88f, 0.75f);
        colors[ImGuiCol_BorderShadow]          = ImVec4(0.00f, 0.00f, 0.00f, 0.00f);

        colors[ImGuiCol_FrameBg]               = ImVec4(0.88f, 0.91f, 0.95f, 1.00f);
        colors[ImGuiCol_FrameBgHovered]        = ImVec4(0.82f, 0.86f, 0.92f, 1.00f);
        colors[ImGuiCol_FrameBgActive]         = ImVec4(0.76f, 0.82f, 0.90f, 1.00f);

        colors[ImGuiCol_TitleBg]               = ImVec4(0.86f, 0.90f, 0.95f, 1.00f);
        colors[ImGuiCol_TitleBgActive]         = ImVec4(0.80f, 0.85f, 0.93f, 1.00f);
        colors[ImGuiCol_TitleBgCollapsed]      = ImVec4(0.90f, 0.92f, 0.96f, 0.75f);

        colors[ImGuiCol_MenuBarBg]             = ImVec4(0.90f, 0.93f, 0.97f, 1.00f);
        colors[ImGuiCol_ScrollbarBg]           = ImVec4(0.92f, 0.94f, 0.97f, 0.60f);
        colors[ImGuiCol_ScrollbarGrab]         = ImVec4(0.68f, 0.73f, 0.80f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabHovered]  = ImVec4(0.55f, 0.62f, 0.72f, 1.00f);
        colors[ImGuiCol_ScrollbarGrabActive]   = ImVec4(0.42f, 0.50f, 0.62f, 1.00f);

        colors[ImGuiCol_CheckMark]             = ImVec4(0.12f, 0.45f, 0.85f, 1.00f);
        colors[ImGuiCol_SliderGrab]            = ImVec4(0.16f, 0.48f, 0.88f, 1.00f);
        colors[ImGuiCol_SliderGrabActive]      = ImVec4(0.10f, 0.38f, 0.78f, 1.00f);

        colors[ImGuiCol_Button]                = ImVec4(0.24f, 0.46f, 0.75f, 0.85f);
        colors[ImGuiCol_ButtonHovered]         = ImVec4(0.18f, 0.40f, 0.68f, 1.00f);
        colors[ImGuiCol_ButtonActive]          = ImVec4(0.14f, 0.34f, 0.60f, 1.00f);

        colors[ImGuiCol_Header]                = ImVec4(0.82f, 0.88f, 0.96f, 0.80f);
        colors[ImGuiCol_HeaderHovered]         = ImVec4(0.74f, 0.82f, 0.92f, 0.90f);
        colors[ImGuiCol_HeaderActive]          = ImVec4(0.68f, 0.78f, 0.88f, 1.00f);

        colors[ImGuiCol_Separator]             = ImVec4(0.74f, 0.80f, 0.88f, 0.75f);
        colors[ImGuiCol_SeparatorHovered]      = ImVec4(0.55f, 0.65f, 0.78f, 0.85f);
        colors[ImGuiCol_SeparatorActive]       = ImVec4(0.40f, 0.52f, 0.68f, 1.00f);

        colors[ImGuiCol_ResizeGrip]            = ImVec4(0.15f, 0.45f, 0.85f, 0.30f);
        colors[ImGuiCol_ResizeGripHovered]     = ImVec4(0.15f, 0.45f, 0.85f, 0.67f);
        colors[ImGuiCol_ResizeGripActive]      = ImVec4(0.15f, 0.45f, 0.85f, 0.95f);

        colors[ImGuiCol_Tab]                   = ImVec4(0.85f, 0.89f, 0.95f, 0.90f);
        colors[ImGuiCol_TabHovered]            = ImVec4(0.76f, 0.83f, 0.92f, 1.00f);
        colors[ImGuiCol_TabSelected]           = ImVec4(0.68f, 0.78f, 0.90f, 1.00f);
        colors[ImGuiCol_TabDimmed]             = ImVec4(0.90f, 0.93f, 0.96f, 0.90f);
        colors[ImGuiCol_TabDimmedSelected]     = ImVec4(0.82f, 0.87f, 0.94f, 1.00f);

        colors[ImGuiCol_PlotLines]             = ImVec4(0.35f, 0.40f, 0.50f, 1.00f);
        colors[ImGuiCol_PlotHistogram]         = ImVec4(0.12f, 0.65f, 0.32f, 1.00f);
        colors[ImGuiCol_TableHeaderBg]         = ImVec4(0.86f, 0.90f, 0.96f, 1.00f);
        colors[ImGuiCol_TableBorderStrong]     = ImVec4(0.72f, 0.78f, 0.86f, 1.00f);
        colors[ImGuiCol_TableBorderLight]      = ImVec4(0.82f, 0.86f, 0.92f, 0.80f);
        colors[ImGuiCol_TableRowBg]            = ImVec4(0.98f, 0.99f, 1.00f, 1.00f);
        colors[ImGuiCol_TableRowBgAlt]         = ImVec4(0.93f, 0.95f, 0.98f, 1.00f);
    }
}

// ============================================================================
// UTILITÁRIOS DE TEXTO
// ============================================================================
// Formata com printf (respeita o separador decimal do locale ativo).
template <typename... Args>
static std::string fmt(const char* formato, Args... args) {
    char buf[512];
    std::snprintf(buf, sizeof(buf), formato, args...);
    return std::string(buf);
}

// Valor com unidade e casas decimais conforme a grandeza
static std::string valor_com_unidade(double v, const std::string& unidade) {
    if (unidade.empty()) return "—";
    const int casas = (unidade == "kN·m" || unidade == "kN") ? 2 : 1;
    return fmt("%.*f %s", casas, v, unidade.c_str());
}

// Nome sem espaços, para comparar "W 460 x 52,0" com "W460x52,0"
static std::string sem_espacos(const std::string& s) {
    std::string r;
    for (char c : s) if (c != ' ') r += c;
    return r;
}

// Índice do perfil de catálogo com o mesmo nome (ignorando espaços e o sufixo "(H)"); -1 se não houver
static int indice_perfil_catalogo(const std::string& nome) {
    const auto& lista = obter_catalogo_perfis_completo();
    const std::string alvo = sem_espacos(nome);
    for (int i = 0; i < (int)lista.size(); ++i) {
        std::string n = sem_espacos(lista[i].nome);
        const auto p = n.find('(');
        if (p != std::string::npos) n = n.substr(0, p);
        if (n == alvo) return i;
    }
    return -1;
}

// Índice da fôrma de catálogo idêntica à geometria atual da laje; -1 se foi alterada (personalizada)
static int indice_deck_catalogo(const Laje& laje) {
    const auto& lista = obter_catalogo_steel_deck();
    auto igual = [](double a, double b) { return std::fabs(a - b) < 0.05; };
    for (int i = 0; i < (int)lista.size(); ++i) {
        const auto& d = lista[i];
        if (igual(laje.hF_mm, d.hF_mm) && igual(laje.eF_mm, d.passo_eF_mm) && igual(laje.bF_mm, d.bF_medio_mm)
            && igual(laje.tf_deck_mm, d.espessura_mm) && igual(laje.tc_mm, d.h_total_mm - d.hF_mm)) {
            return i;
        }
    }
    return -1;
}

static std::string nome_deck(const InfoSteelDeckMetform& d) {
    return fmt("%s  (h = %.0f mm, t = %.2f mm)", d.chave, d.h_total_mm, d.espessura_mm);
}

// ============================================================================
// DESENHO 2D DA SEÇÃO MISTA (RAYLIB)
// ============================================================================
static void desenhar_tracejado(float x0, float x1, float y, float esp, Color cor) {
    for (float x = x0; x < x1; x += 14.0f) {
        DrawLineEx(Vector2{ x, y }, Vector2{ std::min(x + 8.0f, x1), y }, esp, cor);
    }
}

void desenhar_secao_viga_mista(
    const VigaMistaConfig& cfg,
    const RelatorioVigaMista& rel,
    float canvas_x,
    float canvas_topo_y,
    float canvas_base_y,
    float canvas_largura,
    Font font,
    bool tema_escuro,
    int modo  // 0 = seção; 1 = forças; 2 = deformações; 3 = tensões (diagrama ao lado do corte)
) {
    const auto& p = cfg.perfil;
    if (p.d <= 0.0 || p.bf <= 0.0) return;

    // Paleta do desenho: materiais em tons neutros (concreto cinza, aço cinza-azulado metálico,
    // fôrma em aço galvanizado claro); cores fortes só para resultados (LN, compressão/tração) e pinos
    Color corAco        = tema_escuro ? GetColor(0x4A5A6EFF) : GetColor(0x5B6B80FF);
    Color corBordaAco   = tema_escuro ? GetColor(0x9AABBFFF) : GetColor(0x1E293BFF);
    Color corConcreto   = tema_escuro ? GetColor(0x5A5F68C0) : GetColor(0xC9CCD1B0);
    Color corBordaConc  = tema_escuro ? GetColor(0xA3A8B2FF) : GetColor(0x6B7280FF);
    Color corFormaAco   = tema_escuro ? GetColor(0xC8D3DEFF) : GetColor(0x475569FF);
    Color corStud       = tema_escuro ? GetColor(0xF5A623FF) : GetColor(0xD97706FF);
    Color corStudCabeca = tema_escuro ? GetColor(0xD08010FF) : GetColor(0xB45309FF);
    // Linha neutra em tom neutro; o vermelho fica só para a compressão (hachura e diagramas)
    Color corLN         = tema_escuro ? GetColor(0xE2E8F0FF) : GetColor(0x0F172AFF);
    Color corCompressao = tema_escuro ? GetColor(0xF87171FF) : GetColor(0xDC2626FF);
    // Região comprimida no corte: hachura diagonal fina sobre um véu muito leve
    auto hachurar = [&](float x0, float y0, float w, float h) {
        if (w < 0.5f || h < 0.5f) return;
        const float x1 = x0 + w, y1 = y0 + h;
        DrawRectangleRec(Rectangle{ x0, y0, w, h }, Fade(corCompressao, tema_escuro ? 0.10f : 0.07f));
        const Color c = Fade(corCompressao, tema_escuro ? 0.70f : 0.60f);
        const float passo = 7.0f;
        // Retas x + y = s ("/"), recortadas analiticamente no retângulo
        for (float s = x0 + y0 + passo * 0.5f; s < x1 + y1; s += passo) {
            const float ya = std::min(y1, s - x0), yb = std::max(y0, s - x1);
            if (ya <= yb) continue;
            DrawLineEx(Vector2{ s - ya, ya }, Vector2{ s - yb, yb }, 1.0f, c);
        }
    };

    const float area_x0 = canvas_x + 12.0f;
    const float area_total_x1 = canvas_x + canvas_largura - 12.0f;
    const bool com_diagrama = (modo > 0);
    // Com diagrama, o corte ocupa a parte esquerda e o diagrama fica à direita, na mesma escala vertical
    const float area_x1 = com_diagrama ? area_x0 + (area_total_x1 - area_x0) * 0.38f : area_total_x1;
    const float centro_x = (area_x0 + area_x1) * 0.5f;

    // Topo: no modo diagrama sobra espaço para o rótulo de tensão do concreto e "compressão / tração"
    const float y_min_desenho = canvas_topo_y + 38.0f + ((modo > 0) ? 52.0f : 22.0f);
    const float y_max_desenho = canvas_base_y - 40.0f;
    float h_disp = std::max(120.0f, y_max_desenho - y_min_desenho);

    const bool eh_deck = (cfg.laje.tipo == LAJE_STEEL_DECK);
    const float hF_real = eh_deck ? (float)cfg.laje.hF_mm : 0.0f;
    const float tc_real = (float)cfg.laje.tc_mm;
    float H_fisica = (float)p.d + hF_real + tc_real;
    if (H_fisica <= 0.0f) H_fisica = 500.0f;

    const float max_w_livre = com_diagrama ? std::max(120.0f, (area_x1 - area_x0) - 40.0f)
                                           : std::max(160.0f, (area_x1 - area_x0) - 240.0f);

    float W_fisica = (float)rel.fase2.bef_mm;
    if (W_fisica <= 0.0f) W_fisica = 1500.0f;
    float W_visual_fisica = std::min(W_fisica, (float)p.d * 3.8f);
    if (W_visual_fisica < (float)p.bf * 2.4f) W_visual_fisica = std::min(W_fisica, (float)p.bf * 2.4f);
    if (com_diagrama) W_visual_fisica = std::min(W_fisica, (float)p.bf * 2.6f);

    float escala = std::min(h_disp / H_fisica, max_w_livre / W_visual_fisica);
    escala = std::clamp(escala, 0.12f, 0.60f);

    const float d  = (float)p.d * escala;
    const float bf = (float)p.bf * escala;
    const float tf = std::max(4.0f, (float)p.tf * escala);
    const float tw = std::max(3.0f, (float)p.tw * escala);
    const float tc = tc_real * escala;
    const float hF = hF_real * escala;

    const float largura_laje = W_visual_fisica * escala;
    const float x_esq_laje = centro_x - largura_laje / 2.0f;
    const float x_dir_laje = x_esq_laje + largura_laje;

    const float altura_desenho = d + hF + tc;
    const float y_topo_laje = y_min_desenho + (h_disp - altura_desenho) / 2.0f;
    const float y_crista_deck = y_topo_laje + tc;
    const float y_topo_aco = y_crista_deck + hF;
    const float y_base_aco = y_topo_aco + d;
    const float x_esq_mesa = centro_x - bf / 2.0f;
    const float h_alma = d - 2.0f * tf;

    // 1. Perfil I
    DrawRectangle((int)x_esq_mesa, (int)y_topo_aco, (int)bf, (int)tf, corAco);
    DrawRectangle((int)(centro_x - tw / 2.0f), (int)(y_topo_aco + tf), (int)tw, (int)h_alma, corAco);
    DrawRectangle((int)x_esq_mesa, (int)(y_base_aco - tf), (int)bf, (int)tf, corAco);
    DrawRectangleLines((int)x_esq_mesa, (int)y_topo_aco, (int)bf, (int)tf, corBordaAco);
    DrawRectangleLines((int)(centro_x - tw / 2.0f), (int)(y_topo_aco + tf), (int)tw, (int)h_alma, corBordaAco);
    DrawRectangleLines((int)x_esq_mesa, (int)(y_base_aco - tf), (int)bf, (int)tf, corBordaAco);

    // 2. Laje
    if (!eh_deck || hF <= 0.0f) {
        DrawRectangle((int)x_esq_laje, (int)y_topo_laje, (int)largura_laje, (int)tc, corConcreto);
        DrawRectangleLines((int)x_esq_laje, (int)y_topo_laje, (int)largura_laje, (int)tc, corBordaConc);
    } else if (!cfg.laje.nervura_paralela) {
        // Nervuras perpendiculares: o corte mostra a capa e, abaixo, a nervura (concreto desprezado no cálculo)
        DrawRectangle((int)x_esq_laje, (int)y_topo_laje, (int)largura_laje, (int)tc, corConcreto);
        DrawRectangle((int)x_esq_laje, (int)y_crista_deck, (int)largura_laje, (int)hF, Fade(corConcreto, 0.40f));
        DrawLineEx(Vector2{ x_esq_laje, y_topo_aco }, Vector2{ x_dir_laje, y_topo_aco }, 3.0f, corFormaAco);
        desenhar_tracejado(x_esq_laje, x_dir_laje, y_crista_deck, 1.2f, Fade(corFormaAco, 0.55f));
        DrawLineEx(Vector2{ x_esq_laje, y_topo_laje }, Vector2{ x_dir_laje, y_topo_laje }, 1.8f, corBordaConc);
        DrawLineEx(Vector2{ x_esq_laje, y_topo_laje }, Vector2{ x_esq_laje, y_topo_aco }, 1.8f, corBordaConc);
        DrawLineEx(Vector2{ x_dir_laje, y_topo_laje }, Vector2{ x_dir_laje, y_topo_aco }, 1.8f, corBordaConc);
    } else {
        // Nervuras paralelas: perfil trapezoidal da fôrma, com uma nervura centrada sobre a mesa
        float passo = (cfg.laje.eF_mm > 0.0) ? (float)cfg.laje.eF_mm * escala : bf * 1.30f;
        passo = std::max(passo, 35.0f);
        float bF = (cfg.laje.bF_mm > 0.0) ? (float)cfg.laje.bF_mm * escala : passo * 0.55f;
        bF = std::clamp(bF, 15.0f, passo * 0.80f);
        const float w_rampa = std::max(4.0f, std::min(hF * 0.45f, (passo - bF) * 0.40f));
        const float half_fundo = std::max(12.0f, bF - w_rampa) * 0.5f;

        auto y_chapa = [&](float x) -> float {
            float u = fmodf(x - centro_x + passo * 0.5f, passo);
            if (u < 0.0f) u += passo;
            const float abs_u = fabsf(u - passo * 0.5f);
            if (abs_u <= half_fundo) return y_topo_aco;
            if (abs_u <= half_fundo + w_rampa) return y_topo_aco - (abs_u - half_fundo) / w_rampa * hF;
            return y_crista_deck;
        };
        for (float x = x_esq_laje; x < x_dir_laje; x += 1.5f) {
            const float xn = std::min(x + 1.5f, x_dir_laje);
            const float y0 = y_chapa(x), y1 = y_chapa(xn);
            DrawTriangle(Vector2{ x, y_topo_laje }, Vector2{ x, y0 }, Vector2{ xn, y_topo_laje }, corConcreto);
            DrawTriangle(Vector2{ xn, y_topo_laje }, Vector2{ x, y0 }, Vector2{ xn, y1 }, corConcreto);
            DrawLineEx(Vector2{ x, y0 }, Vector2{ xn, y1 }, 2.5f, corFormaAco);
        }
        DrawLineEx(Vector2{ x_esq_laje, y_topo_laje }, Vector2{ x_dir_laje, y_topo_laje }, 1.8f, corBordaConc);
        DrawLineEx(Vector2{ x_esq_laje, y_topo_laje }, Vector2{ x_esq_laje, y_chapa(x_esq_laje) }, 1.8f, corBordaConc);
        DrawLineEx(Vector2{ x_dir_laje, y_topo_laje }, Vector2{ x_dir_laje, y_chapa(x_dir_laje) }, 1.8f, corBordaConc);
    }
    // 3. Regiões comprimidas e linhas neutras
    const auto& mom = rel.fase2.momento_misto;
    const float x_linha_esq = x_esq_laje - 14.0f;
    const float x_linha_dir = x_dir_laje + 14.0f;
    auto rotulo_linha = [&](const std::string& txt, float y) {
        if (com_diagrama) return;  // no modo diagrama os rótulos ficam à direita do diagrama
        desenhar_texto_nitido(font, txt.c_str(), x_linha_dir + 4.0f, y - 8.0f, 16.0f, corLN);
    };

    // Alma semicompacta: MRd por análise elástica, sem linha neutra plástica a desenhar
    if (!mom.secao_compacta) {
    } else if (mom.lnp_na_laje) {
        const float a = std::min(tc, (float)mom.a_linha_neutra_mm * escala);
        hachurar(x_esq_laje, y_topo_laje, largura_laje, a);
        DrawLineEx(Vector2{ x_linha_esq, y_topo_laje + a }, Vector2{ x_linha_dir, y_topo_laje + a }, 1.5f, corLN);
        rotulo_linha(fmt("a = %.1f mm", mom.a_linha_neutra_mm), y_topo_laje + a);
    } else {
        // Laje: bloco de altura a (interação parcial) ou capa inteira (LNP no perfil, interação completa)
        const bool parcial = (mom.a_linha_neutra_mm < cfg.laje.tc_mm - 0.05);
        const float a = std::min(tc, (float)mom.a_linha_neutra_mm * escala);
        hachurar(x_esq_laje, y_topo_laje, largura_laje, a);
        if (parcial) {
            DrawLineEx(Vector2{ x_linha_esq, y_topo_laje + a }, Vector2{ x_linha_dir, y_topo_laje + a }, 1.5f, corLN);
            rotulo_linha(fmt("a = %.1f mm", mom.a_linha_neutra_mm), y_topo_laje + a);
        }

        // Perfil: parte comprimida acima de yp
        const float yp_real = (float)mom.y_lnp_mm;
        float y_lnp;
        if (yp_real <= (float)p.tf) {
            const float r = yp_real / std::max(0.1f, (float)p.tf);
            y_lnp = y_topo_aco + r * tf;
            hachurar(x_esq_mesa, y_topo_aco, bf, std::max(1.0f, r * tf));
        } else {
            const float h_alma_real = (float)(p.d - 2.0 * p.tf);
            const float r = (h_alma_real > 0.1f) ? (yp_real - (float)p.tf) / h_alma_real : 0.0f;
            y_lnp = y_topo_aco + tf + r * h_alma;
            hachurar(x_esq_mesa, y_topo_aco, bf, tf);
            hachurar(centro_x - tw / 2.0f, y_topo_aco + tf, tw, r * h_alma);
        }
        DrawLineEx(Vector2{ x_linha_esq, y_lnp }, Vector2{ x_linha_dir, y_lnp }, 1.5f, corLN);
        rotulo_linha(fmt("yp = %.1f mm", mom.y_lnp_mm), y_lnp);
    }

    // 4. Conectores (pino com cabeça)
    const float h_stud = std::max(10.0f, (float)cfg.conector.h * escala);
    const float d_stud = std::max(4.0f, (float)cfg.conector.d * escala);
    const int n_pinos = std::max(1, cfg.conector.nt);
    float st = (float)rel.conectores.s_transv_min_mm * escala;
    if (st < d_stud * 1.5f && n_pinos > 1) st = d_stud * 1.5f;
    const float esp_transv = (n_pinos > 1) ? st : 0.0f;
    const float x_ini_pinos = centro_x - (n_pinos - 1) * esp_transv / 2.0f;
    const bool geom_ok = rel.conectores.geometria_transversal_atende;
    const Color cStud = geom_ok ? corStud : GetColor(0xEF4444FF);
    const Color cCabeca = geom_ok ? corStudCabeca : GetColor(0xDC2626FF);
    for (int i = 0; i < n_pinos; ++i) {
        const float px = x_ini_pinos + i * esp_transv;
        DrawRectangle((int)(px - d_stud / 2.0f), (int)(y_topo_aco - h_stud), (int)d_stud, (int)h_stud, cStud);
        const float d_cab = d_stud * 1.6f, h_cab = d_stud * 0.5f;
        DrawRectangle((int)(px - d_cab / 2.0f), (int)(y_topo_aco - h_stud - h_cab), (int)d_cab, (int)h_cab, cCabeca);
    }
    if (!geom_ok) {
        const char* msg = (!rel.conectores.largura_mesa_atende) ? "Mesa estreita para os pinos" : "Pinos não cabem na nervura";
        const float w = medir_largura_texto(font, msg, 16.0f);
        const float ym = y_base_aco + 34.0f;
        DrawRectangle((int)(centro_x - w / 2.0f - 6.0f), (int)ym, (int)w + 12, 20, GetColor(0xDC2626EE));
        desenhar_texto_nitido(font, msg, centro_x - w / 2.0f, ym + 2.0f, 16.0f, WHITE);
    }

    // 5. Rótulos da laje (acima) e do perfil (abaixo), restritos à área do desenho
    auto pilula = [&](const std::string& txt, float x_desejado, float y, Color fundo, Color texto, bool borda) {
        const float w = medir_largura_texto(font, txt.c_str(), 16.0f);
        float x = std::clamp(x_desejado, area_x0, std::max(area_x0, area_x1 - w - 14.0f));
        DrawRectangle((int)x, (int)y, (int)w + 14, 22, fundo);
        if (borda) DrawRectangleLines((int)x, (int)y, (int)w + 14, 22, GetColor(0xCBD5E1FF));
        desenhar_texto_nitido(font, txt.c_str(), x + 7.0f, y + 3.0f, 16.0f, texto);
    };
    const std::string txt_perfil = p.nome;
    const float w_perfil = medir_largura_texto(font, txt_perfil.c_str(), 16.0f);
    pilula(txt_perfil, centro_x - w_perfil / 2.0f - 7.0f, std::min(canvas_base_y - 30.0f, y_base_aco + 8.0f),
        tema_escuro ? Fade(BLACK, 0.70f) : GetColor(0x1E293BFF), WHITE, false);

    if (!com_diagrama) return;

    // 6. Diagramas ao lado do corte (mesma escala vertical; as linhas neutras ficam alinhadas)
    const Color corTexto = tema_escuro ? GetColor(0xD1D5DBFF) : GetColor(0x1F2937FF);
    const Color corGuia  = tema_escuro ? GetColor(0x475569FF) : GetColor(0xCBD5E1FF);
    const Color corComp  = corCompressao;                                           // compressão
    const Color corTrac  = tema_escuro ? GetColor(0x60A5FAFF) : GetColor(0x2563EBFF); // tração
    const Color corEscorr = tema_escuro ? GetColor(0xFBBF24FF) : GetColor(0xB45309FF);
    auto texto = [&](const std::string& t, float x, float y, Color c) {
        desenhar_texto_nitido(font, t.c_str(), x, y, 16.0f, c);
    };
    auto texto_dir = [&](const std::string& t, float x_fim, float y, Color c) {  // alinhado à direita
        texto(t, x_fim - medir_largura_texto(font, t.c_str(), 16.0f), y, c);
    };

    const float xd0 = x_dir_laje + 50.0f;
    const float xd1 = area_total_x1 - 130.0f;
    if (xd1 - xd0 < 120.0f) return;

    if (!mom.secao_compacta) {
        texto("Alma semicompacta: MRd por análise elástica.", xd0, (y_topo_laje + y_base_aco) * 0.5f - 18.0f, corTexto);
        texto("Os diagramas plásticos não se aplicam.", xd0, (y_topo_laje + y_base_aco) * 0.5f + 2.0f, corTexto);
        return;
    }

    // Profundidade real no perfil (a partir da face superior) -> pixel, com a mesma distorção do desenho
    auto y_aco = [&](double yr) -> float {
        const double tfr = std::max(0.1, p.tf), hr = std::max(0.1, p.d - 2.0 * p.tf);
        if (yr <= tfr) return y_topo_aco + (float)(yr / tfr) * tf;
        if (yr <= tfr + hr) return y_topo_aco + tf + (float)((yr - tfr) / hr) * h_alma;
        return y_base_aco - tf + (float)std::min(1.0, (yr - tfr - hr) / tfr) * tf;
    };

    const bool lnp_laje = mom.lnp_na_laje;
    const bool parcial = !lnp_laje && (mom.a_linha_neutra_mm < cfg.laje.tc_mm - 0.05);
    const float y_a = y_topo_laje + std::min(tc, (float)mom.a_linha_neutra_mm * escala);
    const float y_p = lnp_laje ? y_topo_aco : y_aco(mom.y_lnp_mm);

    // Linhas de referência: faces da laje e do perfil
    for (float yg : { y_topo_laje, y_crista_deck, y_topo_aco, y_base_aco }) {
        desenhar_tracejado(x_dir_laje + 6.0f, xd1, yg, 1.0f, Fade(corGuia, 0.6f));
    }
    // Rótulos das linhas neutras à direita, empilhados para não sobrepor
    float y_ultimo_rotulo = -1e9f;
    auto rotulo_ln = [&](const std::string& t, float y, Color c) {
        desenhar_tracejado(x_linha_dir, xd1 + 4.0f, y, 1.2f, Fade(c, 0.55f));
        float yt_txt = std::max(y - 8.0f, y_ultimo_rotulo + 18.0f);
        texto(t, xd1 + 10.0f, yt_txt, c);
        y_ultimo_rotulo = yt_txt;
    };
    auto rotulos_ln = [&](const char* sufixo_a, const char* sufixo_p) {
        if (lnp_laje || parcial) rotulo_ln(fmt("a = %.1f mm%s", mom.a_linha_neutra_mm, sufixo_a), y_a, corLN);
        if (!lnp_laje) rotulo_ln(fmt("yp = %.1f mm%s", mom.y_lnp_mm, sufixo_p), y_p, corLN);
    };
    auto nota = [&](const std::string& t) { texto(t, xd0, canvas_base_y - 26.0f, Fade(corTexto, 0.75f)); };

    if (modo == 1) {
        // ---------- FORÇAS RESULTANTES NA FACE DO CORTE ----------
        const float x_ax = xd0 + 150.0f;
        DrawLineEx(Vector2{ x_ax, y_topo_laje - 6.0f }, Vector2{ x_ax, y_base_aco + 6.0f }, 2.5f, corTexto);
        const double Ccd = mom.Ccd_kN, Cad = mom.C_aco_kN, Tad = mom.T_aco_kN;
        const double Fmax = std::max({ Ccd, Cad, Tad, 1e-6 });
        const float Lmax = std::max(40.0f, xd1 - x_ax - 6.0f);
        auto comp = [&](double F) { return std::max(16.0f, (float)(F / Fmax) * Lmax); };
        auto seta = [&](float xa, float xb, float y, Color c) {  // da cauda xa para a ponta xb
            const float dir = (xb >= xa) ? 1.0f : -1.0f;
            DrawLineEx(Vector2{ xa, y }, Vector2{ xb - dir * 10.0f, y }, 3.0f, c);
            const Vector2 v1{ xb, y }, v2{ xb - dir * 13.0f, y - 6.5f }, v3{ xb - dir * 13.0f, y + 6.5f };
            DrawTriangle(v1, v2, v3, c);
            DrawTriangle(v1, v3, v2, c);
        };
        const float y_Ccd = y_topo_laje + (y_a - y_topo_laje) * 0.5f;
        const float y_Cad = y_aco(mom.yc_mm);
        const float y_Tad = y_aco(p.d - mom.yt_mm);
        // Compressões empurram a face do corte; a tração puxa
        seta(x_ax + comp(Ccd), x_ax, y_Ccd, corComp);
        texto(fmt("Ccd = %.0f kN", Ccd), x_ax + comp(Ccd) + 8.0f, y_Ccd - 8.0f, corComp);
        if (Cad > 0.5) {
            seta(x_ax + comp(Cad), x_ax, y_Cad, corComp);
            texto(fmt("Cad = %.0f kN", Cad), x_ax + comp(Cad) + 8.0f, std::max(y_Cad - 8.0f, y_Ccd + 12.0f), corComp);
        }
        seta(x_ax, x_ax + comp(Tad), y_Tad, corTrac);
        texto(fmt("Tad = %.0f kN", Tad), x_ax + comp(Tad) + 8.0f, y_Tad - 8.0f, corTrac);
        // Pontos de aplicação no corte
        DrawCircleV(Vector2{ centro_x, y_Ccd }, 4.0f, corComp);
        if (Cad > 0.5) DrawCircleV(Vector2{ centro_x, y_Cad }, 4.0f, corComp);
        DrawCircleV(Vector2{ centro_x, y_Tad }, 4.0f, corTrac);

        // Braços de alavanca em relação a Tad
        const double hF_calc = cfg.laje.hF_mm;
        const double z_c = (cfg.laje.tc_mm - mom.a_linha_neutra_mm / 2.0) + hF_calc + p.d - mom.yt_mm;
        const double z_a = p.d - mom.yt_mm - mom.yc_mm;
        auto cota = [&](float x, float ya, float yb, const std::string& t) {
            DrawLineEx(Vector2{ x, ya }, Vector2{ x, yb }, 1.4f, corTexto);
            DrawLineEx(Vector2{ x - 5.0f, ya }, Vector2{ x + 5.0f, ya }, 1.4f, corTexto);
            DrawLineEx(Vector2{ x - 5.0f, yb }, Vector2{ x + 5.0f, yb }, 1.4f, corTexto);
            texto_dir(t, x - 7.0f, (ya + yb) * 0.5f - 8.0f, corTexto);
        };
        cota(x_ax - 18.0f, y_Ccd, y_Tad, fmt("%.0f mm", z_c));
        if (Cad > 0.5) cota(x_ax - 88.0f, y_Cad, y_Tad, fmt("%.0f mm", z_a));

        if (Cad > 0.5) {
            nota(fmt("MRd = Ccd · %.0f + Cad · %.0f = %.1f kN·m   (Ccd + Cad = Tad)", z_c, z_a, mom.MRd_VM_kNm));
        } else {
            nota(fmt("MRd = Tad · %.0f mm = %.1f kN·m   (perfil todo tracionado)", z_c, mom.MRd_VM_kNm));
        }
        return;
    }

    const float x_ax = (xd0 + xd1) * 0.5f;
    const float Wh = (xd1 - xd0) * 0.5f - 6.0f;
    DrawLineEx(Vector2{ x_ax, y_topo_laje - 6.0f }, Vector2{ x_ax, y_base_aco + 6.0f }, 1.5f, corTexto);
    texto_dir("compressão", x_ax - 6.0f, y_topo_laje - 46.0f, Fade(corComp, 0.8f));
    texto("tração", x_ax + 6.0f, y_topo_laje - 46.0f, Fade(corTrac, 0.8f));

    if (modo == 2) {
        // ---------- DEFORMAÇÕES (representação qualitativa, sem valores) ----------
        // Interação completa: uma única reta. Interação parcial: laje e perfil com a mesma curvatura,
        // cada um com sua linha neutra; o salto na interface é o escorregamento.
        const float yLNc = lnp_laje ? y_a : (parcial ? y_a : y_p);
        const float yLNs = lnp_laje ? y_a : y_p;
        const float dmax = std::max({ std::fabs(y_topo_laje - yLNc), std::fabs(y_topo_aco - yLNc),
                                      std::fabs(y_topo_aco - yLNs), std::fabs(y_base_aco - yLNs), 1.0f });
        const float k = Wh / dmax;
        // Preenchimento por polígonos (bordas lisas, sem os degraus das faixas de 1 px)
        auto tri = [&](Vector2 a, Vector2 b, Vector2 c, Color cor) {
            DrawTriangle(a, b, c, cor);
            DrawTriangle(a, c, b, cor);  // a ordem dos vértices define a face visível
        };
        auto quad = [&](float ya, float yb, float yLN, Color cor) {  // entre ya e yb, mesmo sinal
            const Vector2 p0{ x_ax, ya }, p1{ x_ax + (ya - yLN) * k, ya }, p2{ x_ax + (yb - yLN) * k, yb }, p3{ x_ax, yb };
            tri(p0, p1, p2, cor);
            tri(p0, p2, p3, cor);
        };
        // alfa_c / alfa_t: opacidade da parte comprimida / tracionada; linha_t: contorno da parte tracionada
        auto faixa = [&](float y0, float y1, float yLN, float alfa_c, float alfa_t, float linha_t) {
            const float ym = std::clamp(yLN, y0, y1);
            if (ym > y0) quad(y0, ym, yLN, Fade(corComp, alfa_c));
            if (y1 > ym) quad(ym, y1, yLN, Fade(corTrac, alfa_t));
            if (ym > y0) DrawLineEx(Vector2{ x_ax + (y0 - yLN) * k, y0 }, Vector2{ x_ax + (ym - yLN) * k, ym }, 2.0f, corTexto);
            if (y1 > ym) DrawLineEx(Vector2{ x_ax + (ym - yLN) * k, ym }, Vector2{ x_ax + (y1 - yLN) * k, y1 }, 2.0f,
                                    Fade(corTexto, linha_t));
        };
        // Concreto: a parte tracionada (fissurada, desprezada) fica discreta; nervuras mais ainda
        faixa(y_topo_laje, y_crista_deck, yLNc, 0.45f, 0.10f, 0.30f);
        if (y_topo_aco > y_crista_deck + 0.5f) faixa(y_crista_deck, y_topo_aco, yLNc, 0.20f, 0.05f, 0.20f);
        faixa(y_topo_aco, y_base_aco, yLNs, 0.45f, 0.40f, 1.0f);
        if (parcial) {
            const float xc = x_ax + (y_topo_aco - yLNc) * k;
            const float xs = x_ax + (y_topo_aco - yLNs) * k;
            DrawLineEx(Vector2{ std::min(xc, xs), y_topo_aco }, Vector2{ std::max(xc, xs), y_topo_aco }, 3.0f, corEscorr);
        }
        rotulos_ln("", "");
        return;
    }

    // ---------- TENSÕES (plastificação total) ----------
    const bool ed24 = (cfg.norma == NormaEdicao::NBR8800_2024);
    const double fyd = cfg.aco.fy_MPa / 1.10;
    const double sc = 0.85 * mom.eta_c * cfg.concreto.fck_MPa / 1.40;
    // Mesma escala de tensão para aço e concreto: a largura do bloco de concreto guarda a proporção
    // real σc / fyd (≈ 6 % no V1). Mínimo de 3 px só para continuar visível.
    const float Ws = Wh * 0.95f;
    const float Wc = std::max(3.0f, Ws * (float)(sc / std::max(1.0, fyd)));
    auto bloco = [&](float x0, float x1, float y0, float y1, Color c) {
        if (y1 - y0 < 0.5f) return;
        DrawRectangle((int)x0, (int)y0, (int)(x1 - x0), (int)std::max(1.0f, y1 - y0), Fade(c, 0.35f));
        DrawRectangleLinesEx(Rectangle{ x0, y0, x1 - x0, std::max(1.0f, y1 - y0) }, 1.5f, c);
    };
    bloco(x_ax - Wc, x_ax, y_topo_laje, y_a, corComp);
    texto_dir(fmt(ed24 ? "0,85·ηc·fcd = %.1f MPa" : "0,85·fcd = %.1f MPa", sc), x_ax - 6.0f, y_topo_laje - 22.0f, corComp);
    if (!lnp_laje) {
        bloco(x_ax - Ws, x_ax, y_topo_aco, y_p, corComp);
        texto(fmt("fyd = %.1f MPa", fyd), x_ax - Ws, y_p + 4.0f, corComp);
    }
    const float y_ini_trac = lnp_laje ? y_topo_aco : y_p;
    bloco(x_ax, x_ax + Ws, y_ini_trac, y_base_aco, corTrac);
    texto(fmt("fyd = %.1f MPa", fyd), x_ax + 8.0f, (y_ini_trac + y_base_aco) * 0.5f - 8.0f, corTrac);
    rotulos_ln("", "");
}

// ============================================================================
// PONTO DE ENTRADA DA INTERFACE GRÁFICA
// ============================================================================
int main() {
    const int screenWidth = 1480;
    const int screenHeight = 880;

    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(screenWidth, screenHeight, "VMP - Vigas mistas de aço e concreto (NBR 8800)");
    SetTargetFPS(60);

    rlImGuiSetLoadFontsCallback(carregar_fontes_imgui);
    rlImGuiSetup(true);
#ifdef __EMSCRIPTEN__
    registrar_mouse_web();
#endif

    // Vírgula decimal na exibição e na digitação (só a interface; o cálculo não lê texto).
    // O libc do Emscripten só tem o locale "C": na web os números saem com ponto decimal.
#ifndef __EMSCRIPTEN__
    if (!std::setlocale(LC_NUMERIC, "pt-BR") && !std::setlocale(LC_NUMERIC, "Portuguese_Brazil.1252")) {
        std::setlocale(LC_NUMERIC, "Portuguese");
    }
#endif
    ImGui::GetPlatformIO().Platform_LocaleDecimalPoint = (ImWchar)*std::localeconv()->decimal_point;

    bool tema_escuro = true;
    aplicar_tema_ui(tema_escuro);

    std::vector<int> codepointsRaylib;
    for (int i = 32; i <= 255; ++i) codepointsRaylib.push_back(i);
    for (int i = 0x0100; i <= 0x017F; ++i) codepointsRaylib.push_back(i);
    for (int i = 0x0391; i <= 0x03C9; ++i) codepointsRaylib.push_back(i);
    for (int c : { 0x2013, 0x2014, 0x2212, 0x2264, 0x2265 }) codepointsRaylib.push_back(c);

#ifdef __EMSCRIPTEN__
    const char* fontRaylibPath = FONTE_WEB;
#else
    const char* fontRaylibPath = "C:\\Windows\\Fonts\\seguisb.ttf";
#endif
    if (!FileExists(fontRaylibPath)) fontRaylibPath = "C:\\Windows\\Fonts\\segoeuib.ttf";
    if (!FileExists(fontRaylibPath)) fontRaylibPath = "C:\\Windows\\Fonts\\segoeui.ttf";

    Font fontRaylib = LoadFontEx(fontRaylibPath, 16, codepointsRaylib.data(), (int)codepointsRaylib.size());
    Font fontRaylibTitulo = LoadFontEx(fontRaylibPath, 18, codepointsRaylib.data(), (int)codepointsRaylib.size());

    VigaMistaConfig cfg;
    int norma_idx = 0;        // 0 = NBR 8800:2024, 1 = NBR 8800:2008
    int perfil_modo_idx = 0;  // 0 = catálogo, 1 = perfil soldado por dimensões
    int perfil_cat_idx = 0;
    int laje_idx = 0;         // 0 = maciça, 1 = com fôrma de aço
    int orient_deck_idx = 0;  // 0 = perpendicular, 1 = paralela
    int modo_cargas = 0;      // 0 = automático, 1 = manual (kN/m)
    cargas::EntradasCargas entradas_cargas;
    bool ecs_automatico = true;
    int agregado_idx = 1;     // 0 basalto/diabásio, 1 granito/gnaisse, 2 calcário, 3 arenito
    const double alphas_ag[] = { 1.2, 1.0, 0.9, 0.7 };
    nbr6120::AssistenteCargasConfig assist_cfg;
    int modo_desenho = 0;     // 0 seção, 1 forças, 2 deformações, 3 tensões

    // Carrega um estudo de caso do TCC (1 = V1 com fôrma, 2 = V2 maciça). As ações vêm prontas: modo manual.
    auto carregar_exemplo = [&](int qual) {
        cfg = (qual == 2) ? estudo_caso_v2::configuracao() : estudo_caso_v1::configuracao();
        if (qual == 3) {
            // V1 com perfil mais pesado: Cad maior que a resistência da mesa, LNP desce para a alma
            const int i89 = indice_perfil_catalogo("W 460 x 89,0");
            if (i89 >= 0) cfg.perfil = criar_perfil_do_catalogo(obter_catalogo_perfis_completo()[i89]);
        }
        norma_idx = 0;
        perfil_modo_idx = 0;
        perfil_cat_idx = std::max(0, indice_perfil_catalogo(cfg.perfil.nome));
        laje_idx = (cfg.laje.tipo == LAJE_STEEL_DECK) ? 1 : 0;
        orient_deck_idx = cfg.laje.nervura_paralela ? 1 : 0;
        modo_cargas = 1;
        ecs_automatico = true;
        agregado_idx = 1;
        for (int i = 0; i < 4; ++i) if (std::fabs(cfg.concreto.alpha_ag - alphas_ag[i]) < 1e-6) agregado_idx = i;
    };
    carregar_exemplo(1);

    while (!WindowShouldClose()) {
        const int cur_w = GetScreenWidth();
        const int cur_h = GetScreenHeight();

        cfg.norma = (norma_idx == 0) ? NormaEdicao::NBR8800_2024 : NormaEdicao::NBR8800_2008;
        cfg.laje.tipo = (laje_idx == 0) ? LAJE_MACICA : LAJE_STEEL_DECK;
        cfg.laje.nervura_paralela = (orient_deck_idx == 1);
        if (perfil_modo_idx == 1) calcular_propriedades_secao_i(cfg.perfil);
        if (ecs_automatico) {
            cfg.concreto.Ecs_MPa = (cfg.norma == NormaEdicao::NBR8800_2024)
                ? nbr8800::v2024::calcularEcsConcreto(cfg.concreto.fck_MPa, cfg.concreto.alpha_ag)
                : nbr8800::v2008::calcularEcsConcreto(cfg.concreto.fck_MPa, cfg.concreto.alpha_ag);
        }
        if (modo_cargas == 0) cargas::aplicar_cargas(cfg, cargas::calcular_cargas_viga(cfg, entradas_cargas));

        const RelatorioVigaMista rel = verificar_viga_mista(cfg);
        const auto& kc = rel.conectores;
        const auto& mom = rel.fase2.momento_misto;
        const bool ed2024 = (cfg.norma == NormaEdicao::NBR8800_2024);
        const bool eh_deck = (cfg.laje.tipo == LAJE_STEEL_DECK);
        const bool deck_perp = eh_deck && !cfg.laje.nervura_paralela;

        const float margem = 14.0f;
        const float margem_y = margem + 24.0f;
        const float painel_esq_w = std::min(600.0f, cur_w * 0.40f);
        const float painel_dir_x = painel_esq_w + margem * 2.0f;
        const float painel_dir_w = cur_w - painel_dir_x - margem;
        const float canvas_h = std::max(340.0f, cur_h * 0.45f);
        const float canvas_y = margem_y;
        const float tabela_y = canvas_y + canvas_h + margem;
        const float tabela_h = cur_h - tabela_y - margem;

        BeginDrawing();
        ClearBackground(tema_escuro ? GetColor(0x181B22FF) : GetColor(0xEDF1F7FF));

        // 1. ÁREA DE DESENHO (RAYLIB)
        const Color corCanvasBg = tema_escuro ? GetColor(0x1F242EFF) : GetColor(0xFFFFFFFF);
        DrawRectangle((int)painel_dir_x, (int)canvas_y, (int)painel_dir_w, (int)canvas_h, corCanvasBg);
        DrawRectangleLines((int)painel_dir_x, (int)canvas_y, (int)painel_dir_w, (int)canvas_h,
            tema_escuro ? GetColor(0x353E50FF) : GetColor(0xCBD5E1FF));
        DrawRectangle((int)painel_dir_x, (int)canvas_y, (int)painel_dir_w, 38, tema_escuro ? GetColor(0x141820FF) : GetColor(0xF1F5F9FF));
        desenhar_texto_nitido(fontRaylibTitulo, "Seção transversal", painel_dir_x + 16.0f, canvas_y + 9.0f, 18.0f,
            tema_escuro ? GetColor(0x60A5FAFF) : GetColor(0x1E40AFFF));
        const char* badge_norma = ed2024 ? "NBR 8800:2024" : "NBR 8800:2008";
        const float w_b_norma = medir_largura_texto(fontRaylib, badge_norma, 16.0f);
        const float x_badge = painel_dir_x + painel_dir_w - w_b_norma - 20.0f;
        DrawRectangle((int)x_badge - 6, (int)canvas_y + 8, (int)w_b_norma + 12, 22, tema_escuro ? GetColor(0x283244FF) : GetColor(0xE2E8F0FF));
        desenhar_texto_nitido(fontRaylib, badge_norma, x_badge, canvas_y + 11.0f, 16.0f, tema_escuro ? GetColor(0x93C5FDFF) : GetColor(0x1D4ED8FF));

        // Abas do desenho (raylib): seção, forças, deformações e tensões
        {
            const char* abas_desenho[] = { "Seção", "Forças", "Deformações", "Tensões" };
            const int modos_aba[] = { 0, 1, 2, 3 };
            float x_aba = painel_dir_x + 16.0f + medir_largura_texto(fontRaylibTitulo, "Seção transversal", 18.0f) + 28.0f;
            const bool mouse_livre = !ImGui::GetIO().WantCaptureMouse;
            for (int i = 0; i < 4; ++i) {
                const float w = medir_largura_texto(fontRaylib, abas_desenho[i], 16.0f) + 20.0f;
                const Rectangle r{ x_aba, canvas_y + 7.0f, w, 24.0f };
                const bool sobre = mouse_livre && CheckCollisionPointRec(GetMousePosition(), r);
                if (sobre && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) modo_desenho = modos_aba[i];
                const bool ativa = (modo_desenho == modos_aba[i]);
                if (ativa) DrawRectangleRec(r, tema_escuro ? GetColor(0x2F5FA8FF) : GetColor(0x2563EBFF));
                else if (sobre) DrawRectangleRec(r, tema_escuro ? GetColor(0x283244FF) : GetColor(0xE2E8F0FF));
                desenhar_texto_nitido(fontRaylib, abas_desenho[i], x_aba + 10.0f, canvas_y + 10.0f, 16.0f,
                    ativa ? WHITE : (tema_escuro ? GetColor(0xCBD5E1FF) : GetColor(0x334155FF)));
                x_aba += w + 6.0f;
            }
        }

        desenhar_secao_viga_mista(cfg, rel, painel_dir_x, canvas_y, canvas_y + canvas_h, painel_dir_w, fontRaylib, tema_escuro, modo_desenho);

        // 2. DEAR IMGUI
        rlImGuiBegin();

        const ImVec4 corOk    = tema_escuro ? ImVec4(0.20f, 0.85f, 0.35f, 1.0f) : ImVec4(0.08f, 0.58f, 0.20f, 1.0f);
        const ImVec4 corFalha = tema_escuro ? ImVec4(1.00f, 0.35f, 0.35f, 1.0f) : ImVec4(0.85f, 0.15f, 0.15f, 1.0f);
        const ImVec4 corAviso = tema_escuro ? ImVec4(1.00f, 0.80f, 0.25f, 1.0f) : ImVec4(0.75f, 0.45f, 0.00f, 1.0f);
        const ImVec4 corSecao = tema_escuro ? ImVec4(0.40f, 0.72f, 1.00f, 1.0f) : ImVec4(0.10f, 0.40f, 0.85f, 1.0f);
        auto titulo = [&](const char* t) { ImGui::Spacing(); ImGui::TextColored(corSecao, "%s", t); };
        auto aviso = [&](const std::string& t) { ImGui::PushStyleColor(ImGuiCol_Text, corFalha); ImGui::TextWrapped("%s", t.c_str()); ImGui::PopStyleColor(); };
        const float input_w = 140.0f;
        auto campo = [&](const char* rotulo, double* v, double passo, double passo_rapido, const char* formato) {
            ImGui::SetNextItemWidth(input_w);
            return ImGui::InputDouble(rotulo, v, passo, passo_rapido, formato);
        };

        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("Exibição")) {
                if (ImGui::MenuItem("Tema escuro", nullptr, tema_escuro) && !tema_escuro) { tema_escuro = true; aplicar_tema_ui(true); }
                if (ImGui::MenuItem("Tema claro", nullptr, !tema_escuro) && tema_escuro) { tema_escuro = false; aplicar_tema_ui(false); }
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Exemplos")) {
                if (ImGui::MenuItem("V1 (TCC): fôrma MF-75, W 460 x 52,0, L = 9 m")) carregar_exemplo(1);
                if (ImGui::MenuItem("V2 (TCC): laje maciça 120 mm, W 460 x 52,0, L = 9 m")) carregar_exemplo(2);
                ImGui::Separator();
                if (ImGui::MenuItem("V1 com W 460 x 89,0: LNP na alma do perfil")) carregar_exemplo(3);
                ImGui::EndMenu();
            }
            if (ImGui::BeginMenu("Norma")) {
                if (ImGui::MenuItem("ABNT NBR 8800:2024", nullptr, norma_idx == 0)) norma_idx = 0;
                if (ImGui::MenuItem("ABNT NBR 8800:2008", nullptr, norma_idx == 1)) norma_idx = 1;
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        // --------------------------------------------------------------------
        // PAINEL ESQUERDO: DADOS DE ENTRADA
        // --------------------------------------------------------------------
        ImGui::SetNextWindowPos(ImVec2(margem, margem_y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(painel_esq_w, cur_h - margem - margem_y), ImGuiCond_Always);
        ImGui::Begin("Dados de entrada", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

        if (ImGui::BeginTabBar("AbasEntrada")) {

            // ABA 1: PERFIL
            if (ImGui::BeginTabItem("Perfil")) {
                const char* modos_perfil[] = { "Catálogo (laminados W e soldados VS)", "Perfil soldado (dimensões)" };
                ImGui::Spacing();
                ImGui::SetNextItemWidth(-1.0f);
                if (ImGui::Combo("##ModoPerfil", &perfil_modo_idx, modos_perfil, 2) && perfil_modo_idx == 0) {
                    cfg.perfil = criar_perfil_do_catalogo(obter_catalogo_perfis_completo()[perfil_cat_idx]);
                }

                if (perfil_modo_idx == 0) {
                    const auto& lista = obter_catalogo_perfis_completo();
                    ImGui::SetNextItemWidth(-1.0f);
                    if (ImGui::BeginCombo("##Catalogo", cfg.perfil.nome.c_str(), ImGuiComboFlags_HeightLarge)) {
                        for (int n = 0; n < (int)lista.size(); n++) {
                            const std::string rotulo = std::string(lista[n].nome) + (lista[n].tipo == LAMINADO ? "" : "  (soldado)");
                            if (ImGui::Selectable(rotulo.c_str(), perfil_cat_idx == n)) {
                                perfil_cat_idx = n;
                                cfg.perfil = criar_perfil_do_catalogo(lista[n]);
                            }
                            if (perfil_cat_idx == n) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                } else {
                    bool mudou = false;
                    mudou |= campo("Altura d (mm)", &cfg.perfil.d, 5.0, 20.0, "%.1f");
                    mudou |= campo("Largura da mesa bf (mm)", &cfg.perfil.bf, 5.0, 20.0, "%.1f");
                    mudou |= campo("Espessura da mesa tf (mm)", &cfg.perfil.tf, 0.5, 2.0, "%.2f");
                    mudou |= campo("Espessura da alma tw (mm)", &cfg.perfil.tw, 0.5, 1.0, "%.2f");
                    if (mudou) {
                        // Zera as propriedades derivadas e recalcula antes de exibi-las
                        cfg.perfil.nome = "Perfil soldado";
                        cfg.perfil.tipo = SOLDADO;
                        cfg.perfil.massa_kg_m = 0.0;  // sem catálogo: peso estimado por Ag x 7850
                        cfg.perfil.r = 0.0; cfg.perfil.d1 = 0.0;
                        cfg.perfil.Ag = 0.0; cfg.perfil.Ix = 0.0; cfg.perfil.Iy = 0.0;
                        cfg.perfil.Wx = 0.0; cfg.perfil.Wy = 0.0; cfg.perfil.Zx = 0.0; cfg.perfil.Zy = 0.0;
                        cfg.perfil.rx = 0.0; cfg.perfil.ry = 0.0; cfg.perfil.rt = 0.0;
                        cfg.perfil.lbf = 0.0; cfg.perfil.lbw = 0.0;
                        cfg.perfil.It = 0.0; cfg.perfil.Cw = 0.0;
                        calcular_propriedades_secao_i(cfg.perfil);
                    }
                }
                // Propriedades geométricas, uma por linha, agrupadas por eixo
                const auto& pf = cfg.perfil;
                const double massa = (pf.massa_kg_m > 0.0) ? pf.massa_kg_m : pf.Ag * 7850e-6;
                const double h_alma = (pf.h > 0.0) ? pf.h : pf.d - 2.0 * pf.tf;
                // O catálogo não traz Wy/Zy: calculados pela geometria quando ausentes
                const double Wy = (pf.Wy > 0.0) ? pf.Wy : 2.0 * pf.Iy / std::max(1e-6, pf.bf);
                const double Zy = (pf.Zy > 0.0) ? pf.Zy : pf.bf * pf.bf * pf.tf / 2.0 + (pf.d - 2.0 * pf.tf) * pf.tw * pf.tw / 4.0;
                ImGui::Spacing();
                const ImGuiTableFlags flags_prop = ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_ScrollY;
                if (ImGui::BeginTable("PropPerfil", 3, flags_prop, ImVec2(0.0f, ImGui::GetContentRegionAvail().y))) {
                    ImGui::TableSetupColumn("Grandeza", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Valor", ImGuiTableColumnFlags_WidthFixed, 110.0f);
                    ImGui::TableSetupColumn("Unidade", ImGuiTableColumnFlags_WidthFixed, 60.0f);
                    auto grupo = [&](const char* nome) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::TextColored(corSecao, "%s", nome);
                    };
                    auto linha = [&](const char* nome, double valor, const char* formato, const char* unidade) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0); ImGui::Text("%s", nome);
                        ImGui::TableSetColumnIndex(1);
                        const std::string v = fmt(formato, valor);
                        ImGui::SetCursorPosX(ImGui::GetCursorPosX() + ImGui::GetColumnWidth() - ImGui::CalcTextSize(v.c_str()).x);
                        ImGui::Text("%s", v.c_str());
                        ImGui::TableSetColumnIndex(2); ImGui::TextDisabled("%s", unidade);
                    };
                    grupo("Dimensões");
                    linha("Altura d", pf.d, "%.1f", "mm");
                    linha("Largura da mesa bf", pf.bf, "%.1f", "mm");
                    linha("Espessura da mesa tf", pf.tf, "%.2f", "mm");
                    linha("Espessura da alma tw", pf.tw, "%.2f", "mm");
                    linha("Altura da alma h", h_alma, "%.1f", "mm");
                    linha("Área Ag", pf.Ag / 100.0, "%.2f", "cm²");
                    linha("Massa", massa, "%.1f", "kg/m");
                    grupo("Eixo x (maior inércia)");
                    linha("Momento de inércia Ix", pf.Ix / 1e4, "%.0f", "cm⁴");
                    linha("Módulo elástico Wx", pf.Wx / 1e3, "%.1f", "cm³");
                    linha("Módulo plástico Zx", pf.Zx / 1e3, "%.1f", "cm³");
                    linha("Raio de giração rx", pf.rx / 10.0, "%.2f", "cm");
                    grupo("Eixo y (menor inércia)");
                    linha("Momento de inércia Iy", pf.Iy / 1e4, "%.0f", "cm⁴");
                    linha("Módulo elástico Wy", Wy / 1e3, "%.1f", "cm³");
                    linha("Módulo plástico Zy", Zy / 1e3, "%.1f", "cm³");
                    linha("Raio de giração ry", pf.ry / 10.0, "%.2f", "cm");
                    grupo("Torção e esbeltez");
                    linha("Inércia à torção It", pf.It / 1e4, "%.1f", "cm⁴");
                    linha("Constante de empenamento Cw", pf.Cw / 1e6, "%.0f", UNIDADE_CM6);
                    linha("Esbeltez da mesa bf / 2tf", pf.bf / std::max(1e-6, 2.0 * pf.tf), "%.2f", "");
                    linha("Esbeltez da alma h / tw", h_alma / std::max(1e-6, pf.tw), "%.1f", "");
                    ImGui::EndTable();
                }
                ImGui::EndTabItem();
            }

            // ABA 2: MATERIAIS
            if (ImGui::BeginTabItem("Materiais")) {
                titulo("Aço do perfil");
                campo("Resistência ao escoamento fy (MPa)", &cfg.aco.fy_MPa, 10.0, 50.0, "%.0f");
                campo("Módulo de elasticidade E (MPa)", &cfg.aco.E_MPa, 5000.0, 10000.0, "%.0f");

                titulo("Concreto da laje");
                campo("Resistência característica fck (MPa)", &cfg.concreto.fck_MPa, 5.0, 10.0, "%.0f");
                const char* agregados[] = { "Basalto e diabásio (αE = 1,2)", "Granito e gnaisse (αE = 1,0)", "Calcário (αE = 0,9)", "Arenito (αE = 0,7)" };
                ImGui::SetNextItemWidth(input_w * 1.9f);
                if (ImGui::Combo("Agregado graúdo", &agregado_idx, agregados, 4)) cfg.concreto.alpha_ag = alphas_ag[agregado_idx];
                ImGui::Checkbox("Calcular Ecs pela norma", &ecs_automatico);
                if (ecs_automatico) {
                    ImGui::TextDisabled("Ecs = %.0f MPa (%s)", cfg.concreto.Ecs_MPa, ed2024 ? "0,85 · αE · 5600 · √fck" : "4760 · √fck");
                } else {
                    campo("Módulo secante Ecs (MPa)", &cfg.concreto.Ecs_MPa, 500.0, 1000.0, "%.0f");
                }
                ImGui::TextDisabled("ηc = %.3f", mom.eta_c);

                titulo("Conector (pino com cabeça)");
                campo("Resistência à ruptura fu (MPa)", &cfg.conector.fu, 10.0, 50.0, "%.0f");
                ImGui::EndTabItem();
            }

            // ABA 3: LAJE
            if (ImGui::BeginTabItem("Laje")) {
                const char* tipos_laje[] = { "Laje maciça", "Laje com fôrma de aço (steel deck)" };
                ImGui::Spacing();
                ImGui::SetNextItemWidth(-1.0f);
                if (ImGui::Combo("##TipoLaje", &laje_idx, tipos_laje, 2)) {
                    if (laje_idx == 1) {
                        for (const auto& item : obter_catalogo_steel_deck()) {
                            if (std::string(item.chave) == "MF-75|140|80") {
                                cfg.laje.hF_mm = item.hF_mm; cfg.laje.eF_mm = item.passo_eF_mm;
                                cfg.laje.bF_mm = item.bF_medio_mm; cfg.laje.tf_deck_mm = item.espessura_mm;
                                cfg.laje.tc_mm = item.h_total_mm - item.hF_mm;
                            }
                        }
                    } else {
                        cfg.laje.tc_mm += cfg.laje.hF_mm;  // mantém a espessura total
                        cfg.laje.hF_mm = 0.0;
                    }
                }

                if (laje_idx == 1) {
                    const auto& lista_decks = obter_catalogo_steel_deck();
                    const int idx_deck = indice_deck_catalogo(cfg.laje);
                    const std::string previa = (idx_deck >= 0) ? nome_deck(lista_decks[idx_deck]) : "Personalizada (valores editados)";
                    ImGui::SetNextItemWidth(-1.0f);
                    if (ImGui::BeginCombo("##Deck", previa.c_str(), ImGuiComboFlags_HeightLarge)) {
                        for (int n = 0; n < (int)lista_decks.size(); n++) {
                            if (ImGui::Selectable(nome_deck(lista_decks[n]).c_str(), idx_deck == n)) {
                                const auto& d = lista_decks[n];
                                cfg.laje.hF_mm = d.hF_mm;
                                cfg.laje.eF_mm = d.passo_eF_mm;
                                cfg.laje.bF_mm = d.bF_medio_mm;
                                cfg.laje.tf_deck_mm = d.espessura_mm;
                                cfg.laje.tc_mm = d.h_total_mm - d.hF_mm;
                            }
                            if (idx_deck == n) ImGui::SetItemDefaultFocus();
                        }
                        ImGui::EndCombo();
                    }
                    const char* orientacoes[] = { "Nervuras perpendiculares à viga", "Nervuras paralelas à viga" };
                    ImGui::SetNextItemWidth(-1.0f);
                    ImGui::Combo("##Orientacao", &orient_deck_idx, orientacoes, 2);

                    if (ImGui::CollapsingHeader("Editar geometria da fôrma")) {
                        campo("Altura das nervuras hF (mm)", &cfg.laje.hF_mm, 5.0, 10.0, "%.1f");
                        campo("Largura média da nervura bF (mm)", &cfg.laje.bF_mm, 5.0, 10.0, "%.1f");
                        campo("Passo das nervuras eF (mm)", &cfg.laje.eF_mm, 10.0, 50.0, "%.1f");
                        campo("Concreto acima da fôrma tc (mm)", &cfg.laje.tc_mm, 5.0, 10.0, "%.1f");
                    }
                    // Avisos sempre visíveis, mesmo com a seção recolhida
                    const char* ref = ed2024 ? "L.2.6.1" : "O.2.6.1";
                    if (!kc.forma_hF_atende) aviso(fmt("hF > 75 mm: fora do campo de aplicação da norma (%s-a).", ref));
                    if (!kc.forma_bF_atende) aviso(fmt("bF < 50 mm (%s-b).", ref));
                    if (!kc.forma_capa_atende) aviso(fmt("Concreto acima da fôrma < 50 mm (%s-e).", ref));
                } else {
                    campo("Espessura tc (mm)", &cfg.laje.tc_mm, 5.0, 10.0, "%.0f");
                }

                ImGui::EndTabItem();
            }

            // ABA 4: CONECTORES
            if (ImGui::BeginTabItem("Conectores")) {
                ImGui::Spacing();
                campo("Diâmetro d (mm)", &cfg.conector.d, 1.0, 3.0, "%.1f");
                campo("Altura h (mm)", &cfg.conector.h, 5.0, 10.0, "%.0f");

                ImGui::Spacing();
                ImGui::SetNextItemWidth(input_w);
                ImGui::InputInt(deck_perp ? "Pinos por nervura" : "Pinos por seção", &cfg.conector.nt);
                cfg.conector.nt = std::max(1, cfg.conector.nt);
                if (cfg.conector.nt > kc.nt_max_mesa) aviso(fmt("Não cabem %d pinos na mesa (máximo %d).", cfg.conector.nt, kc.nt_max_mesa));

                if (deck_perp) {
                    ImGui::SetNextItemWidth(input_w);
                    ImGui::InputInt("Um a cada k nervuras", &cfg.conector.k_nervuras);
                    cfg.conector.k_nervuras = std::max(1, cfg.conector.k_nervuras);
                    ImGui::TextDisabled("s = %.0f mm", kc.el_espacamento_mm);
                    if (kc.alerta_ancoragem_deck) {
                        ImGui::PushStyleColor(ImGuiCol_Text, corAviso);
                        ImGui::TextWrapped("s > 450 mm: ancorar a fôrma ao perfil a cada 450 mm (%s).", ed2024 ? "L.2.6.2-b" : "O.2.6.2-b");
                        ImGui::PopStyleColor();
                    }
                } else {
                    campo("Espaçamento s (mm)", &cfg.conector.espacamento_adotado_mm, 10.0, 50.0, "%.0f");
                }

                ImGui::Spacing();
                ImGui::Separator();
                ImGui::Text("QRd = %.2f kN por conector", kc.QRd_kN);
                ImGui::SameLine();
                ImGui::TextDisabled("(Rg = %.2f · Rp = %.2f; %s)", kc.Rg, kc.Rp,
                    (kc.QRd2_aco_kN <= kc.QRd1_concreto_kN) ? "governa o aço do pino" : "governa o concreto");
                ImGui::TextColored(kc.grau_interacao_atende ? corOk : corFalha, "η = %.0f %% (mínimo %.0f %%)  ·  %d conectores no vão",
                    kc.grau_interacao_eta * 100.0, kc.grau_interacao_minimo * 100.0, kc.n_total_adotado);
                if (!kc.grau_interacao_atende) {
                    aviso(fmt("Use ao menos %d conectores por meio vão (%s).", kc.n_semi_vao_minimo,
                        deck_perp ? "diminua k ou aumente os pinos por nervura" : "diminua s ou aumente os pinos por seção"));
                }
                ImGui::EndTabItem();
            }

            // ABA 5: VÃO E CARGAS
            if (ImGui::BeginTabItem("Vão e cargas")) {
                ImGui::Spacing();
                campo("Vão L (mm)", &cfg.geometria.L_vao_mm, 500.0, 1000.0, "%.0f");
                campo("Distância à viga vizinha, esq. (mm)", &cfg.geometria.dist_esq_mm, 100.0, 500.0, "%.0f");
                campo("Distância à viga vizinha, dir. (mm)", &cfg.geometria.dist_dir_mm, 100.0, 500.0, "%.0f");
                ImGui::Checkbox("Construção escorada", &cfg.geometria.escorada);
                if (cfg.geometria.escorada) {
                    ImGui::TextDisabled("Escorada: sem verificação do perfil isolado nem da tensão em serviço (%s).",
                        ed2024 ? "L.2.3.2" : "O.2.3.2");
                } else if (faseConstrucaoContidaPelaForma(cfg)) {
                    ImGui::TextDisabled("Lb: perfil contido pela fôrma na concretagem (L.2.3.2-a).");
                } else {
                    campo("Comprimento destravado Lb (mm)", &cfg.geometria.Lb_mm, 250.0, 500.0, "%.0f");
                }

                titulo("Ações");
                const char* modos_cargas[] = { "Automáticas (g2 e q2 por área de piso)", "Manuais (g1, q1, g2 e q2 em kN/m)" };
                ImGui::SetNextItemWidth(-1.0f);
                ImGui::Combo("##ModoCargas", &modo_cargas, modos_cargas, 2);

                if (modo_cargas == 0) {
                    campo("g2 após a cura (kN/m²)", &entradas_cargas.g2_kN_m2, 0.05, 0.25, "%.2f");
                    campo("g2 de parede sobre a viga (kN/m)", &entradas_cargas.g2_linear_kN_m, 0.5, 1.0, "%.2f");
                    campo("q2 de uso (kN/m²)", &entradas_cargas.q2_kN_m2, 0.25, 0.5, "%.2f");
                    const char* categorias[] = {
                        "Residencial (ψ1 = 0,4; ψ2 = 0,3)",
                        "Comercial, escritórios, público (ψ1 = 0,6; ψ2 = 0,4)",
                        "Bibliotecas, arquivos, depósitos, garagens (ψ1 = 0,7; ψ2 = 0,6)"
                    };
                    const char codigos[] = { 'R', 'C', 'A' };
                    int cat_idx = (entradas_cargas.categoria_psi == 'R') ? 0 : (entradas_cargas.categoria_psi == 'A') ? 2 : 1;
                    ImGui::SetNextItemWidth(-1.0f);
                    if (ImGui::Combo("##CategoriaPsi", &cat_idx, categorias, 3)) entradas_cargas.categoria_psi = codigos[cat_idx];

                    const auto r = cargas::calcular_cargas_viga(cfg, entradas_cargas);
                    cargas::aplicar_cargas(cfg, r);
                    ImGui::TextDisabled("Na viga: g1 = %.2f · q1 = %.2f · g2 = %.2f · q2 = %.2f kN/m", r.g1_kN_m, r.q1_kN_m, r.g2_kN_m, r.q2_kN_m);

                    if (ImGui::CollapsingHeader("Compor g2 e q2 pela NBR 6120")) {
                        auto combo_tabela = [](const char* id, int* idx, const std::vector<const char*>& nomes) {
                            ImGui::SetNextItemWidth(-1.0f);
                            ImGui::Combo(id, idx, nomes.data(), (int)nomes.size());
                        };
                        auto nomes_de = [](const auto& tabela) {
                            std::vector<const char*> v;
                            for (const auto& item : tabela) v.push_back(item.descricao);
                            return v;
                        };
                        static const auto nomes_ocups = nomes_de(nbr6120::obter_tabela_ocupacoes());
                        static const auto nomes_divs = nomes_de(nbr6120::obter_tabela_divisorias());
                        static const auto nomes_revs = nomes_de(nbr6120::obter_tabela_revestimentos());
                        static const auto nomes_forros = nomes_de(nbr6120::obter_tabela_forros());
                        static const auto nomes_insts = nomes_de(nbr6120::obter_tabela_instalacoes());
                        static const auto nomes_paredes = nomes_de(nbr6120::obter_tabela_paredes());

                        ImGui::TextDisabled("Uso, divisórias, revestimento, forro, instalações e parede");
                        combo_tabela("##Ocupacao", &assist_cfg.idx_ocupacao, nomes_ocups);
                        if (assist_cfg.idx_ocupacao == (int)nomes_ocups.size() - 1) {
                            campo("Carga de uso (kN/m²)", &assist_cfg.q_custom_kN_m2, 0.5, 1.0, "%.2f");
                        }
                        combo_tabela("##Divisoria", &assist_cfg.idx_divisoria, nomes_divs);
                        combo_tabela("##Revestimento", &assist_cfg.idx_revestimento, nomes_revs);
                        combo_tabela("##Forro", &assist_cfg.idx_forro, nomes_forros);
                        combo_tabela("##Instalacao", &assist_cfg.idx_instalacao, nomes_insts);
                        combo_tabela("##Parede", &assist_cfg.idx_parede, nomes_paredes);
                        if (assist_cfg.idx_parede > 0) campo("Altura da parede (m)", &assist_cfg.altura_parede_m, 0.1, 0.5, "%.2f");

                        const auto comp = nbr6120::compor_g2_q2_nbr6120(assist_cfg);
                        if (ImGui::Button(fmt("Usar g2 = %.2f, parede = %.2f, q2 = %.2f", comp.g2_kN_m2, comp.g2_linear_kN_m, comp.q2_kN_m2).c_str())) {
                            entradas_cargas.g2_kN_m2 = comp.g2_kN_m2;
                            entradas_cargas.g2_linear_kN_m = comp.g2_linear_kN_m;
                            entradas_cargas.q2_kN_m2 = comp.q2_kN_m2;
                            entradas_cargas.categoria_psi = comp.categoria_psi;
                        }
                    }
                    if (ImGui::CollapsingHeader("Fase de construção e composição de g1")) {
                        campo("Sobrecarga de construção (kN/m²)", &entradas_cargas.q_construcao_kN_m2, 0.25, 0.5, "%.2f");
                        campo("Peso específico do concreto (kN/m³)", &entradas_cargas.gama_concreto_kN_m3, 0.5, 1.0, "%.1f");
                        ImGui::TextDisabled("Largura de influência %.2f m", r.binf_m);
                        ImGui::TextDisabled("Concreto %.2f + fôrma %.2f + perfil %.2f = g1 %.2f kN/m",
                            r.g_concreto_kN_m, eh_deck ? r.g_forma_kN_m : 0.0, r.g_perfil_kN_m, r.g1_kN_m);
                    }
                } else {
                    ImGui::TextDisabled("Ao voltar para automáticas, as cargas são recalculadas.");
                    campo("g1 na construção (kN/m)", &cfg.acoes.g1_kN_m, 0.5, 1.0, "%.3f");
                    campo("q1 na construção (kN/m)", &cfg.acoes.q1_kN_m, 0.5, 1.0, "%.3f");
                    campo("g2 após a cura (kN/m)", &cfg.acoes.g2_kN_m, 0.5, 1.0, "%.3f");
                    campo("q2 de uso (kN/m)", &cfg.acoes.q2_kN_m, 0.5, 1.0, "%.3f");
                    campo("ψ1", &cfg.acoes.psi1, 0.05, 0.1, "%.2f");
                    campo("ψ2", &cfg.acoes.psi2, 0.05, 0.1, "%.2f");
                }

                if (ImGui::CollapsingHeader("Coeficientes de ponderação")) {
                    if (modo_cargas == 0) {
                        ImGui::TextDisabled("γg de g1: %.3f na construção, %.3f na combinação normal", cfg.acoes.gamma_g1, cfg.acoes.gamma_g1_fase2);
                    } else {
                        campo("γg de g1 na construção", &cfg.acoes.gamma_g1, 0.05, 0.1, "%.3f");
                        campo("γg de g1 na combinação normal", &cfg.acoes.gamma_g1_fase2, 0.05, 0.1, "%.3f");
                    }
                    campo("γq da sobrecarga de construção", &cfg.acoes.gamma_q1, 0.05, 0.1, "%.3f");
                    campo("γg de g2", &cfg.acoes.gamma_g2, 0.05, 0.1, "%.3f");
                    campo("γq de q2", &cfg.acoes.gamma_q2, 0.05, 0.1, "%.3f");
                }

                if (ImGui::CollapsingHeader("Flechas")) {
                    campo("Limite de δmáx: L /", &cfg.acoes.denominador_limite_flecha, 10.0, 50.0, "%.0f");
                    campo("Contraflecha (mm)", &cfg.acoes.contraflecha_mm, 1.0, 5.0, "%.0f");
                    ImGui::SameLine();
                    ImGui::TextDisabled("sugerida %.0f mm", rel.flechas.contraflecha_sugerida_mm);
                    ImGui::Checkbox("Alvenaria solidarizada à viga (δ2 + δ3 ≤ 15 mm)", &cfg.acoes.alvenaria_solidarizada);
                    const char* combos[] = { "Quase permanente", "Frequente", "Rara" };
                    int combo_max = static_cast<int>(cfg.acoes.combinacao_flecha_max);
                    int combo_dano = static_cast<int>(cfg.acoes.combinacao_flecha_dano);
                    ImGui::SetNextItemWidth(input_w * 1.4f);
                    if (ImGui::Combo("Combinação de δmáx", &combo_max, combos, 3)) cfg.acoes.combinacao_flecha_max = static_cast<CombinacaoServico>(combo_max);
                    ImGui::SetNextItemWidth(input_w * 1.4f);
                    if (ImGui::Combo("Combinação de δ2 + δ3", &combo_dano, combos, 3)) cfg.acoes.combinacao_flecha_dano = static_cast<CombinacaoServico>(combo_dano);
                }
                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }
        ImGui::End();

        // --------------------------------------------------------------------
        // PAINEL INFERIOR DIREITO: RESULTADOS
        // --------------------------------------------------------------------
        ImGui::SetNextWindowPos(ImVec2(painel_dir_x, tabela_y), ImGuiCond_Always);
        ImGui::SetNextWindowSize(ImVec2(painel_dir_w, tabela_h), ImGuiCond_Always);
        ImGui::Begin("Resultados", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove);

        if (ImGui::BeginTable("Resumo", 4)) {
            ImGui::TableNextRow();
            ImGui::TableSetColumnIndex(0);
            ImGui::TextDisabled("Situação");
            ImGui::TextColored(rel.aprovado_global ? corOk : corFalha, rel.aprovado_global ? "ATENDE" : "NÃO ATENDE");
            ImGui::TableSetColumnIndex(1);
            ImGui::TextDisabled("Momento");
            ImGui::TextColored(rel.fase2.aprovado_flexao ? corSecao : corFalha, "%.1f / %.1f kN·m", rel.fase2.MSd2_kNm, mom.MRd_VM_kNm);
            ImGui::TableSetColumnIndex(2);
            ImGui::TextDisabled("Conexão");
            ImGui::TextColored(kc.grau_interacao_atende ? corOk : corFalha, "η = %.0f %% (%d pinos)", kc.grau_interacao_eta * 100.0, kc.n_total_adotado);
            ImGui::TableSetColumnIndex(3);
            ImGui::TextDisabled("Flecha");
            const double razao_L = (rel.flechas.flecha_total_mm > 0.05) ? (cfg.geometria.L_vao_mm / rel.flechas.flecha_total_mm) : 9999.0;
            ImGui::TextColored(rel.flechas.aprovado_flecha ? corOk : corFalha, "%.1f mm (L/%.0f)", rel.flechas.flecha_total_mm, razao_L);
            ImGui::EndTable();
        }

        if (ImGui::BeginTabBar("AbasResultados")) {
            if (ImGui::BeginTabItem("Verificações")) {
                const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;
                if (ImGui::BeginTable("TabelaVerificacoes", 4, flags)) {
                    ImGui::TableSetupScrollFreeze(0, 1);
                    ImGui::TableSetupColumn("Verificação", ImGuiTableColumnFlags_WidthStretch);
                    ImGui::TableSetupColumn("Valor", ImGuiTableColumnFlags_WidthFixed, 115.0f);
                    ImGui::TableSetupColumn("Limite", ImGuiTableColumnFlags_WidthFixed, 125.0f);
                    ImGui::TableSetupColumn("Utilização", ImGuiTableColumnFlags_WidthFixed, 115.0f);
                    ImGui::TableHeadersRow();

                    for (const auto& item : rel.itens) {
                        ImGui::TableNextRow();
                        ImGui::TableSetColumnIndex(0);
                        ImGui::AlignTextToFramePadding();
                        if (item.aprovado) ImGui::Text("%s", item.item.c_str());
                        else ImGui::TextColored(corFalha, "%s", item.item.c_str());
                        if (!item.descricao.empty()) ImGui::SetItemTooltip("%s", item.descricao.c_str());

                        ImGui::TableSetColumnIndex(1);
                        ImGui::AlignTextToFramePadding();
                        ImGui::Text("%s", valor_com_unidade(item.solicitante, item.unidade).c_str());
                        ImGui::TableSetColumnIndex(2);
                        ImGui::AlignTextToFramePadding();
                        if (item.unidade.empty()) ImGui::Text("—");
                        else ImGui::Text("%s %s", item.limite_minimo ? "≥" : "≤", valor_com_unidade(item.resistente, item.unidade).c_str());

                        // A cor da barra já diz se atende (vermelho = não atende)
                        ImGui::TableSetColumnIndex(3);
                        const float prog = (float)item.taxa_utilizacao;
                        ImVec4 corBarra = (prog <= 0.75f) ? corOk : ((prog <= 1.00f) ? corAviso : corFalha);
                        if (!item.aprovado) corBarra = corFalha;
                        ImGui::PushStyleColor(ImGuiCol_PlotHistogram, corBarra);
                        ImGui::ProgressBar(std::min(prog, 1.0f), ImVec2(-1.0f, ImGui::GetFrameHeight()),
                            (prog > 9.99f) ? "> 999 %" : fmt("%.0f %%", prog * 100.0f).c_str());
                        ImGui::PopStyleColor();
                    }
                    ImGui::EndTable();
                }
                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Detalhes")) {
                ImGui::BeginChild("Detalhes");
                titulo("Seção mista");
                if (!mom.secao_compacta) {
                    ImGui::BulletText("Alma semicompacta (h/tw = %.1f > %.1f): MRd por análise elástica", mom.lbw, mom.lbw_p);
                } else if (mom.lnp_na_laje) {
                    ImGui::BulletText("LNP na laje: a = %.1f mm", mom.a_linha_neutra_mm);
                } else if (mom.a_linha_neutra_mm < cfg.laje.tc_mm - 0.05) {
                    ImGui::BulletText("Interação parcial: laje comprimida até a = %.1f mm; LNP no perfil a yp = %.1f mm do topo",
                        mom.a_linha_neutra_mm, mom.y_lnp_mm);
                } else {
                    ImGui::BulletText("LNP no perfil a yp = %.1f mm do topo; laje toda comprimida", mom.y_lnp_mm);
                }
                ImGui::BulletText("bef = %.0f mm  ·  MRd = %.1f kN·m", rel.fase2.bef_mm, mom.MRd_VM_kNm);
                if (mom.secao_compacta) {
                    // Equilíbrio da seção plastificada: Ccd (laje) + Cad (perfil comprimido) = Tad (perfil tracionado)
                    ImGui::BulletText("Ccd = %.0f kN (laje)  ·  Cad = %.0f kN (perfil comprimido)  ·  Tad = %.0f kN (perfil tracionado)",
                        mom.Ccd_kN, mom.C_aco_kN, mom.T_aco_kN);
                    ImGui::TextDisabled("    Ccd + Cad = Tad");
                }
                titulo("Conectores");
                ImGui::BulletText("QRd = %.2f kN por conector  ·  Fhd = %.0f kN", kc.QRd_kN, kc.Fhd_kN);
                ImGui::BulletText("Por meio vão: %d adotados, %d para interação completa, %d no mínimo",
                    kc.n_semi_vao_adotado, kc.n_semi_vao_calculado, kc.n_semi_vao_minimo);

                // Grandezas intermediárias dos estados-limites de serviço, com duas casas (as mesmas do vmp_tabelas)
                const auto& fl = rel.flechas;
                titulo("Serviço");
                ImGui::BulletText("Ec = %.0f MPa  ·  αE = %.3f (curta)  ·  3αE = %.3f (longa)  ·  √η = %.4f",
                    cfg.concreto.Ecs_MPa, fl.alpha_E_curta, fl.alpha_E_longa, fl.fator_interacao);
                ImGui::BulletText("Itr = %.0f cm⁴  ·  Itr,∞ = %.0f cm⁴", fl.Itr_cd_cm4, fl.Itr_ld_cm4);
                ImGui::BulletText("Ief = %.0f cm⁴  ·  Ief,∞ = %.0f cm⁴", fl.Ief_cd_cm4, fl.Ief_ld_cm4);
                ImGui::BulletText("Wef,inf = %.1f cm³  ·  Wef,inf,∞ = %.1f cm³", fl.Wef_inf_cd_cm3, fl.Wef_inf_ld_cm3);
                ImGui::BulletText("δg1 = %.2f mm (perfil isolado)  ·  δ1 = %.2f mm", fl.flecha_g1_mm, fl.flecha_perm_curta_mm);
                if (fl.flecha_retracao_mm > 0.0) {
                    ImGui::BulletText("δ2 = %.2f mm (fluência %.2f + retração %.2f)",
                        fl.flecha_longa_duracao_mm, fl.flecha_fluencia_mm, fl.flecha_retracao_mm);
                } else {
                    ImGui::BulletText("δ2 = %.2f mm (efeitos de longa duração das permanentes)", fl.flecha_longa_duracao_mm);
                }
                ImGui::BulletText("δ3 = %.2f mm (combinação de δmax)  ·  δ3 = %.2f mm (combinação de δ2+δ3)",
                    fl.flecha_var_max_mm, fl.flecha_var_dano_mm);
                ImGui::BulletText("δ1 + δ2 + δ3 = %.2f mm  ·  δ0 = %.2f mm  ·  δmax = %.2f mm  (limite %.2f mm)",
                    fl.flecha_total_bruta_mm, fl.contraflecha_mm, fl.flecha_total_mm, fl.limite_total_mm);
                ImGui::BulletText("δ2 + δ3 = %.2f mm  (limite %.2f mm)", fl.flecha_dano_mm, fl.limite_dano_mm);
                ImGui::BulletText("σ na face inferior do perfil = %.1f MPa  (limite %.1f MPa)",
                    fl.tensao_mesa_inferior_MPa, fl.limite_tensao_MPa);
                ImGui::EndChild();
                ImGui::EndTabItem();
            }
            ImGui::EndTabBar();
        }
        ImGui::End();

        rlImGuiEnd();
        EndDrawing();
    }

    if (fontRaylib.texture.id > 0) UnloadFont(fontRaylib);
    if (fontRaylibTitulo.texture.id > 0) UnloadFont(fontRaylibTitulo);
    rlImGuiShutdown();
    CloseWindow();
    return 0;
}
