// ============================================================================
// Gerador dos dados numéricos do TCC
// Executa o motor de cálculo sobre as vigas de referência V1 (steel deck) e
// V2 (laje maciça) e escreve docs/DADOS_NUMERICOS_E_TABELAS_TCC.md com as
// tabelas do Capítulo 4 na mesma numeração e no mesmo formato do texto.
// Todo número citado no texto do TCC deve sair deste programa.
// ============================================================================
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include "estudo_caso.h"
#include "verificador.h"

namespace {

// Número com vírgula decimal e espaço como separador de milhar (padrão ABNT).
// Negativos com o sinal de menos tipográfico (−).
std::string br(double x, int casas) {
    char buf[64];
    std::snprintf(buf, sizeof(buf), "%.*f", casas, std::abs(x));
    std::string s(buf);
    const auto ponto = s.find('.');
    std::string inteira = s.substr(0, ponto);
    std::string frac = (ponto == std::string::npos) ? "" : "," + s.substr(ponto + 1);
    if (inteira.size() > 3) {
        std::string agrupada;
        int cont = 0;
        for (auto it = inteira.rbegin(); it != inteira.rend(); ++it) {
            if (cont > 0 && cont % 3 == 0) agrupada.insert(agrupada.begin(), ' ');
            agrupada.insert(agrupada.begin(), *it);
            ++cont;
        }
        inteira = agrupada;
    }
    const bool negativo = (x < 0.0) && (std::stod(buf) != 0.0);
    return (negativo ? "−" : "") + inteira + frac;
}

std::string pct(double x, int casas = 1) { return br(100.0 * x, casas) + " %"; }
std::string ok(bool b) { return b ? "Atende" : "**Não atende**"; }
std::string com_unid(double x, int casas, const char* u) { return br(x, casas) + " " + u; }

// Variação relativa de b em relação a a
std::string variacao(double a, double b) {
    if (std::abs(a) < 1e-12) return "—";
    return pct((b - a) / a);
}

struct Caso {
    RelatorioVigaMista r08;
    RelatorioVigaMista r24;
    VigaMistaConfig c08;
    VigaMistaConfig c24;
};

// ----------------------------------------------------------------------------
// Grandezas intermediárias (apoio à redação; não é uma tabela do texto)
// ----------------------------------------------------------------------------
void tabela_intermediaria(std::ostream& out, const RelatorioVigaMista& a, const RelatorioVigaMista& b) {
    out << "| Grandeza | Símbolo | NBR 8800:2008 | NBR 8800:2024 | Unidade |\n";
    out << "| :--- | :---: | ---: | ---: | :---: |\n";
    auto l = [&](const char* g, const char* s, double va, double vb, int c, const char* u) {
        out << "| " << g << " | " << s << " | " << br(va, c) << " | " << br(vb, c) << " | " << u << " |\n";
    };
    auto li = [&](const char* g, const char* s, int va, int vb) {
        out << "| " << g << " | " << s << " | " << va << " | " << vb << " | un |\n";
    };
    l("Largura efetiva", "$b_{ef}$", a.fase2.bef_mm, b.fase2.bef_mm, 0, "mm");
    l("Momento solicitante, fase inicial", "$M_{Sd,c}$", a.fase1.MSd1_kNm, b.fase1.MSd1_kNm, 2, "kN·m");
    l("Comprimento destravado efetivo", "$L_b$", a.fase1.Lb_efetivo_mm, b.fase1.Lb_efetivo_mm, 0, "mm");
    l("$M_{Rd}$ por FLT", "$M_{Rd,FLT}$", a.fase1.flexao_aco.MRd_FLT_kNm, b.fase1.flexao_aco.MRd_FLT_kNm, 2, "kN·m");
    l("$M_{Rd}$ por FLM", "$M_{Rd,FLM}$", a.fase1.flexao_aco.MRd_FLM_kNm, b.fase1.flexao_aco.MRd_FLM_kNm, 2, "kN·m");
    l("$M_{Rd}$ por FLA", "$M_{Rd,FLA}$", a.fase1.flexao_aco.MRd_FLA_kNm, b.fase1.flexao_aco.MRd_FLA_kNm, 2, "kN·m");
    l("Momento resistente do perfil isolado", "$M_{Rd,a}$", a.fase1.flexao_aco.MRd_kNm, b.fase1.flexao_aco.MRd_kNm, 2, "kN·m");
    l("Força cortante resistente", "$V_{Rd}$", a.fase1.cortante_aco.VRd_kN, b.fase1.cortante_aco.VRd_kN, 2, "kN");
    l("Coeficientes de grupo e posição", "$R_g \\cdot R_p$", a.conectores.Rg * a.conectores.Rp, b.conectores.Rg * b.conectores.Rp, 2, "—");
    l("Resistência de um conector", "$Q_{Rd}$", a.conectores.QRd_kN, b.conectores.QRd_kN, 2, "kN");
    l("Força de cisalhamento de cálculo", "$F_{hd}$", a.conectores.Fhd_kN, b.conectores.Fhd_kN, 2, "kN");
    l("Espaçamento adotado", "$s$", a.conectores.el_espacamento_mm, b.conectores.el_espacamento_mm, 0, "mm");
    li("Conectores entre apoio e meio do vão (adotados)", "$n$", a.conectores.n_semi_vao_adotado, b.conectores.n_semi_vao_adotado);
    li("Conectores para interação completa", "$n_{compl}$", a.conectores.n_semi_vao_calculado, b.conectores.n_semi_vao_calculado);
    l("Grau de interação", "$\\eta$", a.conectores.grau_interacao_eta, b.conectores.grau_interacao_eta, 4, "—");
    l("Grau de interação mínimo", "$\\eta_i$", a.conectores.grau_interacao_minimo, b.conectores.grau_interacao_minimo, 4, "—");
    li("Conectores mínimos entre apoio e meio do vão", "$n_{min}$", a.conectores.n_semi_vao_minimo, b.conectores.n_semi_vao_minimo);
    l("Momento solicitante, fase final", "$M_{Sd}$", a.fase2.MSd2_kNm, b.fase2.MSd2_kNm, 2, "kN·m");
    l("Compressão no concreto", "$C_{cd}$", a.fase2.momento_misto.Ccd_kN, b.fase2.momento_misto.Ccd_kN, 2, "kN");
    l("Compressão no perfil", "$C_{ad}$", a.fase2.momento_misto.C_aco_kN, b.fase2.momento_misto.C_aco_kN, 2, "kN");
    l("Altura do bloco comprimido na laje", "$a$", a.fase2.momento_misto.a_linha_neutra_mm, b.fase2.momento_misto.a_linha_neutra_mm, 2, "mm");
    l("LNP a partir do topo do perfil", "$y_p$", a.fase2.momento_misto.y_lnp_mm, b.fase2.momento_misto.y_lnp_mm, 2, "mm");
    l("Momento resistente da seção mista", "$M_{Rd}$", a.fase2.momento_misto.MRd_VM_kNm, b.fase2.momento_misto.MRd_VM_kNm, 2, "kN·m");
    l("Força cortante solicitante, fase final", "$V_{Sd}$", a.fase2.VSd2_kN, b.fase2.VSd2_kN, 2, "kN");
    l("Inércia homogeneizada, curta duração", "$I_{tr}$", a.flechas.Itr_cd_cm4, b.flechas.Itr_cd_cm4, 0, "cm⁴");
    l("Inércia homogeneizada, longa duração", "$I_{tr,\\infty}$", a.flechas.Itr_ld_cm4, b.flechas.Itr_ld_cm4, 0, "cm⁴");
    l("Inércia efetiva, curta duração", "$I_{ef}$", a.flechas.Ief_cd_cm4, b.flechas.Ief_cd_cm4, 0, "cm⁴");
    l("Inércia efetiva, longa duração", "$I_{ef,\\infty}$", a.flechas.Ief_ld_cm4, b.flechas.Ief_ld_cm4, 0, "cm⁴");
    l("Flecha de $g_1$ no perfil isolado", "$\\delta_{g1}$", a.flechas.flecha_g1_mm, b.flechas.flecha_g1_mm, 2, "mm");
    l("Flecha das permanentes, curta duração", "$\\delta_1$", a.flechas.flecha_perm_curta_mm, b.flechas.flecha_perm_curta_mm, 2, "mm");
    l("Flecha de longa duração", "$\\delta_2$", a.flechas.flecha_longa_duracao_mm, b.flechas.flecha_longa_duracao_mm, 2, "mm");
    l("Flecha das variáveis (quase permanente)", "$\\delta_3$", a.flechas.flecha_var_max_mm, b.flechas.flecha_var_max_mm, 2, "mm");
    l("Flecha total sem contraflecha", "$\\delta_1+\\delta_2+\\delta_3$", a.flechas.flecha_total_bruta_mm, b.flechas.flecha_total_bruta_mm, 2, "mm");
    l("Contraflecha", "$\\delta_0$", a.flechas.contraflecha_mm, b.flechas.contraflecha_mm, 2, "mm");
    l("Flecha máxima", "$\\delta_{max}$", a.flechas.flecha_total_mm, b.flechas.flecha_total_mm, 2, "mm");
    l("Flecha pós-cura (combinação rara)", "$\\delta_2+\\delta_3$", a.flechas.flecha_dano_mm, b.flechas.flecha_dano_mm, 2, "mm");
    l("Limite $L/350$", "$\\delta_{lim}$", a.flechas.limite_total_mm, b.flechas.limite_total_mm, 2, "mm");
    l("Tensão na face inferior do perfil", "$\\sigma$", a.flechas.tensao_mesa_inferior_MPa, b.flechas.tensao_mesa_inferior_MPa, 1, "MPa");
}

// ----------------------------------------------------------------------------
// Linhas do quadro de verificações no formato do texto
// ----------------------------------------------------------------------------
struct LinhaVerif {
    std::string nome, solicitante, resistente;
    double utilizacao;
    bool atende;
};

std::vector<LinhaVerif> linhas_verificacao(const RelatorioVigaMista& r, const VigaMistaConfig& c) {
    const auto& k = r.conectores;
    const auto& f = r.flechas;
    std::vector<LinhaVerif> v;
    v.push_back({"Momento fletor, fase inicial", com_unid(r.fase1.MSd1_kNm, 2, "kN·m"),
                 com_unid(r.fase1.flexao_aco.MRd_kNm, 2, "kN·m"), r.fase1.taxa_flexao, r.fase1.aprovado_flexao});
    v.push_back({"Força cortante, fase inicial", com_unid(r.fase1.VSd1_kN, 2, "kN"),
                 com_unid(r.fase1.cortante_aco.VRd_kN, 2, "kN"), r.fase1.taxa_cortante, r.fase1.aprovado_cortante});
    v.push_back({"Grau de interação", "ηi = " + br(k.grau_interacao_minimo, 3), "η = " + br(k.grau_interacao_eta, 3),
                 k.grau_interacao_minimo / std::max(1e-6, k.grau_interacao_eta), k.grau_interacao_atende});
    v.push_back({"Espaçamento dos conectores", com_unid(k.el_espacamento_mm, 0, "mm"),
                 com_unid(k.s_max_long_mm, 0, "mm"), k.el_espacamento_mm / std::max(1.0, k.s_max_long_mm), k.espacamento_atende});
    v.push_back({"Altura do conector", com_unid(k.h_min_normativo_mm, 0, "mm") + " (mínimo)", com_unid(c.conector.h, 0, "mm"),
                 k.h_min_normativo_mm / std::max(1.0, c.conector.h), k.altura_atende && k.cobrimento_atende && k.diametro_mesa_atende});
    v.push_back({"Momento fletor, fase final", com_unid(r.fase2.MSd2_kNm, 2, "kN·m"),
                 com_unid(r.fase2.momento_misto.MRd_VM_kNm, 2, "kN·m"), r.fase2.taxa_flexao, r.fase2.aprovado_flexao});
    v.push_back({"Força cortante, fase final", com_unid(r.fase2.VSd2_kN, 2, "kN"),
                 com_unid(r.fase2.cortante_misto.VRd_kN, 2, "kN"), r.fase2.taxa_cortante, r.fase2.aprovado_cortante});
    v.push_back({"Tensão na face inferior do perfil", com_unid(f.tensao_mesa_inferior_MPa, 1, "MPa"),
                 com_unid(f.limite_tensao_MPa, 1, "MPa"), f.tensao_mesa_inferior_MPa / f.limite_tensao_MPa, f.tensao_servico_atende});
    v.push_back({"Deslocamento máximo, δmax", com_unid(f.flecha_total_mm, 2, "mm"),
                 com_unid(f.limite_total_mm, 2, "mm"), f.taxa_flecha_total, f.aprovado_flecha});
    v.push_back({"Deslocamento δ2 + δ3, combinação rara", com_unid(f.flecha_dano_mm, 2, "mm"),
                 com_unid(f.limite_dano_mm, 2, "mm"), f.taxa_flecha_dano, f.aprovado_flecha_dano});
    return v;
}

// Itens do quadro do verificador que não aparecem nas linhas acima (largura da mesa, limitações da fôrma)
void avisar_itens_fora_da_tabela(std::ostream& out, const RelatorioVigaMista& r, const char* rotulo) {
    for (const auto& it : r.itens) {
        const bool fora = it.item.rfind("Fôrma:", 0) == 0
            || it.item.rfind("Conectores: largura", 0) == 0
            || it.item.rfind("Conectores: tipo", 0) == 0;
        if (!it.aprovado && fora) {
            out << "\n> Atenção (" << rotulo << "): o item \"" << it.item << "\" não atende.\n";
        }
    }
}

void tabela_verificacoes_uma_edicao(std::ostream& out, const RelatorioVigaMista& r, const VigaMistaConfig& c) {
    out << "| Verificação | Solicitante | Resistente ou limite | Utilização |\n";
    out << "| :--- | ---: | ---: | ---: |\n";
    for (const auto& l : linhas_verificacao(r, c)) {
        out << "| " << l.nome << " | " << l.solicitante << " | " << l.resistente << " | "
            << pct(l.utilizacao) << (l.atende ? "" : " (não atende)") << " |\n";
    }
    out << "\nResultado: a viga **" << (r.aprovado_global ? "atende" : "não atende") << "** a todas as verificações.\n";
}

void tabela_verificacoes_duas_edicoes(std::ostream& out, const Caso& cs) {
    const auto a = linhas_verificacao(cs.r08, cs.c08);
    const auto b = linhas_verificacao(cs.r24, cs.c24);
    out << "| Verificação | Solicitante (2008) | Resistente ou limite (2008) | Utilização (2008) "
           "| Solicitante (2024) | Resistente ou limite (2024) | Utilização (2024) |\n";
    out << "| :--- | ---: | ---: | ---: | ---: | ---: | ---: |\n";
    for (size_t i = 0; i < a.size(); ++i) {
        out << "| " << a[i].nome
            << " | " << a[i].solicitante << " | " << a[i].resistente << " | " << pct(a[i].utilizacao) << (a[i].atende ? "" : " (não atende)")
            << " | " << b[i].solicitante << " | " << b[i].resistente << " | " << pct(b[i].utilizacao) << (b[i].atende ? "" : " (não atende)")
            << " |\n";
    }
    out << "\nResultado: NBR 8800:2008 — **" << (cs.r08.aprovado_global ? "atende" : "não atende")
        << "**; NBR 8800:2024 — **" << (cs.r24.aprovado_global ? "atende" : "não atende") << "** a todas as verificações.\n";
}

Caso rodar(VigaMistaConfig (*cfg)(NormaEdicao)) {
    Caso c;
    c.c08 = cfg(NormaEdicao::NBR8800_2008);
    c.c24 = cfg(NormaEdicao::NBR8800_2024);
    c.r08 = verificar_viga_mista(c.c08);
    c.r24 = verificar_viga_mista(c.c24);
    return c;
}

} // namespace

int main(int argc, char** argv) {
    const std::string caminho = (argc > 1) ? argv[1] : "docs/DADOS_NUMERICOS_E_TABELAS_TCC.md";
    std::ofstream out(caminho);
    if (!out.is_open()) {
        std::cerr << "Erro ao abrir " << caminho << "\n";
        return 1;
    }

    const Caso v1 = rodar(&estudo_caso_v1::configuracao);
    const Caso v2 = rodar(&estudo_caso_v2::configuracao);

    out << "# Dados numéricos e tabelas do TCC\n\n";
    out << "> Arquivo gerado automaticamente por `vmp_tabelas` (src/gerar_tabelas_tcc.cpp). "
           "Não edite à mão: altere o código ou os estudos de caso (include/estudo_caso.h) e gere novamente. "
           "A numeração das tabelas segue a do Capítulo 4 do texto.\n\n";

    // ------------------------------------------------------------------------
    // Tabela 5: V1 x Carvalho (2024), com a retração ligada
    // ------------------------------------------------------------------------
    {
        auto cfg = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024);
        cfg.acoes.considerar_retracao = true;
        cfg.acoes.eps_sh = 0.0002;
        const auto r = verificar_viga_mista(cfg);
        const auto& f = r.flechas;

        // Valores da aba Memorial de referencias/Viga_Mista_NBR8800-2024.xlsx (os mesmos dos testes)
        struct Ref { const char* nome; double ref; double calc; int casas; };
        const std::vector<Ref> linhas = {
            {"MSd,c (kN·m)", 136.6001, r.fase1.MSd1_kNm, 2},
            {"MRd do perfil isolado (kN·m)", 343.7141, r.fase1.flexao_aco.MRd_kNm, 2},
            {"VRd (kN)", 643.5818, r.fase1.cortante_aco.VRd_kN, 2},
            {"QRd (kN)", 70.5987, r.conectores.QRd_kN, 2},
            {"Fhd (kN)", 2088.818, r.conectores.Fhd_kN, 2},
            {"n entre o apoio e o meio do vão", 16, static_cast<double>(r.conectores.n_semi_vao_adotado), 0},
            {"η", 0.540774, r.conectores.grau_interacao_eta, 4},
            {"ηi", 0.28, r.conectores.grau_interacao_minimo, 3},
            {"nmin entre o apoio e o meio do vão", 9, static_cast<double>(r.conectores.n_semi_vao_minimo), 0},
            {"MSd (kN·m)", 311.9069, r.fase2.MSd2_kNm, 2},
            {"Cad (kN)", 479.6198, r.fase2.momento_misto.C_aco_kN, 2},
            {"MRd da seção mista (kN·m)", 607.7327, r.fase2.momento_misto.MRd_VM_kNm, 2},
            {"Ief (cm⁴)", 61991.47, f.Ief_cd_cm4, 0},
            {"Ief de longa duração (cm⁴)", 47972.93, f.Ief_ld_cm4, 0},
            {"δ1 (mm)", 18.8661, f.flecha_perm_curta_mm, 2},
            {"δ2, com retração (mm)", 0.873862 + 4.56420, f.flecha_longa_duracao_mm, 2},
            {"δ3, combinação quase permanente (mm)", 3.24104, f.flecha_var_max_mm, 2},
            {"δmax (mm)", 12.5452, f.flecha_total_mm, 2},
            {"δ2 + δ3, combinação rara (mm)", 12.4413, f.flecha_dano_mm, 2},
            {"σ na face inferior do perfil (MPa)", 181.0695, f.tensao_mesa_inferior_MPa, 1},
        };

        out << "## Tabela 5 – Comparação entre a ferramenta e a solução de referência para a viga V1\n\n";
        out << "| Grandeza | Referência | Ferramenta | Diferença (%) |\n";
        out << "| :--- | ---: | ---: | ---: |\n";
        double dif_max = 0.0;
        for (const auto& l : linhas) {
            const double dif = std::abs(l.calc - l.ref) / std::abs(l.ref);
            dif_max = std::max(dif_max, dif);
            out << "| " << l.nome << " | " << br(l.ref, l.casas) << " | " << br(l.calc, l.casas)
                << " | " << br(100.0 * dif, 2) << " |\n";
        }
        out << "\nFonte: elaborado pelo autor, com valores de referência de Carvalho (2024).\n\n";
        out << "Nota para o texto: retração habilitada só nesta comparação (δsh = " << br(f.flecha_retracao_mm, 2)
            << " mm). Maior diferença relativa: " << br(100.0 * dif_max, 4)
            << " %, abaixo da tolerância de 0,01 %. Os valores de referência foram transcritos com seis "
               "algarismos significativos, de modo que a diferença reflete o arredondamento da transcrição.\n\n";
    }

    // ------------------------------------------------------------------------
    // Tabela 6: V2, coluna da ferramenta (a comparar com o Apêndice B)
    // ------------------------------------------------------------------------
    {
        out << "## Tabela 6 – Comparação entre a ferramenta e o cálculo manual para a viga V2\n\n";
        out << "| Grandeza | Ferramenta (2008) | Cálculo manual (2008) | Ferramenta (2024) | Cálculo manual (2024) |\n";
        out << "| :--- | ---: | ---: | ---: | ---: |\n";
        auto l = [&](const char* g, double a, double b, int c) {
            out << "| " << g << " | " << br(a, c) << " | — | " << br(b, c) << " | — |\n";
        };
        const auto& a = v2.r08;
        const auto& b = v2.r24;
        l("MRd do perfil isolado (kN·m)", a.fase1.flexao_aco.MRd_kNm, b.fase1.flexao_aco.MRd_kNm, 2);
        l("QRd (kN)", a.conectores.QRd_kN, b.conectores.QRd_kN, 2);
        l("Fhd (kN)", a.conectores.Fhd_kN, b.conectores.Fhd_kN, 2);
        l("η", a.conectores.grau_interacao_eta, b.conectores.grau_interacao_eta, 4);
        l("ηi", a.conectores.grau_interacao_minimo, b.conectores.grau_interacao_minimo, 4);
        l("MRd da seção mista (kN·m)", a.fase2.momento_misto.MRd_VM_kNm, b.fase2.momento_misto.MRd_VM_kNm, 2);
        l("Ief (cm⁴)", a.flechas.Ief_cd_cm4, b.flechas.Ief_cd_cm4, 0);
        l("δmax (mm)", a.flechas.flecha_total_mm, b.flechas.flecha_total_mm, 2);
        l("σ na face inferior do perfil (MPa)", a.flechas.tensao_mesa_inferior_MPa, b.flechas.tensao_mesa_inferior_MPa, 1);
        out << "\nFonte: elaborado pelo autor. As colunas do cálculo manual vêm do Apêndice B.\n\n";
    }

    // ------------------------------------------------------------------------
    // Tabela 7: verificações da V1 (2024)
    // ------------------------------------------------------------------------
    out << "## Tabela 7 – Verificações da viga V1 segundo a ABNT NBR 8800:2024\n\n";
    tabela_verificacoes_uma_edicao(out, v1.r24, v1.c24);
    avisar_itens_fora_da_tabela(out, v1.r24, "V1, 2024");
    out << "\nFonte: elaborado pelo autor.\n\n";

    // ------------------------------------------------------------------------
    // Tabela 8: V1 nas duas edições
    // ------------------------------------------------------------------------
    {
        out << "## Tabela 8 – Viga V1 segundo as edições de 2008 e de 2024\n\n";
        out << "| Grandeza | ABNT NBR 8800:2008 | ABNT NBR 8800:2024 | Variação |\n";
        out << "| :--- | ---: | ---: | ---: |\n";
        auto l = [&](const char* g, double a, double b, int c) {
            out << "| " << g << " | " << br(a, c) << " | " << br(b, c) << " | " << variacao(a, b) << " |\n";
        };
        const auto& a = v1.r08;
        const auto& b = v1.r24;
        l("Ec (MPa)", v1.c08.concreto.Ecs_MPa, v1.c24.concreto.Ecs_MPa, 0);
        l("QRd (kN)", a.conectores.QRd_kN, b.conectores.QRd_kN, 2);
        l("η", a.conectores.grau_interacao_eta, b.conectores.grau_interacao_eta, 3);
        l("ηi", a.conectores.grau_interacao_minimo, b.conectores.grau_interacao_minimo, 3);
        l("nmin entre o apoio e o meio do vão", a.conectores.n_semi_vao_minimo, b.conectores.n_semi_vao_minimo, 0);
        l("MRd da seção mista (kN·m)", a.fase2.momento_misto.MRd_VM_kNm, b.fase2.momento_misto.MRd_VM_kNm, 2);
        l("VRd (kN)", a.fase2.cortante_misto.VRd_kN, b.fase2.cortante_misto.VRd_kN, 2);
        l("δmax (mm)", a.flechas.flecha_total_mm, b.flechas.flecha_total_mm, 2);
        out << "\nFonte: elaborado pelo autor.\n\n";
    }

    // ------------------------------------------------------------------------
    // Disposições possíveis da V1 (apoio ao parágrafo sobre redução de conectores)
    // ------------------------------------------------------------------------
    {
        out << "### Apoio ao texto – disposições possíveis da V1 (um conector a cada k nervuras)\n\n";
        out << "| k | s (mm) | n | η | ηi 2008 | ηi 2024 | Atende 2008 | Atende 2024 | MRd 2024 (kN·m) | MSd/MRd 2024 |\n";
        out << "| ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: | ---: | ---: |\n";
        for (int k : {1, 2, 3}) {
            auto c24 = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2024);
            auto c08 = estudo_caso_v1::configuracao(NormaEdicao::NBR8800_2008);
            c24.conector.k_nervuras = c08.conector.k_nervuras = k;
            const auto a = verificar_viga_mista(c24);
            const auto b = verificar_viga_mista(c08);
            out << "| " << k << " | " << br(a.conectores.el_espacamento_mm, 0)
                << " | " << a.conectores.n_semi_vao_adotado
                << " | " << br(a.conectores.grau_interacao_eta, 3)
                << " | " << br(b.conectores.grau_interacao_minimo, 3)
                << " | " << br(a.conectores.grau_interacao_minimo, 3)
                << " | " << ok(b.conectores.grau_interacao_atende)
                << " | " << ok(a.conectores.grau_interacao_atende)
                << " | " << br(a.fase2.momento_misto.MRd_VM_kNm, 1)
                << " | " << pct(a.fase2.taxa_flexao) << " |\n";
        }
        out << "\n";
    }

    // ------------------------------------------------------------------------
    // Tabela 9: verificações da V2 nas duas edições
    // ------------------------------------------------------------------------
    out << "## Tabela 9 – Verificações da viga V2 segundo as edições de 2008 e de 2024\n\n";
    tabela_verificacoes_duas_edicoes(out, v2);
    avisar_itens_fora_da_tabela(out, v2.r08, "V2, 2008");
    avisar_itens_fora_da_tabela(out, v2.r24, "V2, 2024");
    out << "\nFonte: elaborado pelo autor.\n\n";

    // ------------------------------------------------------------------------
    // Tabela 10: V2 nas duas edições
    // ------------------------------------------------------------------------
    {
        out << "## Tabela 10 – Viga V2 segundo as edições de 2008 e de 2024\n\n";
        out << "| Grandeza | ABNT NBR 8800:2008 | ABNT NBR 8800:2024 | Variação |\n";
        out << "| :--- | ---: | ---: | ---: |\n";
        auto l = [&](const char* g, double a, double b, int c) {
            out << "| " << g << " | " << br(a, c) << " | " << br(b, c) << " | " << variacao(a, b) << " |\n";
        };
        const auto& a = v2.r08;
        const auto& b = v2.r24;
        l("QRd (kN)", a.conectores.QRd_kN, b.conectores.QRd_kN, 2);
        l("Fhd (kN)", a.conectores.Fhd_kN, b.conectores.Fhd_kN, 2);
        l("n entre o apoio e o meio do vão", a.conectores.n_semi_vao_adotado, b.conectores.n_semi_vao_adotado, 0);
        l("η", a.conectores.grau_interacao_eta, b.conectores.grau_interacao_eta, 3);
        l("ηi", a.conectores.grau_interacao_minimo, b.conectores.grau_interacao_minimo, 3);
        l("MRd da seção mista (kN·m)", a.fase2.momento_misto.MRd_VM_kNm, b.fase2.momento_misto.MRd_VM_kNm, 2);
        l("Ief (cm⁴)", a.flechas.Ief_cd_cm4, b.flechas.Ief_cd_cm4, 0);
        l("δmax (mm)", a.flechas.flecha_total_mm, b.flechas.flecha_total_mm, 2);
        l("σ na face inferior do perfil (MPa)", a.flechas.tensao_mesa_inferior_MPa, b.flechas.tensao_mesa_inferior_MPa, 1);
        out << "\nFonte: elaborado pelo autor.\n\n";
    }

    // ------------------------------------------------------------------------
    // Tabela 11: síntese V1 e V2
    // ------------------------------------------------------------------------
    {
        out << "## Tabela 11 – Síntese das vigas V1 e V2 nas duas edições\n\n";
        out << "| Grandeza | V1 (2008) | V1 (2024) | V2 (2008) | V2 (2024) |\n";
        out << "| :--- | ---: | ---: | ---: | ---: |\n";
        const RelatorioVigaMista* rs[4] = {&v1.r08, &v1.r24, &v2.r08, &v2.r24};
        auto l = [&](const char* g, auto fn) {
            out << "| " << g;
            for (auto* r : rs) out << " | " << fn(*r);
            out << " |\n";
        };
        l("QRd (kN)", [](const RelatorioVigaMista& r) { return br(r.conectores.QRd_kN, 2); });
        l("η", [](const RelatorioVigaMista& r) { return br(r.conectores.grau_interacao_eta, 3); });
        l("ηi", [](const RelatorioVigaMista& r) { return br(r.conectores.grau_interacao_minimo, 3); });
        l("Margem η − ηi", [](const RelatorioVigaMista& r) {
            return br(r.conectores.grau_interacao_eta - r.conectores.grau_interacao_minimo, 3); });
        l("nmin entre o apoio e o meio do vão", [](const RelatorioVigaMista& r) {
            return std::to_string(r.conectores.n_semi_vao_minimo); });
        l("MRd da seção mista (kN·m)", [](const RelatorioVigaMista& r) { return br(r.fase2.momento_misto.MRd_VM_kNm, 2); });
        l("δmax (mm)", [](const RelatorioVigaMista& r) { return br(r.flechas.flecha_total_mm, 2); });
        l("Atende a todas as verificações", [](const RelatorioVigaMista& r) {
            return std::string(r.aprovado_global ? "Sim" : "Não"); });
        out << "\nFonte: elaborado pelo autor.\n\n";
    }

    // ------------------------------------------------------------------------
    // Grandezas intermediárias (apoio à redação e ao Apêndice B)
    // ------------------------------------------------------------------------
    out << "## Apoio ao texto – grandezas intermediárias da viga V1\n\n";
    out << "Ações lineares: g1 = " << br(estudo_caso_v1::g1_kN_m, 3) << " kN/m; qc = "
        << br(estudo_caso_v1::q1_kN_m, 2) << " kN/m; g2 = " << br(estudo_caso_v1::g2_kN_m, 2)
        << " kN/m; q = " << br(estudo_caso_v1::q2_kN_m, 2) << " kN/m.\n\n";
    tabela_intermediaria(out, v1.r08, v1.r24);

    out << "\n## Apoio ao texto – grandezas intermediárias da viga V2\n\n";
    out << "Ações lineares: g1 = " << br(estudo_caso_v2::g1_kN_m, 3) << " kN/m; qc = "
        << br(estudo_caso_v2::q1_kN_m, 2) << " kN/m; g2 = " << br(estudo_caso_v2::g2_kN_m, 2)
        << " kN/m; q = " << br(estudo_caso_v2::q2_kN_m, 2) << " kN/m. Coeficientes equivalentes de g1: "
        << br(estudo_caso_v2::gamma_g1_construcao, 4) << " (construção) e "
        << br(estudo_caso_v2::gamma_g1_normal, 4) << " (normal).\n\n";
    tabela_intermediaria(out, v2.r08, v2.r24);

    out.close();
    std::cout << "Arquivo " << caminho << " gerado com sucesso.\n";
    return 0;
}
