#pragma once
#include "modelos.h"
#include "catalogo_completo.h"
#include <string>
#include <vector>

namespace nbr6120 {

// ----------------------------------------------------------------------------
// 1. Uso e Sobrecarga Variável (NBR 6120:2019 Tabela 10 & NBR 8800:2024 Tabela 2)
// ----------------------------------------------------------------------------
struct ItemUsoOcupacao {
    const char* descricao;
    double q_kN_m2;
    char categoria_psi; // 'R', 'C' ou 'A'
};

inline const std::vector<ItemUsoOcupacao>& obter_tabela_ocupacoes() {
    static const std::vector<ItemUsoOcupacao> tabela = {
        { "Edif. comerciais/escritórios – Salas de uso geral e sanitários", 2.50, 'C' },
        { "Edif. comerciais/escritórios – Corredores de uso comum", 3.00, 'C' },
        { "Edif. comerciais/escritórios – Call center", 3.00, 'C' },
        { "Edif. comerciais/escritórios – Regiões de arquivos deslizantes", 5.00, 'A' },
        { "Edif. residenciais – Dormitórios, sala, copa, cozinha", 1.50, 'R' },
        { "Edif. residenciais – Corredores de uso comum / Salão de festas", 3.00, 'R' },
        { "Edif. residenciais – Despensa, área de serviço e lavanderia", 2.00, 'R' },
        { "Edif. residenciais – Academia", 3.00, 'R' },
        { "Edif. residenciais – Depósitos", 3.00, 'A' },
        { "Escolas – Sala de aula / Corredores", 3.00, 'C' },
        { "Escolas – Auditório / Laboratórios", 4.00, 'C' },
        { "Hospitais – Dormitórios, enfermaria, recuperação", 2.00, 'C' },
        { "Hospitais – Salas de cirurgia / Raios X", 3.00, 'C' },
        { "Hotéis – Dormitórios", 1.50, 'C' },
        { "Hotéis – Restaurante / Corredores", 3.00, 'C' },
        { "Lojas e shopping centers – Circulações e lojas em geral", 4.00, 'C' },
        { "Lojas e shopping centers – Praça de alimentação (público)", 5.00, 'C' },
        { "Bibliotecas – Sala de leitura (sem estantes)", 3.00, 'C' },
        { "Bibliotecas – Sala com estantes de livros (até 2,2 m)", 6.00, 'A' },
        { "Garagens e estacionamentos – Veículos de passeio", 3.00, 'A' },
        { "Depósitos de uso geral (estoque até 2,5 m)", 7.50, 'A' },
        { "Coberturas – Com acesso apenas para manutenção", 1.00, 'A' },
        { "Outro (Personalizado)", 0.00, 'C' }
    };
    return tabela;
}

// ----------------------------------------------------------------------------
// 2. Divisórias sem posição definida (NBR 6120:2019 Tabela 11)
// ----------------------------------------------------------------------------
struct ItemDivisoria {
    const char* descricao;
    double q_adicional_kN_m2;
};

inline const std::vector<ItemDivisoria>& obter_tabela_divisorias() {
    static const std::vector<ItemDivisoria> tabela = {
        { "Não há divisórias sem posição definida", 0.00 },
        { "Divisórias leves com p.p. <= 1,0 kN/m", 0.50 },
        { "Divisórias com 1,0 < p.p. <= 2,0 kN/m", 0.75 },
        { "Divisórias com 2,0 < p.p. <= 3,0 kN/m", 1.00 }
    };
    return tabela;
}

// ----------------------------------------------------------------------------
// 3. Revestimentos de Piso (NBR 6120:2019 Tabela 4)
// ----------------------------------------------------------------------------
struct ItemRevestimento {
    const char* descricao;
    double peso_kN_m2;
};

inline const std::vector<ItemRevestimento>& obter_tabela_revestimentos() {
    static const std::vector<ItemRevestimento> tabela = {
        { "Nenhum", 0.00 },
        { "Revestimento residencial/comercial – 5 cm (argamassa/cerâmica)", 1.00 },
        { "Revestimento residencial/comercial – 7 cm", 1.40 },
        { "Revestimento de piso industrial – 5 cm", 1.70 },
        { "Piso elevado com placas de aço (até 30 cm)", 0.50 },
        { "Piso elevado com placas de polipropileno", 0.15 },
        { "Impermeabilização c/ manta e proteção – 10 cm", 1.80 }
    };
    return tabela;
}

// ----------------------------------------------------------------------------
// 4. Forros (NBR 6120:2019 Tabela 8)
// ----------------------------------------------------------------------------
struct ItemForro {
    const char* descricao;
    double peso_kN_m2;
};

inline const std::vector<ItemForro>& obter_tabela_forros() {
    static const std::vector<ItemForro> tabela = {
        { "Nenhum", 0.00 },
        { "Forro de gesso acartonado (drywall c/ suporte)", 0.25 },
        { "Forro de fibra mineral (c/ suporte)", 0.10 },
        { "Forro de gesso em placas", 0.15 },
        { "Forro de PVC ou placas de alumínio", 0.10 }
    };
    return tabela;
}

// ----------------------------------------------------------------------------
// 5. Instalações e Dutos Suspensos (NBR 6120:2019 Tabela 8)
// ----------------------------------------------------------------------------
struct ItemInstalacao {
    const char* descricao;
    double peso_kN_m2;
};

inline const std::vector<ItemInstalacao>& obter_tabela_instalacoes() {
    static const std::vector<ItemInstalacao> tabela = {
        { "Nenhum", 0.00 },
        { "Dutos de ar-condicionado c/ isolamento térmico", 0.30 },
        { "Dutos de ventilação s/ isolamento térmico", 0.20 },
        { "Sprinkler – rede DN até 65 mm", 0.10 },
        { "Sprinkler – rede DN até 80 mm", 0.15 }
    };
    return tabela;
}

// ----------------------------------------------------------------------------
// 6. Alvenarias e Paredes sobre a Viga (NBR 6120:2019 Tabelas 2 e 3)
// ----------------------------------------------------------------------------
struct ItemParede {
    const char* descricao;
    double peso_kN_m2_parede;
};

inline const std::vector<ItemParede>& obter_tabela_paredes() {
    static const std::vector<ItemParede> tabela = {
        { "Nenhuma parede sobre a viga", 0.00 },
        { "Bloco cerâmico vazado 9 cm – revest. 1 cm/face", 1.10 },
        { "Bloco cerâmico vazado 9 cm – revest. 2 cm/face", 1.60 },
        { "Bloco cerâmico vazado 11,5 cm – revest. 2 cm/face", 1.70 },
        { "Bloco cerâmico vazado 14 cm – revest. 1 cm/face", 1.50 },
        { "Bloco cerâmico vazado 14 cm – revest. 2 cm/face", 1.90 },
        { "Bloco de concreto vazado 14 cm – revest. 2 cm/face", 2.20 },
        { "Bloco de concreto vazado 19 cm – revest. 2 cm/face", 2.60 },
        { "Concreto celular autoclavado 10 cm", 1.00 },
        { "Drywall leve (chapas duplas + lã mineral)", 0.50 }
    };
    return tabela;
}

// ----------------------------------------------------------------------------
// Ajudante opcional: compõe g2 e q2 (por área) a partir das tabelas acima.
// Não altera a viga: o resultado só preenche os campos que o usuário informa.
// ----------------------------------------------------------------------------
struct AssistenteCargasConfig {
    int idx_ocupacao = 0;
    double q_custom_kN_m2 = 2.50;

    int idx_divisoria = 2;    // 0,75 kN/m² (escritório)
    int idx_revestimento = 1; // 1,00 kN/m²
    int idx_forro = 1;        // 0,25 kN/m²
    int idx_instalacao = 1;   // 0,30 kN/m²
    double contrapiso_espessura_cm = 0.0; // 0,20 kN/m² por cm
    double outras_permanentes_area_kN_m2 = 0.0;

    int idx_parede = 0;
    double altura_parede_m = 2.80;
};

struct ComposicaoNBR6120 {
    double g_revestimento_kN_m2 = 0.0;
    double g_forro_kN_m2 = 0.0;
    double g_instalacoes_kN_m2 = 0.0;
    double g_contrapiso_kN_m2 = 0.0;
    double g2_kN_m2 = 0.0;          // permanentes pós-cura por área
    double g2_linear_kN_m = 0.0;    // parede apoiada sobre a viga
    double q_uso_kN_m2 = 0.0;
    double q_div_kN_m2 = 0.0;
    double q2_kN_m2 = 0.0;          // uso + divisórias
    char categoria_psi = 'C';
};

template <class T>
inline const T* item_seguro(const std::vector<T>& v, int i) {
    return (i >= 0 && i < (int)v.size()) ? &v[i] : nullptr;
}

inline ComposicaoNBR6120 compor_g2_q2_nbr6120(const AssistenteCargasConfig& cfg) {
    ComposicaoNBR6120 res;
    if (auto* it = item_seguro(obter_tabela_revestimentos(), cfg.idx_revestimento)) res.g_revestimento_kN_m2 = it->peso_kN_m2;
    if (auto* it = item_seguro(obter_tabela_forros(), cfg.idx_forro)) res.g_forro_kN_m2 = it->peso_kN_m2;
    if (auto* it = item_seguro(obter_tabela_instalacoes(), cfg.idx_instalacao)) res.g_instalacoes_kN_m2 = it->peso_kN_m2;
    res.g_contrapiso_kN_m2 = cfg.contrapiso_espessura_cm * 0.20; // argamassa ~20 kN/m³
    res.g2_kN_m2 = res.g_revestimento_kN_m2 + res.g_forro_kN_m2 + res.g_instalacoes_kN_m2
                 + res.g_contrapiso_kN_m2 + cfg.outras_permanentes_area_kN_m2;
    if (auto* it = item_seguro(obter_tabela_paredes(), cfg.idx_parede)) res.g2_linear_kN_m = it->peso_kN_m2_parede * cfg.altura_parede_m;

    const auto& ocups = obter_tabela_ocupacoes();
    if (cfg.idx_ocupacao == (int)ocups.size() - 1) {
        res.q_uso_kN_m2 = cfg.q_custom_kN_m2;
    } else if (auto* it = item_seguro(ocups, cfg.idx_ocupacao)) {
        res.q_uso_kN_m2 = it->q_kN_m2;
        res.categoria_psi = it->categoria_psi;
    }
    if (auto* it = item_seguro(obter_tabela_divisorias(), cfg.idx_divisoria)) res.q_div_kN_m2 = it->q_adicional_kN_m2;
    res.q2_kN_m2 = res.q_uso_kN_m2 + res.q_div_kN_m2;
    return res;
}

} // namespace nbr6120

// ============================================================================
// Montagem das ações da viga mista
// A ferramenta calcula o que decorre da geometria escolhida (concreto da laje,
// fôrma, perfil, sobrecarga de construção e coeficientes de g1 por fase); o
// usuário informa apenas o que depende do projeto (g2 e q2).
// ============================================================================
namespace cargas {

constexpr double g_m_s2 = 9.81;  // mesmo valor da planilha de referência

// NBR 8800 (2008 e 2024), Tabela 1: ações permanentes diretas consideradas separadamente
constexpr double gamma_g_moldada_local_normal = 1.35;
constexpr double gamma_g_moldada_local_construcao = 1.25;
constexpr double gamma_g_metalica_normal = 1.25;
constexpr double gamma_g_metalica_construcao = 1.15;

struct EntradasCargas {
    double gama_concreto_kN_m3 = 25.0;   // NBR 6120, Tabela 1: concreto armado
    double q_construcao_kN_m2 = 1.00;    // sobrecarga de construção (fase inicial)
    double g2_kN_m2 = 1.55;              // permanentes após a cura, por área (usuário)
    double g2_linear_kN_m = 0.0;         // permanentes lineares sobre a viga (paredes)
    double q2_kN_m2 = 3.25;              // variável de uso, por área (usuário)
    char categoria_psi = 'C';            // NBR 8800, Tabela 2: 'R', 'C' ou 'A'
};

struct CargasViga {
    double binf_m = 0.0;

    // Parcelas por área
    double consumo_concreto_m3_m2 = 0.0;
    double g_concreto_kN_m2 = 0.0;
    double peso_forma_kg_m2 = 0.0;
    bool forma_de_catalogo = false;
    double g_forma_kN_m2 = 0.0;

    // Perfil
    double massa_perfil_kg_m = 0.0;
    bool massa_perfil_de_catalogo = false;

    // Parcelas lineares (kN/m)
    double g_concreto_kN_m = 0.0;
    double g_forma_kN_m = 0.0;
    double g_perfil_kN_m = 0.0;
    double g1_kN_m = 0.0;
    double q1_kN_m = 0.0;
    double g2_kN_m = 0.0;
    double q2_kN_m = 0.0;

    // Coeficiente equivalente de g1 em cada fase (média ponderada por componente)
    double gamma_g1_construcao = 0.0;
    double gamma_g1_normal = 0.0;

    double psi0 = 0.7, psi1 = 0.6, psi2 = 0.4;
};

inline double largura_influencia_m(const VigaMistaConfig& cfg) {
    const double b = (cfg.geometria.dist_esq_mm + cfg.geometria.dist_dir_mm) / 2000.0;
    return (b > 0.0) ? b : 1.0;
}

// Consumo de concreto por m² de laje. Steel deck: capa + nervuras (tc + hF·bF/eF),
// que reproduz a coluna de consumo do catálogo Metform.
inline double consumo_concreto_m3_m2(const Laje& laje) {
    if (laje.tipo == LAJE_STEEL_DECK && laje.eF_mm > 0.0) {
        return (laje.tc_mm + laje.hF_mm * laje.bF_mm / laje.eF_mm) / 1000.0;
    }
    return laje.tc_mm / 1000.0;
}

// Média ponderada do coeficiente de g1: concreto moldado no local x aço (perfil e fôrma).
inline double gamma_equivalente(double g_concreto, double g_aco, double gamma_concreto, double gamma_aco) {
    const double g = g_concreto + g_aco;
    return (g > 0.0) ? (gamma_concreto * g_concreto + gamma_aco * g_aco) / g : gamma_concreto;
}

// NBR 8800, Tabela 2
inline void fatores_psi(char categoria, double& psi0, double& psi1, double& psi2) {
    if (categoria == 'R') { psi0 = 0.5; psi1 = 0.4; psi2 = 0.3; }
    else if (categoria == 'A') { psi0 = 0.8; psi1 = 0.7; psi2 = 0.6; }
    else { psi0 = 0.7; psi1 = 0.6; psi2 = 0.4; }
}

inline CargasViga calcular_cargas_viga(const VigaMistaConfig& cfg, const EntradasCargas& e) {
    CargasViga r;
    r.binf_m = largura_influencia_m(cfg);

    r.consumo_concreto_m3_m2 = consumo_concreto_m3_m2(cfg.laje);
    r.g_concreto_kN_m2 = r.consumo_concreto_m3_m2 * e.gama_concreto_kN_m3;

    if (cfg.laje.tipo == LAJE_STEEL_DECK) {
        const auto pf = peso_forma_metform(cfg.laje.hF_mm, cfg.laje.tf_deck_mm);
        r.peso_forma_kg_m2 = pf.peso_kg_m2;
        r.forma_de_catalogo = pf.de_catalogo;
        r.g_forma_kN_m2 = r.peso_forma_kg_m2 * g_m_s2 / 1000.0;
    }

    r.massa_perfil_de_catalogo = cfg.perfil.massa_kg_m > 0.0;
    r.massa_perfil_kg_m = r.massa_perfil_de_catalogo ? cfg.perfil.massa_kg_m : cfg.perfil.Ag * 1e-6 * 7850.0;

    r.g_concreto_kN_m = r.g_concreto_kN_m2 * r.binf_m;
    r.g_forma_kN_m = r.g_forma_kN_m2 * r.binf_m;
    r.g_perfil_kN_m = r.massa_perfil_kg_m * g_m_s2 / 1000.0;
    r.g1_kN_m = r.g_concreto_kN_m + r.g_forma_kN_m + r.g_perfil_kN_m;
    r.q1_kN_m = e.q_construcao_kN_m2 * r.binf_m;
    r.g2_kN_m = e.g2_kN_m2 * r.binf_m + e.g2_linear_kN_m;
    r.q2_kN_m = e.q2_kN_m2 * r.binf_m;

    const double g_aco = r.g_forma_kN_m + r.g_perfil_kN_m;
    r.gamma_g1_construcao = gamma_equivalente(r.g_concreto_kN_m, g_aco,
        gamma_g_moldada_local_construcao, gamma_g_metalica_construcao);
    r.gamma_g1_normal = gamma_equivalente(r.g_concreto_kN_m, g_aco,
        gamma_g_moldada_local_normal, gamma_g_metalica_normal);

    fatores_psi(e.categoria_psi, r.psi0, r.psi1, r.psi2);
    return r;
}

// Copia para a configuração as ações e os coeficientes que a ferramenta calcula.
// gamma_q1, gamma_g2 e gamma_q2 continuam sendo escolha do usuário.
inline void aplicar_cargas(VigaMistaConfig& cfg, const CargasViga& r) {
    cfg.acoes.g1_kN_m = r.g1_kN_m;
    cfg.acoes.q1_kN_m = r.q1_kN_m;
    cfg.acoes.g2_kN_m = r.g2_kN_m;
    cfg.acoes.q2_kN_m = r.q2_kN_m;
    cfg.acoes.gamma_g1 = r.gamma_g1_construcao;
    cfg.acoes.gamma_g1_fase2 = r.gamma_g1_normal;
    cfg.acoes.psi1 = r.psi1;
    cfg.acoes.psi2 = r.psi2;
}

} // namespace cargas
