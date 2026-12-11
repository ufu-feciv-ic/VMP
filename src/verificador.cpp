#include "verificador.h"
#include "geometria.h"
#include <cmath>
#include <algorithm>

nbr8800::ResultadoRotinaE calcularConectoresVigaMista(const VigaMistaConfig& cfg, double bef_mm) {
    Laje laje_calc = cfg.laje;
    laje_calc.bef_mm = bef_mm;

    if (cfg.norma == NormaEdicao::NBR8800_2024) {
        return nbr8800::v2024::calcularConectoresCisalhamento(
            cfg.perfil, cfg.aco, laje_calc, cfg.concreto, cfg.conector,
            cfg.geometria.L_vao_mm, cfg.geometria.escorada
        );
    } else {
        return nbr8800::v2008::calcularConectoresCisalhamento(
            cfg.perfil, cfg.aco, laje_calc, cfg.concreto, cfg.conector,
            cfg.geometria.L_vao_mm, cfg.geometria.escorada
        );
    }
}

bool faseConstrucaoContidaPelaForma(const VigaMistaConfig& cfg) {
    return cfg.norma == NormaEdicao::NBR8800_2024
        && cfg.laje.tipo == LAJE_STEEL_DECK
        && !cfg.geometria.escorada;
}

RelatorioVigaMista verificar_viga_mista(const VigaMistaConfig& cfg) {
    RelatorioVigaMista rel;
    rel.aprovado_global = true;

    PerfilI perfil = cfg.perfil;
    calcular_propriedades_secao_i(perfil);

    double bef_mm = (cfg.laje.bef_mm > 0.0)
        ? cfg.laje.bef_mm
        : nbr8800::calcularLarguraEfetiva(cfg.geometria);
    double L_m = cfg.geometria.L_vao_mm / 1000.0;

    Laje laje_calc = cfg.laje;
    laje_calc.bef_mm = bef_mm;

    // ========================================================================
    // 1. FASE 1: PERFIL DE AÇO ISOLADO (Reutiliza Rotinas B e D de rotinas_nbr8800)
    // ========================================================================
    rel.fase1.g1_kN_m = cfg.acoes.g1_kN_m;
    rel.fase1.q1_kN_m = cfg.acoes.q1_kN_m;
    rel.fase1.qSd1_kN_m = cfg.acoes.gamma_g1 * rel.fase1.g1_kN_m + cfg.acoes.gamma_q1 * rel.fase1.q1_kN_m;
    rel.fase1.MSd1_kNm = (rel.fase1.qSd1_kN_m * L_m * L_m) / 8.0;
    rel.fase1.VSd1_kN = (rel.fase1.qSd1_kN_m * L_m) / 2.0;

    // L.2.3.2 a) (2024): fôrma de aço ligada ao perfil biapoiado o contém lateralmente na concretagem.
    rel.fase1.flt_dispensada = faseConstrucaoContidaPelaForma(cfg);
    rel.fase1.Lb_efetivo_mm = rel.fase1.flt_dispensada ? 0.0 : cfg.geometria.Lb_mm;

    if (cfg.norma == NormaEdicao::NBR8800_2024) {
        rel.fase1.flexao_aco = nbr8800::v2024::calcularMomentoResistentePerfil(
            perfil, cfg.aco, rel.fase1.Lb_efetivo_mm, cfg.geometria.Cb
        );
        rel.fase1.cortante_aco = nbr8800::v2024::calcularCortanteResistentePerfil(perfil, cfg.aco);
    } else {
        rel.fase1.flexao_aco = nbr8800::v2008::calcularMomentoResistentePerfil(
            perfil, cfg.aco, rel.fase1.Lb_efetivo_mm, cfg.geometria.Cb
        );
        rel.fase1.cortante_aco = nbr8800::v2008::calcularCortanteResistentePerfil(perfil, cfg.aco);
    }

    rel.fase1.taxa_flexao = rel.fase1.MSd1_kNm / std::max(1e-3, rel.fase1.flexao_aco.MRd_kNm);
    rel.fase1.taxa_cortante = rel.fase1.VSd1_kN / std::max(1e-3, rel.fase1.cortante_aco.VRd_kN);
    rel.fase1.aprovado_flexao = (rel.fase1.taxa_flexao <= 1.00) && !rel.fase1.flexao_aco.perfil_esbelto;
    rel.fase1.aprovado_cortante = (rel.fase1.taxa_cortante <= 1.00);

    // O.2.3.2-a / L.2.3.2-a: exigência só da construção não escorada. Na escorada o perfil
    // fica praticamente sem solicitação até a retirada do escoramento (O.1.1.2-g / L.1.1.2-g).
    rel.fase1.verificacao_dispensada = cfg.geometria.escorada;
    if (rel.fase1.verificacao_dispensada) {
        rel.fase1.aprovado_flexao = true;
        rel.fase1.aprovado_cortante = true;
    }

    // ========================================================================
    // 2. CONECTORES DE CISALHAMENTO (Reutiliza Rotina E de rotinas_nbr8800)
    // ========================================================================
    if (cfg.norma == NormaEdicao::NBR8800_2024) {
        rel.conectores = nbr8800::v2024::calcularConectoresCisalhamento(
            perfil, cfg.aco, laje_calc, cfg.concreto, cfg.conector,
            cfg.geometria.L_vao_mm, cfg.geometria.escorada
        );
    } else {
        rel.conectores = nbr8800::v2008::calcularConectoresCisalhamento(
            perfil, cfg.aco, laje_calc, cfg.concreto, cfg.conector,
            cfg.geometria.L_vao_mm, cfg.geometria.escorada
        );
    }

    // ========================================================================
    // 3. FASE 2: MOMENTO E CORTANTE DA VIGA MISTA (Reutiliza Rotinas C e D)
    // ========================================================================
    rel.fase2.bef_mm = bef_mm;
    rel.fase2.g2_kN_m = cfg.acoes.g2_kN_m;
    rel.fase2.q2_kN_m = cfg.acoes.q2_kN_m;
    rel.fase2.qSd2_kN_m = cfg.acoes.gamma_g1_fase2 * rel.fase1.g1_kN_m
        + cfg.acoes.gamma_g2 * rel.fase2.g2_kN_m
        + cfg.acoes.gamma_q2 * rel.fase2.q2_kN_m;
    rel.fase2.MSd2_kNm = (rel.fase2.qSd2_kN_m * L_m * L_m) / 8.0;
    rel.fase2.VSd2_kN = (rel.fase2.qSd2_kN_m * L_m) / 2.0;

    double Fhd_conectores_kN = rel.conectores.grau_interacao_eta * rel.conectores.Fhd_kN;

    if (cfg.norma == NormaEdicao::NBR8800_2024) {
        rel.fase2.momento_misto = nbr8800::v2024::calcularMomentoPositivoVM(
            perfil, cfg.aco, cfg.concreto, laje_calc, 1.10, 1.40, Fhd_conectores_kN
        );
        rel.fase2.cortante_misto = rel.fase1.cortante_aco;

        // Refina o grau de interação mínimo da NBR 8800:2024 (L.2.3.1.1.2) com cr = max(0.7, MSd2 / MRd)
        rel.conectores.grau_interacao_minimo = nbr8800::v2024::calcularGrauInteracaoMinimo(
            perfil, cfg.aco, cfg.geometria.L_vao_mm, cfg.geometria.escorada,
            rel.fase2.MSd2_kNm, rel.fase2.momento_misto.MRd_VM_kNm
        );
        rel.conectores.grau_interacao_atende = (rel.conectores.grau_interacao_eta >= rel.conectores.grau_interacao_minimo - 1e-5);

        // Sugestão de conectores mínimos. A verificação acima usa o eta ADOTADO (dado de entrada),
        // sem ciclo. Já o "mínimo que atenderia" exige busca: com menos conectores o MRd cai, cr sobe
        // e eta_i sobe. Como eta(n) cresce e eta_i(n) não cresce com n, o primeiro n que atende é o menor.
        const double Fhd = rel.conectores.Fhd_kN;
        const double QRd = std::max(1e-3, rel.conectores.QRd_kN);
        const int n_max = std::max(1, rel.conectores.n_semi_vao_calculado); // interação completa sempre atende
        rel.conectores.n_semi_vao_minimo = n_max;
        rel.conectores.grau_interacao_minimo_sugestao = rel.conectores.grau_interacao_minimo;
        for (int n = 1; n <= n_max; ++n) {
            const double eta_n = std::min(1.00, n * QRd / std::max(1e-3, Fhd));
            const double MRd_n = nbr8800::v2024::calcularMomentoPositivoVM(
                perfil, cfg.aco, cfg.concreto, laje_calc, 1.10, 1.40, eta_n * Fhd
            ).MRd_VM_kNm;
            const double eta_i_n = nbr8800::v2024::calcularGrauInteracaoMinimo(
                perfil, cfg.aco, cfg.geometria.L_vao_mm, cfg.geometria.escorada,
                rel.fase2.MSd2_kNm, MRd_n
            );
            if (eta_n >= eta_i_n - 1e-5) {
                rel.conectores.n_semi_vao_minimo = n;
                rel.conectores.grau_interacao_minimo_sugestao = eta_i_n;
                break;
            }
        }
        rel.conectores.n_total_minimo = 2 * rel.conectores.n_semi_vao_minimo;
    } else {
        rel.fase2.momento_misto = nbr8800::v2008::calcularMomentoPositivoVM(
            perfil, cfg.aco, cfg.concreto, laje_calc, 1.10, 1.40, Fhd_conectores_kN
        );
        rel.fase2.cortante_misto = rel.fase1.cortante_aco;
        rel.conectores.n_semi_vao_minimo = static_cast<int>(std::ceil(rel.conectores.grau_interacao_minimo * rel.conectores.Fhd_kN / std::max(1e-3, rel.conectores.QRd_kN)));
        rel.conectores.n_total_minimo = 2 * rel.conectores.n_semi_vao_minimo;
        rel.conectores.grau_interacao_minimo_sugestao = rel.conectores.grau_interacao_minimo; // 2008: não depende de MRd
        rel.conectores.grau_interacao_atende = (rel.conectores.grau_interacao_eta >= rel.conectores.grau_interacao_minimo - 1e-5);
    }

    rel.fase2.taxa_flexao = rel.fase2.MSd2_kNm / std::max(1e-3, rel.fase2.momento_misto.MRd_VM_kNm);
    rel.fase2.taxa_cortante = rel.fase2.VSd2_kN / std::max(1e-3, rel.fase2.cortante_misto.VRd_kN);
    rel.fase2.aprovado_flexao = (rel.fase2.taxa_flexao <= 1.00) && rel.fase2.momento_misto.aplicavel;
    rel.fase2.aprovado_cortante = (rel.fase2.taxa_cortante <= 1.00);

    // ========================================================================
    // 4. ARMADURA DE COSTURA (Reutiliza Rotina F de rotinas_nbr8800)
    // ========================================================================
    if (cfg.norma == NormaEdicao::NBR8800_2024) {
        rel.costura = nbr8800::v2024::calcular_rotina_f_armadura_costura(
            laje_calc, cfg.concreto, Fhd_conectores_kN, cfg.geometria.L_vao_mm
        );
    } else {
        rel.costura = nbr8800::v2008::calcular_rotina_f_armadura_costura(
            laje_calc, cfg.concreto, Fhd_conectores_kN, cfg.geometria.L_vao_mm
        );
    }

    // ========================================================================
    // 5. ELS: FLECHAS E TENSÃO EM SERVIÇO (Reutiliza calcularSecaoTransformada)
    // ========================================================================
    if (cfg.norma == NormaEdicao::NBR8800_2024) {
        rel.flechas = nbr8800::v2024::calcularFlechasVM(
            perfil, cfg.aco, cfg.concreto, laje_calc, cfg.geometria.L_vao_mm,
            cfg.acoes, rel.conectores.grau_interacao_eta, cfg.geometria.escorada
        );
    } else {
        rel.flechas = nbr8800::v2008::calcularFlechasVM(
            perfil, cfg.aco, cfg.concreto, laje_calc, cfg.geometria.L_vao_mm,
            cfg.acoes, rel.conectores.grau_interacao_eta, cfg.geometria.escorada
        );
    }

    // ========================================================================
    // 6. MONTAGEM DO QUADRO DE DIAGNÓSTICO CONSOLIDADO
    // ========================================================================
    const bool ed2024 = (cfg.norma == NormaEdicao::NBR8800_2024);
    const auto& k = rel.conectores;
    const bool eh_pino = (cfg.conector.tipo != CONECTOR_PERFIL_U);
    const bool eh_deck = (cfg.laje.tipo == LAJE_STEEL_DECK);
    const bool deck_paralelo = eh_deck && cfg.laje.nervura_paralela;
    const int n_linha = std::max(1, cfg.conector.nt);

    // Item "valor <= máximo" (esforço x resistência ou limite superior)
    auto item_max = [&](const char* nome, std::string descricao, double valor, double limite,
                        const char* unidade, bool atende) {
        rel.itens.push_back({nome, std::move(descricao), valor, limite, unidade,
                             valor / std::max(1e-9, limite), atende, false});
    };
    // Item "valor >= mínimo" (limite inferior); a taxa é mínimo / valor
    auto item_min = [&](const char* nome, std::string descricao, double valor, double minimo,
                        const char* unidade, bool atende) {
        // Valor nulo ou negativo (ex.: pino mais alto que a laje): taxa fixada em 10 (1000 %)
        const double taxa = (valor > 1e-9) ? std::min(10.0, minimo / valor) : 10.0;
        rel.itens.push_back({nome, std::move(descricao), valor, minimo, unidade, taxa, atende, true});
    };
    auto ref = [&](const char* r2008, const char* r2024) { return std::string(ed2024 ? r2024 : r2008); };

    if (!rel.fase1.verificacao_dispensada) {
    item_max("Fase 1: flexão do perfil",
        rel.fase1.flt_dispensada
            ? "MSd x MRd do perfil isolado na concretagem. FLM e FLA; FLT dispensada: fôrma de aço ligada ao perfil (L.2.3.2-a)."
            : "MSd x MRd do perfil isolado na concretagem (FLT, FLM e FLA).",
        rel.fase1.MSd1_kNm, rel.fase1.flexao_aco.MRd_kNm, "kN·m", rel.fase1.aprovado_flexao);
    rel.itens.back().taxa_utilizacao = rel.fase1.taxa_flexao;
    item_max("Fase 1: cortante do perfil", "VSd x VRd do perfil isolado na concretagem.",
        rel.fase1.VSd1_kN, rel.fase1.cortante_aco.VRd_kN, "kN", rel.fase1.aprovado_cortante);
    rel.itens.back().taxa_utilizacao = rel.fase1.taxa_cortante;
    }

    // ---- Conectores ----
    item_min("Conectores: grau de interação η",
        "η = n·QRd / Fhd adotado, comparado ao mínimo " + ref("ηmín de O.2.3.1.1.2.", "ηi de L.2.3.1.1.2."),
        k.grau_interacao_eta * 100.0, k.grau_interacao_minimo * 100.0, "%", k.grau_interacao_atende);
    item_min("Conectores: espaçamento mínimo",
        ref("O.4.3.3", "L.4.3.4") + (eh_deck ? ": 4d com fôrma de aço incorporada." : ": 6d ao longo do vão."),
        k.el_espacamento_mm, k.s_min_long_mm, "mm", k.el_espacamento_mm >= k.s_min_long_mm - 1e-4);
    item_max("Conectores: espaçamento máximo",
        ref("O.4.3.2", "L.4.3.3") + (eh_deck && !deck_paralelo
            ? ": 8 vezes a espessura total da laje, sem passar de 915 mm."
            : ": 8 vezes a espessura total da laje."),
        k.el_espacamento_mm, k.s_max_long_mm, "mm", k.el_espacamento_mm <= k.s_max_long_mm + 1e-4);
    if (eh_pino) {
        item_min("Conectores: altura do pino",
            eh_deck ? "h >= 4d (" + ref("O.4.1", "L.4.1") + ") e projeção >= 40 mm acima da fôrma (" + ref("O.2.6.1-d", "L.2.6.1-d") + ")."
                    : "h >= 4d (" + ref("O.4.1", "L.4.1") + ").",
            cfg.conector.h, k.h_min_normativo_mm, "mm", k.altura_atende);
        item_min("Conectores: cobrimento acima do pino",
            "Concreto acima da cabeça do pino >= 10 mm (" + ref("O.4.1", "L.4.1") + ").",
            k.cobrimento_topo_mm, k.cobrimento_min_mm, "mm", k.cobrimento_atende);

        // Diâmetro máximo: 19 mm com fôrma de aço; 2,5·tf quando há pino fora do eixo da alma
        double d_max = 0.0;
        std::string d_desc;
        if (eh_deck) { d_max = 19.0; d_desc = "d <= 19 mm com fôrma de aço (" + ref("O.2.6.1-c", "L.2.6.1-c") + ")"; }
        if (n_linha > 1 && (d_max <= 0.0 || k.d_max_mesa_mm < d_max)) {
            d_max = k.d_max_mesa_mm;
            d_desc = "d <= 2,5·tf para pinos fora do eixo da alma (" + ref("O.4.4.1", "L.4.4.1") + ")";
        }
        if (d_max > 0.0) {
            item_max("Conectores: diâmetro do pino", d_desc + ".", cfg.conector.d, d_max, "mm", k.diametro_mesa_atende);
        }

        item_min("Conectores: largura da mesa",
            "bf >= (nt − 1)·4d + 2 × 25 mm. Espaçamento transversal 4d da norma; a distância de 25 mm "
            "do pino à borda da mesa é critério adotado neste trabalho.",
            cfg.perfil.bf, k.bf_min_necessario_mm, "mm", k.largura_mesa_atende);
        if (deck_paralelo) {
            item_min("Fôrma: largura da nervura sobre o perfil",
                "bF >= 50 mm com um pino na seção, mais 4d por pino adicional (" + ref("O.2.6.3-c", "L.2.6.3-c") + ").",
                k.largura_deck_disp_mm, k.largura_deck_nec_mm, "mm", k.nervura_deck_atende);
        }
    } else {
        item_min("Conectores: largura da mesa", "bf >= comprimento do perfil U.",
            cfg.perfil.bf, k.bf_min_necessario_mm, "mm", k.largura_mesa_atende);
        if (eh_deck) {
            rel.itens.push_back({"Conectores: tipo com fôrma de aço",
                "Com fôrma de aço incorporada só são admitidos pinos com cabeça (" + ref("O.2.6.1-c", "L.2.6.1-c") + ").",
                0.0, 0.0, "", 0.0, false, false});
        }
    }

    // ---- Limitações da laje com fôrma de aço incorporada (O.2.6.1 / L.2.6.1) ----
    if (k.forma_aplicavel) {
        item_max("Fôrma: altura das nervuras hF",
            "hF <= 75 mm (" + ref("O.2.6.1-a", "L.2.6.1-a") + ").",
            cfg.laje.hF_mm, k.hF_max_forma_mm, "mm", k.forma_hF_atende);
        if (!deck_paralelo) {  // com nervuras paralelas a exigência (50 mm + 4d...) já está acima
            item_min("Fôrma: largura média da nervura bF",
                "bF >= 50 mm (" + ref("O.2.6.1-b", "L.2.6.1-b") + ").",
                cfg.laje.bF_mm, k.bF_min_forma_mm, "mm", k.forma_bF_atende);
        }
        item_min("Fôrma: concreto acima da fôrma tc",
            "Cobrimento de concreto acima do topo da fôrma >= 50 mm (" + ref("O.2.6.1-e", "L.2.6.1-e") + ").",
            cfg.laje.tc_mm, k.capa_min_forma_mm, "mm", k.forma_capa_atende);
    }

    item_max("Fase 2: flexão da viga mista", "MSd x MRd da seção mista (momento positivo).",
        rel.fase2.MSd2_kNm, rel.fase2.momento_misto.MRd_VM_kNm, "kN·m", rel.fase2.aprovado_flexao);
    rel.itens.back().taxa_utilizacao = rel.fase2.taxa_flexao;
    item_max("Fase 2: cortante", "VSd x VRd; a força cortante é resistida só pela alma do perfil.",
        rel.fase2.VSd2_kN, rel.fase2.cortante_misto.VRd_kN, "kN", rel.fase2.aprovado_cortante);
    rel.itens.back().taxa_utilizacao = rel.fase2.taxa_cortante;

    // O.2.3.2-b / L.2.3.2-b: também exigência só da construção não escorada
    if (!cfg.geometria.escorada) {
        item_max("ELS: tensão na mesa inferior", "Superposição elástica das tensões das fases 1 e 2 em serviço.",
            rel.flechas.tensao_mesa_inferior_MPa, rel.flechas.limite_tensao_MPa, "MPa", rel.flechas.tensao_servico_atende);
    }
    item_max("ELS: flecha máxima δmáx", "δmáx = δ1 + δ2 + δ3 − δ0 (aspecto visual, Tabela B.1).",
        rel.flechas.flecha_total_mm, rel.flechas.limite_total_mm, "mm", rel.flechas.aprovado_flecha);
    rel.itens.back().taxa_utilizacao = rel.flechas.taxa_flecha_total;
    item_max("ELS: flecha após a cura δ2+δ3", "δ2 + δ3 (danos a elementos não estruturais, Tabela B.1).",
        rel.flechas.flecha_dano_mm, rel.flechas.limite_dano_mm, "mm", rel.flechas.aprovado_flecha_dano);
    rel.itens.back().taxa_utilizacao = rel.flechas.taxa_flecha_dano;

    for (const auto& item : rel.itens) {
        if (!item.aprovado) {
            rel.aprovado_global = false;
            break;
        }
    }

    return rel;
}

RelatorioVMP verificar_viga_vmp(const VigaVMP& viga) {
    RelatorioVMP rel;
    PerfilI perfil = viga.perfil;
    calcular_propriedades_secao_i(perfil);

    rel.compressao_aco = nbr8800::v2008::calcularNormalResistentePerfil(perfil, viga.aco, viga.Lb, viga.L, 1.0, 1.0);
    rel.flexao_aco = nbr8800::v2008::calcularMomentoResistentePerfil(perfil, viga.aco, viga.Lb);
    rel.cortante_aco = nbr8800::v2008::calcularCortanteResistentePerfil(perfil, viga.aco);

    return rel;
}
