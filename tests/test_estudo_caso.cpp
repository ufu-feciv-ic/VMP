#include "test_framework.h"
#include "estudo_caso.h"
#include "verificador.h"
#include "geometria.h"
#include <algorithm>

// ============================================================================
// Calibração ponta a ponta contra a planilha de referência (caso V1).
// Valores esperados: referencias/Viga_Mista_NBR8800-2024.xlsx, aba Memorial.
// ============================================================================
TEST_CASE("Estudo de caso V1 - ELU e conectores vs planilha (Memorial)")
{
    auto rel = verificar_viga_mista(estudo_caso_v1::configuracao());

    // Fase 1 (Memorial E91, E118, E247)
    ASSERT_PERCENT(rel.fase1.MSd1_kNm, 136.6001, 0.01);
    ASSERT_PERCENT(rel.fase1.flexao_aco.MRd_kNm, 343.718, 0.01);
    ASSERT_PERCENT(rel.fase1.cortante_aco.VRd_kN, 643.5818, 0.01);

    // Conectores (E135, E164, E146-E148, E166, E168)
    ASSERT_PERCENT(rel.conectores.QRd_kN, 70.5987, 0.01);
    ASSERT_PERCENT(rel.conectores.Fhd_kN, 2088.818, 0.01);
    ASSERT_NEAR(rel.conectores.n_linhas_meio_vao, 16, 0);
    ASSERT_NEAR(rel.conectores.n_total_adotado, 32, 0);
    ASSERT_NEAR(rel.conectores.n_semi_vao_calculado, 30, 0);
    ASSERT_PERCENT(rel.conectores.grau_interacao_eta, 0.540774, 0.01);

    // Fase 2 (E88, E90, E207, E224) e grau mínimo (E235, E236)
    ASSERT_PERCENT(rel.fase2.MSd2_kNm, 311.9069, 0.01);
    ASSERT_PERCENT(rel.fase2.VSd2_kN, 138.6253, 0.01);
    ASSERT_PERCENT(rel.fase2.momento_misto.C_aco_kN, 479.6198, 0.01);
    ASSERT_PERCENT(rel.fase2.momento_misto.MRd_VM_kNm, 607.7327, 0.01);
    ASSERT_PERCENT(rel.conectores.grau_interacao_minimo, 0.28, 0.01);
    ASSERT_NEAR(rel.conectores.n_semi_vao_minimo, 9, 0);

    ASSERT_TRUE(rel.aprovado_global);
}

TEST_CASE("Estudo de caso V1 - ELS (flechas, tensão) vs planilha (Memorial)")
{
    auto rel = verificar_viga_mista(estudo_caso_v1::configuracao());
    const auto& f = rel.flechas;

    // Seções homogeneizadas e inércias efetivas (E180, E190, E195-E198)
    ASSERT_PERCENT(f.Itr_cd_cm4, 76609.25, 0.01);
    ASSERT_PERCENT(f.Itr_ld_cm4, 57546.09, 0.01);
    ASSERT_PERCENT(f.Ief_cd_cm4, 61991.47, 0.01);
    ASSERT_PERCENT(f.Ief_ld_cm4, 47972.93, 0.01);
    ASSERT_PERCENT(f.Wef_inf_cd_cm3, 1446.384, 0.01);
    ASSERT_PERCENT(f.Wef_inf_ld_cm3, 1343.830, 0.01);

    // Parcelas de flecha (E258-E278, em mm). O estudo de caso não considera a retração (não exigida
    // pela NBR 8800); a planilha soma delta_sh = 4,56420 mm (E266) a delta2, então os totais esperados
    // são os da planilha menos essa parcela (E270: 27,5452; E274: 12,5452; E278: 12,4413).
    // A comparação com a retração ligada está no teste "Comparação com Carvalho (2024)".
    const double delta_sh_planilha = 4.56420;
    ASSERT_PERCENT(f.flecha_g1_mm, 15.8756, 0.01);
    ASSERT_PERCENT(f.flecha_perm_curta_mm, 18.8661, 0.01);
    ASSERT_PERCENT(f.flecha_fluencia_mm, 0.873862, 0.01);
    ASSERT_NEAR(f.flecha_retracao_mm, 0.0, 1e-12);
    ASSERT_NEAR(f.flecha_longa_duracao_mm, f.flecha_fluencia_mm, 1e-12); // delta2 = delta_fl
    ASSERT_PERCENT(f.flecha_var_max_mm, 3.24104, 0.01);
    ASSERT_PERCENT(f.flecha_var_dano_mm, 7.00322, 0.01);
    ASSERT_PERCENT(f.flecha_total_bruta_mm, 27.5452 - delta_sh_planilha, 0.01);
    ASSERT_NEAR(f.contraflecha_mm, 15.0, 1e-9);
    ASSERT_PERCENT(f.flecha_total_mm, 12.5452 - delta_sh_planilha, 0.01);
    ASSERT_PERCENT(f.flecha_dano_mm, 12.4413 - delta_sh_planilha, 0.01);
    ASSERT_PERCENT(f.limite_total_mm, 25.7143, 0.01);
    ASSERT_NEAR(f.contraflecha_sugerida_mm, 15.0, 1e-9);
    ASSERT_TRUE(f.aprovado_flecha);
    ASSERT_TRUE(f.aprovado_flecha_dano);

    // Tensão na face inferior em serviço (E280)
    ASSERT_PERCENT(f.tensao_mesa_inferior_MPa, 181.0695, 0.01);
}

// Comparação direta com o exemplo de Carvalho (2024), que inclui a retração (eps_sh = 0,0002).
// A retração não faz parte da verificação do TCC; fica no código só para esta comparação.
TEST_CASE("Estudo de caso V1 - Comparação com Carvalho (2024), retração ligada")
{
    auto cfg = estudo_caso_v1::configuracao();
    cfg.acoes.considerar_retracao = true;
    cfg.acoes.eps_sh = 0.0002;
    const auto f = verificar_viga_mista(cfg).flechas;

    ASSERT_PERCENT(f.flecha_retracao_mm, 4.56420, 0.01);                       // E266
    ASSERT_PERCENT(f.flecha_longa_duracao_mm, 0.873862 + 4.56420, 0.01);       // delta2
    ASSERT_PERCENT(f.flecha_total_bruta_mm, 27.5452, 0.01);                    // E270
    ASSERT_PERCENT(f.flecha_total_mm, 12.5452, 0.01);                          // E274
    ASSERT_PERCENT(f.flecha_dano_mm, 12.4413, 0.01);                           // E278
    ASSERT_PERCENT(f.tensao_mesa_inferior_MPa, 181.0695, 0.01);                // E280 (não depende de delta_sh)
}

TEST_CASE("Seção homogeneizada ELS - LNE no perfil x LNE na laje")
{
    // V1, curta duração: LNE no perfil (planilha E176/E177: y0 = 471,4 mm < d + hF = 525 mm)
    auto cfg = estudo_caso_v1::configuracao();
    cfg.laje.bef_mm = 2250.0;
    calcular_propriedades_secao_i(cfg.perfil);
    auto s = nbr8800::calcularSecaoHomogeneizadaELS(cfg.perfil, cfg.laje, 200000.0 / cfg.concreto.Ecs_MPa);
    ASSERT_TRUE(!s.lne_na_laje);
    ASSERT_PERCENT(s.yLN_mm, 471.4179, 0.01);

    // Mesma seção com laje maciça espessa: LNE na laje -> concreto tracionado desprezado
    Laje macica;
    macica.tipo = LAJE_MACICA;
    macica.tc_mm = 200.0;
    macica.bef_mm = 2250.0;
    auto s2 = nbr8800::calcularSecaoHomogeneizadaELS(cfg.perfil, macica, 7.67);
    auto s2_nao_fiss = nbr8800::calcularSecaoHomogeneizadaELS(cfg.perfil, macica, 7.67, false);
    ASSERT_TRUE(s2.lne_na_laje);
    ASSERT_TRUE(s2.x_mm < macica.tc_mm);
    ASSERT_TRUE(s2.Itr_mm4 < s2_nao_fiss.Itr_mm4);
}

TEST_CASE("ELS - Limite de 15 mm com alvenaria solidarizada")
{
    auto cfg = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2008);
    cfg.acoes.alvenaria_solidarizada = true;
    auto rel = verificar_viga_mista(cfg);

    ASSERT_NEAR(rel.flechas.limite_dano_mm, 15.0, 1e-9);
    ASSERT_PERCENT(rel.flechas.taxa_flecha_dano, rel.flechas.flecha_dano_mm / 15.0, 1e-9);
}

TEST_CASE("Conectores - Rp depende só de emh; limites de espaçamento iguais em 2008 e 2024")
{
    auto cfg = estudo_caso_v1::configuracao();
    Laje laje = cfg.laje;
    laje.bef_mm = 2250.0;

    // Pino curto (h − hF = 30 mm < 40 mm): Rp continua 0,75 se emh >= 50 mm (L.4.2.1.3-b);
    // a altura insuficiente é acusada pela verificação geométrica, não por Rp.
    ConectorCisalhamento curto = cfg.conector;
    curto.h = 105.0;
    auto r = nbr8800::v2024::calcularConectoresCisalhamento(cfg.perfil, cfg.aco, laje, cfg.concreto, curto, 9000.0);
    ASSERT_NEAR(r.Rp, 0.75, 1e-12);
    ASSERT_TRUE(!r.altura_atende);

    ConectorCisalhamento emh_baixo = cfg.conector;
    emh_baixo.emh_mm = 40.0;
    r = nbr8800::v2024::calcularConectoresCisalhamento(cfg.perfil, cfg.aco, laje, cfg.concreto, emh_baixo, 9000.0);
    ASSERT_NEAR(r.Rp, 0.60, 1e-12);

    // O.4.3.2/O.4.3.3 e L.4.3.3/L.4.3.4: s_min = 4d com fôrma; s_max = min(8 h, 915 mm) com nervuras perpendiculares
    auto r08 = nbr8800::v2008::calcularConectoresCisalhamento(cfg.perfil, cfg.aco, laje, cfg.concreto, cfg.conector, 9000.0);
    auto r24 = nbr8800::v2024::calcularConectoresCisalhamento(cfg.perfil, cfg.aco, laje, cfg.concreto, cfg.conector, 9000.0);
    ASSERT_NEAR(r08.s_min_long_mm, 76.0, 1e-9);
    ASSERT_NEAR(r08.s_max_long_mm, 915.0, 1e-9);
    ASSERT_NEAR(r24.s_min_long_mm, r08.s_min_long_mm, 1e-9);
    ASSERT_NEAR(r24.s_max_long_mm, r08.s_max_long_mm, 1e-9);

    // Nervuras paralelas com bF/hF < 1,5: Rg = 0,85 (O.4.2.1.2-b2 / L.4.2.1.2-c2)
    Laje paralela = laje;
    paralela.nervura_paralela = true;
    paralela.bF_mm = 100.0; // 100/75 = 1,33
    ConectorCisalhamento dois = cfg.conector;
    dois.nt = 2;
    r = nbr8800::v2024::calcularConectoresCisalhamento(cfg.perfil, cfg.aco, paralela, cfg.concreto, dois, 9000.0);
    ASSERT_NEAR(r.Rg, 0.85, 1e-12);
}

// NBR 8800:2024, L.2.3.2 a): steel deck ligado ao perfil biapoiado não escorado o contém
// lateralmente na concretagem; a FLT é dispensada mesmo com Lb informado. A 2008 não prevê isso.
TEST_CASE("Fase 1 - FLT dispensada pela fôrma de aço (L.2.3.2 a, só 2024)")
{
    VigaMistaConfig cfg = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024);
    cfg.geometria.Lb_mm = 9000.0;   // usuário informa a viga inteira destravada
    auto r24 = verificar_viga_mista(cfg);
    ASSERT_TRUE(r24.fase1.flt_dispensada);
    ASSERT_NEAR(r24.fase1.Lb_efetivo_mm, 0.0, 1e-12);
    ASSERT_NEAR(r24.fase1.flexao_aco.MRd_FLT_kNm, r24.fase1.flexao_aco.Mpl_kNm / 1.10, 1e-9);
    // Mesmo resultado do caso calibrado (Lb = 0)
    auto r24_lb0 = verificar_viga_mista(estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024));
    ASSERT_NEAR(r24.fase1.flexao_aco.MRd_kNm, r24_lb0.fase1.flexao_aco.MRd_kNm, 1e-12);

    // 2008: Lb informado é respeitado (W460x52 com Lb = 9 m -> FLT governa)
    VigaMistaConfig c08 = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2008);
    c08.geometria.Lb_mm = 9000.0;
    auto r08 = verificar_viga_mista(c08);
    ASSERT_TRUE(!r08.fase1.flt_dispensada);
    ASSERT_NEAR(r08.fase1.Lb_efetivo_mm, 9000.0, 1e-12);
    ASSERT_TRUE(r08.fase1.flexao_aco.MRd_FLT_kNm < 0.5 * r08.fase1.flexao_aco.Mpl_kNm / 1.10);

    // Construção escorada ou laje maciça: sem dispensa
    VigaMistaConfig esc = cfg;
    esc.geometria.escorada = true;
    ASSERT_TRUE(!faseConstrucaoContidaPelaForma(esc));
    VigaMistaConfig mac = cfg;
    mac.laje.tipo = LAJE_MACICA;
    ASSERT_TRUE(!faseConstrucaoContidaPelaForma(mac));
}

// 2024: eta_i depende de cr = MSd/MRd(eta). A sugestão de conectores mínimos deve ser autoconsistente:
// com n_min o grau mínimo (recalculado com o MRd de n_min) é atendido, e com n_min - 1 não é.
// Antes da correção, com cargas de Fase 2 x1,7 a sugestão (9) não atendia (eta = 0,304 < 0,346).
TEST_CASE("Conectores 2024 - sugestão de mínimo autoconsistente com cr(MRd(eta))")
{
    for (double fator : {1.0, 1.4, 1.7, 2.0}) {
        VigaMistaConfig cfg = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024);
        cfg.acoes.g2_kN_m *= fator;
        cfg.acoes.q2_kN_m *= fator;
        auto rel = verificar_viga_mista(cfg);
        const auto& c = rel.conectores;
        Laje laje = cfg.laje;
        laje.bef_mm = rel.fase2.bef_mm;

        auto atende = [&](int n) {
            double eta = std::min(1.0, n * c.QRd_kN / c.Fhd_kN);
            double MRd = nbr8800::v2024::calcularMomentoPositivoVM(
                cfg.perfil, cfg.aco, cfg.concreto, laje, 1.10, 1.40, eta * c.Fhd_kN).MRd_VM_kNm;
            double eta_i = nbr8800::v2024::calcularGrauInteracaoMinimo(
                cfg.perfil, cfg.aco, cfg.geometria.L_vao_mm, cfg.geometria.escorada, rel.fase2.MSd2_kNm, MRd);
            return eta >= eta_i - 1e-5;
        };
        ASSERT_TRUE(atende(c.n_semi_vao_minimo));
        ASSERT_TRUE(c.n_semi_vao_minimo == 1 || !atende(c.n_semi_vao_minimo - 1));
        ASSERT_TRUE(c.n_total_minimo == 2 * c.n_semi_vao_minimo);
    }
    // Caso calibrado (fator 1,0): mantém 9 pinos por meio vão, como na planilha
    auto r1 = verificar_viga_mista(estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024));
    ASSERT_TRUE(r1.conectores.n_semi_vao_minimo == 9);
}

// ============================================================================
// Viga V2 (laje maciça). Sem solução publicada: os valores conferidos à mão estão
// marcados como tal; os demais são de regressão e devem ser confrontados com o
// cálculo manual do Apêndice B do TCC.
// ============================================================================
TEST_CASE("Estudo de caso V2 - mesma disposição de conectores da V1") {
    auto r08 = verificar_viga_mista(estudo_caso_v2::configuracao(NormaEdicao::NBR8800_2008));
    auto r24 = verificar_viga_mista(estudo_caso_v2::configuracao(NormaEdicao::NBR8800_2024));

    // Conferidos à mão: Acs = 283,53 mm²; QRd,aço = Rg·Rp·Acs·fu/1,25 governa nas duas edições
    ASSERT_NEAR(r08.conectores.Rp, 1.00, 1e-12);
    ASSERT_NEAR(r24.conectores.Rp, 0.75, 1e-12);
    ASSERT_PERCENT(r08.conectores.QRd_kN, 283.5287 * 415.0 / 1250.0, 0.01);
    ASSERT_PERCENT(r24.conectores.QRd_kN, 0.75 * 283.5287 * 415.0 / 1250.0, 0.01);
    ASSERT_PERCENT(r08.conectores.Fhd_kN, 2088.818, 0.01);       // Aa·fy/1,10 governa (laje de 120 mm)
    ASSERT_PERCENT(r08.conectores.grau_interacao_minimo, 1.0 - 200000.0 / (578.0 * 345.0) * (0.75 - 0.27), 0.01);

    // Mesma disposição da V1 (s = 274 mm, 16 por semivão); η = n·QRd/Fhd conferido à mão
    auto r_v1 = verificar_viga_mista(estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024));
    ASSERT_NEAR(r08.conectores.el_espacamento_mm, 274.0, 1e-9);
    ASSERT_NEAR(r08.conectores.n_semi_vao_adotado, estudo_caso_v2::n_semi_vao, 0);
    ASSERT_NEAR(r24.conectores.n_semi_vao_adotado, r_v1.conectores.n_semi_vao_adotado, 0);
    ASSERT_PERCENT(r08.conectores.grau_interacao_eta, 16.0 * 283.5287 * 415.0 / 1250.0 / 2088.818, 0.01);
    ASSERT_PERCENT(r24.conectores.grau_interacao_eta, 0.75 * 16.0 * 283.5287 * 415.0 / 1250.0 / 2088.818, 0.01);
    ASSERT_TRUE(r08.conectores.grau_interacao_atende);
    ASSERT_TRUE(r24.conectores.grau_interacao_atende);
    ASSERT_NEAR(r08.conectores.n_semi_vao_minimo, 12, 0);
    ASSERT_NEAR(r24.conectores.n_semi_vao_minimo, 9, 0);
}

TEST_CASE("Estudo de caso V2 - verificação completa nas duas edições") {
    auto r08 = verificar_viga_mista(estudo_caso_v2::configuracao(NormaEdicao::NBR8800_2008));
    auto r24 = verificar_viga_mista(estudo_caso_v2::configuracao(NormaEdicao::NBR8800_2024));

    // Fase inicial: laje maciça não contém o perfil; FLT com Lb = 3,00 m governa
    ASSERT_TRUE(!r24.fase1.flt_dispensada);
    ASSERT_NEAR(r24.fase1.Lb_efetivo_mm, 3000.0, 1e-9);
    ASSERT_NEAR(r24.fase1.flexao_aco.MRd_kNm, r24.fase1.flexao_aco.MRd_FLT_kNm, 1e-9);
    ASSERT_PERCENT(r08.fase1.MSd1_kNm, 149.107, 0.01);          // conferido à mão
    ASSERT_PERCENT(r08.fase2.MSd2_kNm, 325.3937, 0.01);         // conferido à mão

    // Regressão (confrontar com o Apêndice B)
    ASSERT_PERCENT(r08.fase1.flexao_aco.MRd_kNm, 250.568, 0.01);   // Cw = 304 837 cm⁶ (Gerdau)
    ASSERT_PERCENT(r24.fase1.flexao_aco.MRd_kNm, 250.568, 0.01);
    ASSERT_PERCENT(r08.fase2.momento_misto.MRd_VM_kNm, 621.2611, 0.01);
    ASSERT_PERCENT(r24.fase2.momento_misto.MRd_VM_kNm, 585.1411, 0.01);
    ASSERT_PERCENT(r08.flechas.Ief_cd_cm4, 63553.90, 0.01);
    ASSERT_PERCENT(r24.flechas.Ief_cd_cm4, 57902.33, 0.01);
    ASSERT_NEAR(r08.flechas.contraflecha_mm, 15.0, 1e-9);
    ASSERT_PERCENT(r08.flechas.flecha_total_mm, 9.38167, 0.01);
    ASSERT_PERCENT(r24.flechas.flecha_total_mm, 9.94364, 0.01);
    ASSERT_PERCENT(r08.flechas.flecha_dano_mm, 7.32468, 0.01);
    ASSERT_PERCENT(r24.flechas.flecha_dano_mm, 7.96012, 0.01);
    ASSERT_PERCENT(r08.flechas.tensao_mesa_inferior_MPa, 191.8136, 0.01);
    ASSERT_PERCENT(r24.flechas.tensao_mesa_inferior_MPa, 196.1996, 0.01);

    ASSERT_TRUE(r08.aprovado_global);
    ASSERT_TRUE(r24.aprovado_global);
}
