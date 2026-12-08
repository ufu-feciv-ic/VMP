#include "test_framework.h"
#include "catalogo_completo.h"
#include "calculadora_cargas.h"
#include "estudo_caso.h"
#include <cmath>

TEST_CASE("Catálogo Completo de Perfis - Laminados W e Soldados VS") {
    const auto& perfis = obter_catalogo_perfis_completo();
    ASSERT_TRUE(perfis.size() >= 150);

    // Encontra W 460 x 52,0 (perfil do exemplo da planilha)
    bool encontrou_w460 = false;
    for (const auto& item : perfis) {
        if (std::string(item.nome) == "W460x52,0") {
            encontrou_w460 = true;
            ASSERT_TRUE(item.tipo == LAMINADO);
            ASSERT_NEAR(item.d_mm, 450.0, 1.0);
            ASSERT_NEAR(item.bf_mm, 152.0, 1.0);
            ASSERT_NEAR(item.tw_mm, 7.6, 0.1);
            ASSERT_NEAR(item.tf_mm, 10.8, 0.1);
            ASSERT_NEAR(item.Ix_cm4, 21370.0, 50.0);

            PerfilI p = criar_perfil_do_catalogo(item);
            ASSERT_NEAR(p.d, 450.0, 1.0);
            ASSERT_TRUE(p.Ag > 0.0);
            ASSERT_TRUE(p.Ix > 0.0);
            break;
        }
    }
    ASSERT_TRUE(encontrou_w460);

    // Encontra VS 450x60
    bool encontrou_vs = false;
    for (const auto& item : perfis) {
        if (std::string(item.nome) == "VS 450x60") {
            encontrou_vs = true;
            ASSERT_TRUE(item.tipo == SOLDADO);
            ASSERT_NEAR(item.d_mm, 450.0, 1.0);
            break;
        }
    }
    ASSERT_TRUE(encontrou_vs);
}

TEST_CASE("Catálogo Steel Deck Metform (MF-50 e MF-75)") {
    const auto& decks = obter_catalogo_steel_deck();
    ASSERT_TRUE(decks.size() >= 40);

    // Verifica MF-75|140|80 (exemplo da planilha)
    bool encontrou_mf75 = false;
    for (const auto& d : decks) {
        if (std::string(d.chave) == "MF-75|140|80") {
            encontrou_mf75 = true;
            ASSERT_NEAR(d.h_total_mm, 140.0, 0.1);
            ASSERT_NEAR(d.espessura_mm, 0.80, 0.01);
            ASSERT_NEAR(d.hF_mm, 75.0, 0.1);
            ASSERT_NEAR(d.passo_eF_mm, 274.0, 0.1);
            ASSERT_NEAR(d.bF_medio_mm, 137.0, 0.1);
            ASSERT_NEAR(d.peso_proprio_laje_kN_m2, 2.50, 0.2);
            ASSERT_NEAR(d.consumo_concreto_m3_m2, 0.1025, 0.005);
            break;
        }
    }
    ASSERT_TRUE(encontrou_mf75);
}

TEST_CASE("Ajudante NBR 6120 - composição de g2 e q2 do escritório da planilha") {
    nbr6120::AssistenteCargasConfig a;  // padrões: escritório, divisórias 0,75, revestimento 5 cm, drywall, dutos
    auto c = nbr6120::compor_g2_q2_nbr6120(a);
    ASSERT_NEAR(c.g2_kN_m2, 1.55, 1e-9);
    ASSERT_NEAR(c.q2_kN_m2, 3.25, 1e-9);
    ASSERT_NEAR(c.g2_linear_kN_m, 0.0, 1e-12);
    ASSERT_TRUE(c.categoria_psi == 'C');
}

TEST_CASE("Peso da fôrma Metform e consumo de concreto pela geometria") {
    auto p = peso_forma_metform(75.0, 0.80);
    ASSERT_TRUE(p.de_catalogo);
    ASSERT_NEAR(p.peso_kg_m2, 9.37, 1e-9);
    ASSERT_NEAR(p.peso_kg_m2 * cargas::g_m_s2 / 1000.0, 0.0919197, 1e-7);  // Cargas!D7 da planilha
    auto p50 = peso_forma_metform(50.0, 1.25);
    ASSERT_TRUE(p50.de_catalogo);
    ASSERT_NEAR(p50.peso_kg_m2, 13.11, 1e-9);
    auto p_interp = peso_forma_metform(75.0, 1.05);  // fora da tabela: proporcional à espessura
    ASSERT_TRUE(!p_interp.de_catalogo);
    ASSERT_NEAR(p_interp.peso_kg_m2, 9.37 * 1.05 / 0.80, 1e-9);

    // tc + hF·bF/eF reproduz a coluna de consumo de todo o catálogo
    for (const auto& d : obter_catalogo_steel_deck()) {
        Laje l;
        l.tipo = LAJE_STEEL_DECK;
        l.hF_mm = d.hF_mm; l.bF_mm = d.bF_medio_mm; l.eF_mm = d.passo_eF_mm;
        l.tc_mm = d.h_total_mm - d.hF_mm;
        ASSERT_NEAR(cargas::consumo_concreto_m3_m2(l), d.consumo_concreto_m3_m2, 1e-9);
    }
}

TEST_CASE("Cargas automáticas reproduzem as ações dos estudos de caso V1 e V2") {
    cargas::EntradasCargas e;  // g2 = 1,55 kN/m², q2 = 3,25 kN/m², categoria C
    {
        auto cfg = estudo_caso_v1::configuracao();
        auto r = cargas::calcular_cargas_viga(cfg, e);
        ASSERT_TRUE(r.forma_de_catalogo);
        ASSERT_TRUE(r.massa_perfil_de_catalogo);
        ASSERT_NEAR(r.binf_m, estudo_caso_v1::binf_m, 1e-12);
        ASSERT_NEAR(r.g_concreto_kN_m, estudo_caso_v1::g_concreto_kN_m, 1e-9);
        ASSERT_NEAR(r.g_forma_kN_m, estudo_caso_v1::g_forma_kN_m, 1e-6);
        ASSERT_NEAR(r.g_perfil_kN_m, estudo_caso_v1::g_perfil_kN_m, 1e-9);
        ASSERT_NEAR(r.g1_kN_m, estudo_caso_v1::g1_kN_m, 1e-6);
        ASSERT_NEAR(r.q1_kN_m, estudo_caso_v1::q1_kN_m, 1e-9);
        ASSERT_NEAR(r.g2_kN_m, estudo_caso_v1::g2_kN_m, 1e-9);
        ASSERT_NEAR(r.q2_kN_m, estudo_caso_v1::q2_kN_m, 1e-9);
        ASSERT_NEAR(r.gamma_g1_construcao, estudo_caso_v1::gamma_g1_construcao, 1e-7);
        ASSERT_NEAR(r.gamma_g1_normal, estudo_caso_v1::gamma_g1_normal, 1e-7);
        ASSERT_NEAR(r.psi1, 0.60, 1e-12);
        ASSERT_NEAR(r.psi2, 0.40, 1e-12);
    }
    {
        auto cfg = estudo_caso_v2::configuracao();
        auto r = cargas::calcular_cargas_viga(cfg, e);
        ASSERT_NEAR(r.g_forma_kN_m, 0.0, 1e-12);
        ASSERT_NEAR(r.g_concreto_kN_m, 8.40, 1e-9);
        ASSERT_NEAR(r.g1_kN_m, estudo_caso_v2::g1_kN_m, 1e-9);
        ASSERT_NEAR(r.gamma_g1_construcao, estudo_caso_v2::gamma_g1_construcao, 1e-9);
        ASSERT_NEAR(r.gamma_g1_normal, estudo_caso_v2::gamma_g1_normal, 1e-9);
    }
}

TEST_CASE("Cargas automáticas - perfil sem massa de catálogo usa Ag x 7850") {
    auto cfg = estudo_caso_v1::configuracao();
    cfg.perfil.massa_kg_m = 0.0;
    auto r = cargas::calcular_cargas_viga(cfg, cargas::EntradasCargas{});
    ASSERT_TRUE(!r.massa_perfil_de_catalogo);
    ASSERT_NEAR(r.massa_perfil_kg_m, cfg.perfil.Ag * 1e-6 * 7850.0, 1e-9);

    // Sem concreto (caso degenerado) o gama equivalente é o do aço
    ASSERT_NEAR(cargas::gamma_equivalente(0.0, 1.0, 1.35, 1.25), 1.25, 1e-12);
}
