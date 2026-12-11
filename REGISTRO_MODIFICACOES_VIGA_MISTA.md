# Registro de Modificações e Inclusões - Módulo Viga Mista (NBR 8800)

Este documento registra todas as alterações, inclusões e extensões de código realizadas no repositório para viabilizar o dimensionamento completo (ELU e ELS) de **Vigas Mistas de Aço e Concreto** (sem protensão) conforme a **ABNT NBR 8800:2024** e **ABNT NBR 8800:2008**.

---

## [2026-11-22] - Versão 1.0 do Dimensionamento de Vigas Mistas

### 1. Arquitetura e Modelos de Dados
- **Criado:** `include/modelos_viga_mista.h`
  - Estruturas de dados agnósticas de protensão encapsuladas no namespace `viga_mista`:
    - `NormaEdicao` (enum: `NBR8800_2008`, `NBR8800_2024`).
    - `TipoLajeMista` (enum: `MACICA`, `STEEL_DECK`).
    - `OrientacaoDeck` (enum: `PERPENDICULAR_A_VIGA`, `PARALELA_A_VIGA`).
    - `DadosLaje`: espessura total $t_c$, geometria da chapa trapezoidal ($h_F, b_F, e_F$), espessura $t_f$ e orientação.
    - `DadosStudBolt`: diâmetro $d_{cs}$, altura $h_{cs}$, tensão $f_u$, conectores por linha/nervura, coeficientes $R_g$ e $R_p$.
    - `GeometriaVigaMista`: vão $L$, comprimento destravado $L_b$, distâncias às vigas adjacentes / balanço de borda, flag `eh_viga_borda` e tipo `escorada`.
    - `AcoesPiso`: cargas de Fase 1 construtiva ($g_1, q_1$) e Fase 2 de serviço ($g_2, q_2$), coeficientes de combinação ($\gamma_{g1}, \gamma_{q1}, \gamma_{g2}, \gamma_{q2}, \psi_1, \psi_2, \psi_{vib}$) e ocupação do piso.
    - `VigaMistaConfig`: agregação completa de entrada de dados para uma viga mista.

- **Modificado:** `include/catalogo.h`
  - Adicionado perfil laminado `perfil_w360x51()` padronizado Gerdau com propriedades geométricas completas ($d = 355\text{ mm}$, $b_f = 171\text{ mm}$, $t_f = 11.6\text{ mm}$, $t_w = 7.2\text{ mm}$, $A_g = 63.56\text{ cm}^2$, $I_x = 14222\text{ cm}^4$, $W_x = 801.2\text{ cm}^3$, $Z_x = 897.4\text{ cm}^3$, $I_y = 967\text{ cm}^4$, $I_t = 22.1\text{ cm}^4$, $C_w = 2.85\times 10^{11}\text{ mm}^6$).

---

### 2. Motor Normativo de Cálculo
- **Criado:** `include/rotinas_viga_mista.h` e `src/rotinas_viga_mista.cpp`
  - **Largura Efetiva ($b_{ef}$) e Largura de Influência ($b_{inf}$):**
    - Automação conforme NBR 8800:2024 L.6.2 para vigas centrais e de borda.
  - **Fase 1 (Perfil de Aço Isolado - ELU):**
    - Ações e combinações construtivas ($M_{Sd1}, V_{Sd1}$).
    - Flambagem lateral com torção (FLT) suportando NBR 8800:2024 Anexo D ($\lambda_{LT} = \sqrt{M_{pl}/M_{cr}}$ e curva $\chi_{LT}$) e NBR 8800:2008.
    - Flambagens locais da mesa (FLM) e da alma (FLA).
    - Esforço cortante resistente com $k_v = 5.34$ (2024) ou $k_v = 5.00$ (2008).
  - **Conexão de Cisalhamento Stud Bolt (ELU):**
    - Resistência de cálculo do pino $Q_{Rd} = \min(Q_{Rd1}, Q_{Rd2})$ para laje maciça e steel deck.
    - Determinação automática de $R_g$ e $R_p$ para nervuras perpendiculares ou paralelas.
    - Força horizontal rasante na interface $F_{hd} = \min(A_a f_{yd}, 0.85 \eta_c f_{cd} b_{ef} t_c)$.
    - Quantidade necessária por semi-vão e total, espaçamento uniforme $s$, limites normativos ($6d \le s \le s_{max}$) e grau de interação $\eta \ge \eta_{min}$.
  - **Fase 2 (Seção Mista - ELU):**
    - Combinação de ações de uso ($M_{Sd2}, V_{Sd2}$).
    - Momento resistente positivo plástico $M_{Rd}$ considerando interação completa ou parcial ($\eta < 1.0$) conforme NBR 8800:2024 L.6.3.1.1-c.
    - Verificação de tensões nominais em serviço na mesa inferior para construção não escorada conforme NBR 8800:2024 L.6.3.2 ($\frac{M_{Ga,S}}{W_a} + \frac{M_{L,S}}{W_{ef}} \le f_y$).
    - Força cortante resistente da alma de aço na fase mista.
  - **Armadura de Costura contra Fendilhamento (ELU):**
    - Cisalhamento longitudinal na interface $\nu_{Sd}$ conforme NBR 8800:2024 L.5.3, verificação de esmagamento de bielas ($\nu_{Rd,max}$) e área de aço transversal necessária $A_{sf} / s$ ($\text{cm}^2/\text{m}$).
  - **ELS - Deformações / Flechas com Fluência:**
    - Razão modular de curta ($n = E_a/E_{cs}$) e longa duração ($n_{ld} = 3n$).
    - Posição da linha neutra elástica e momentos de inércia homogeneizados ($I_{tr,cd}$, $I_{tr,ld}$) e efetivos com interação parcial ($I_{ef,cd}, I_{ef,ld}$).
    - Parcelas de flecha: $\delta_{fase1}$ (perfil isolado sob $g_1 + q_1$), $\delta_{perm,ld}$ (permanentes pós-cura com fluência), $\delta_{var,cd}$ e $\delta_{var,ld}$ (parcela quase-permanente com fluência $\psi_2$).
    - Flecha total e flecha ativa pós-cura frente aos limites normativos ($L/250, L/350, L/500$).
  - **ELS - Conforto e Vibração do Piso (NBR 8800:2024 Anexo I):**
    - Módulo de elasticidade dinâmico do concreto ($E_{c,din} = 38000\text{ MPa}$), razão $n_{din}$ e inércia dinâmica $I_{ef,din}$.
    - Rigidez transversal e flexibilidade da laje $I_s = \frac{t_c^3}{12 n_{din}}$ e $\delta_{laje}$.
    - Flecha dinâmica total $\delta_{vib} = \delta_{viga} + \delta_{laje}$.
    - Frequência natural fundamental $f_0 = \frac{18}{\sqrt{\delta_{vib}}}\text{ Hz}$.
    - Massa modal Modo A ($M_A$) e largura colaborante do piso ($B_b$).
    - Aceleração de pico $a_p = \frac{0.55 P_0 e^{-0.35 f_0}}{2 M_A \beta}$ comparada com o limite normativo $a_{p,lim}$ para a categoria de ocupação.
  - **Verificador Consolidado:**
    - Função `verificar_viga_mista(cfg)` gerando relatório estruturado com taxa de utilização ($Solicitante / Resistente$) e status APROVADO / NÃO ATENDE para cada estado limite.

---

### 3. Interface Gráfica Interativa (Raylib + Dear ImGui)
- **Modificado:** `gui/app_gui.cpp`
  - **Repensada a UI/UX (User Interface / User Experience):**
    - **Tipografia e Escala:** `FontGlobalScale = 1.18f` aumentado para proporcionar leitura confortável e nítida de parâmetros e valores numéricos em monitores de alta resolução.
    - **Tema Moderno "Slate / Dark Blue":** paleta de cores escura profissional estilo software CAD/BIM de engenharia com cantos arredondados (`Rounding = 6.0f ~ 8.0f`) e espaçamentos internos ampliados.
    - **Layout Fluido e Responsivo:** dimensionamento dinâmico baseado em `GetScreenWidth()` e `GetScreenHeight()`, eliminando sobreposições ou cortes em qualquer resolução de tela.
    - **Dashboard de Engenharia (KPI Cards):** cards visuais no topo da síntese indicando Status Geral (`APROVADO` / `NÃO ATENDE`), Momento Fletor Misto ($M_{Sd2} / M_{Rd2}$), Flecha Total em Serviço e Frequência Fundamental de Vibração.
    - **Barras de Utilização Inteligentes:** coloração dinâmica conforme a margem de segurança (Verde $< 75\%$, Âmbar/Laranja $75\% \sim 100\%$, Vermelho $> 100\%$).
    - **Renderização Gráfica 2D Aprimorada com Suporte Visual a Steel Deck:**
      - Perfil I de aço em cinza metálico elegante com eixos guia.
      - Pinos com cabeça (Stud Bolts) dourados com cabeça cilíndrica modelada e distribuição transversal.
      - **Diferenciação Visual Paramétrica para Cada Tipo de Laje:**
        * **Laje Maciça:** Camada retangular contínua de espessura $t_c$ assentada diretamente sobre o topo da mesa superior.
        * **Steel Deck Perpendicular:** Ondulação periódica com nervuras trapezoidais repetidas conforme o passo $e_F$, preenchidas de concreto e contornadas pela linha da chapa de aço em ciano metálico (`0x50E3C2`), com o pino assentado dentro da nervura sobre a mesa.
        * **Steel Deck Paralelo:** Canal trapezoidal longitudinal contínuo apoiado sobre a mesa da viga, com abas laterais estendidas e capa superior contínua.
      - Linha Neutra Plástica (LNP) com destaque e badge em vermelho.
      - Legendas com tipografia aumentada (14px) e tarjas semi-transparentes de alto contraste.

---

### 4. Suíte de Testes Automatizados (TDD)
- **Criado:** `tests/test_viga_mista.cpp`
  - `TEST_CASE("Viga Mista NBR 8800:2024 - Estudo de Referencia (W360x51, Vao 7m, Garagem)")`: Calibração completa e validação de 100% dos valores numéricos contra o documento de referência `referencias/dimensionamento_de_viga_mista_de_piso.md`:
    - $b_{ef} = 1750.0\text{ mm}$
    - Fase 1: $M_{Sd1} = 57.95\text{ kNm}$, $M_{Rd,FLT} = 199.46\text{ kNm}$, $V_{Rd} = 480.99\text{ kN}$
    - Conector Stud: $Q_{Rd} = 95.27\text{ kN}$, $F_{hd} = 1993.52\text{ kN}$, $N_{semi} = 21$
    - Fase 2: $M_{Sd2} = 157.56\text{ kNm}$, $M_{Rd,VM} = 530.73\text{ kNm}$ ($a = 62.5\text{ mm}$), $V_{Sd2} = 90.03\text{ kN}$
    - ELS Flechas: $I_{tr,cd} = 46857.95\text{ cm}^4$, $I_{tr,ld} = 36732.64\text{ cm}^4$, $\delta_{total} = 13.17\text{ mm}$
    - ELS Vibração: $f_0 = 8.97\text{ Hz}$, $B_b = 7.79\text{ m}$, $M_A = 20249\text{ kg}$, $a_p = 0.0176\text{ m/s}^2$
  - `TEST_CASE("Viga Mista com Steel Deck - Verificacao de Coeficientes Rg e Rp")`: Validação dos fatores de fôrma nervurada para 1 e 2 conectores por nervura.
  - `TEST_CASE("Comparativo NBR 8800:2008 vs NBR 8800:2024 - Cortante e FLT")`: Validação de $k_v = 5.34$ vs $5.00$.
- **Modificado:** `CMakeLists.txt`
  - Inclusão de `src/rotinas_viga_mista.cpp` em `MOTOR_SOURCES` e `tests/test_viga_mista.cpp` em `vmp_tests`.
  - Resultado: Todos os 22 testes unitários passando com sucesso.


---

## [2026-11-22] - Otimização de Espaços, Proporções e Geometria do Steel Deck na GUI

### 1. Eliminação de Transbordamento de Textos e Otimização dos Espaços
- **Painel de Parâmetros (Esquerdo):**
  - Fixada largura compacta de `145px` para caixas numéricas (`InputDouble` e `InputInt`), liberando mais de `450px` para os rótulos de texto explicativos.
  - Seletores dropdown (`Combo`) expandidos para preenchimento de largura total (`-1.0f`), permitindo leitura integral das opções normativas sem corte de texto.
- **Tabela de Síntese de Resultados (Inferior Direito):**
  - Ajustadas larguras de colunas fixas (`Solicitante`: 105px, `Resistente`: 130px, `Utilização`: 115px, `Status`: 65px).
  - A coluna "Item Verificado" agora conta com até `350px` livres, evitando truncamento das descrições dos estados limites.

### 2. Ancoragem Rígida e Proteção do Cabeçalho da Área Gráfica
- Definida zona vertical livre estrita com folga de segurança de `75px` abaixo do cabeçalho da seção transversal (`canvas_topo_y + 75px`), garantindo que o topo da laje, linha de cota e legendas **nunca invadam a barra de título**.
- Centralização vertical paramétrica dinâmica de todo o conjunto estrutural (perfil + deck + laje) na área útil do canvas.

### 3. Geometria Unificada da Laje de Concreto e Steel Deck (Mesmo Comprimento)
- **Mesmo Comprimento Rigoroso:** O trecho de concreto e a chapa perfilada do steel deck agora compartilham com exatidão matemática o mesmo intervalo horizontal $[x_{esq\_laje}, x_{dir\_laje}]$.
- **Preenchimento Contínuo e Estanque:**
  - A chapa de aço e as faixas de concreto são geradas por amostragem trapezoidal contígua, eliminando frestas, linhas soltas ou nervuras que ultrapassavam os limites da laje.
  - As bordas laterais (esquerda e direita) fecham verticalmente a laje até a cota exata da chapa nas extremidades.
- **Orientação Perpendicular vs Paralela:**
  - **Perpendicular:** Perfil ondulado periódico com nervuras trapezoidais repetidas conforme o passo $e_F$, com o pino conector assentado no fundo da nervura sobre a mesa superior da viga.
  - **Paralela:** Calha longitudinal assentada diretamente sobre a mesa da viga I com os conectores em seu interior, e nervuras paralelas regulares ao longo da largura da laje.

### 4. Proporções Visuais Realistas (Sensação Real de Piso de Edifício)
- Calibração de escala com aspecto 1:1 real: a laje passa a apresentar largura proporcional ampla ($W \approx 2.8 \sim 4.4 \times d$), transmitindo a sensação física real de uma laje de piso apoiada sobre um perfil de aço laminado.


---

## [2026-11-22] - Correção Geométrica dos Cortes Transversais de Steel Deck

- **Ajuste Físico e Descritivo dos Cortes Transversais da Viga:**
  - **Nervuras Perpendiculares à Viga:** Como as nervuras vencem o vão entre vigas transversais (eixo $X$), o corte transversal da viga corta **ao longo do sentido das nervuras**. Portanto, na seção transversal, a laje é representada como uma **faixa contínua** (espessura total $t_c + h_F$), com a chapa de aço contínua na face inferior sobre a mesa da viga e uma linha tracejada demarcando a crista da fôrma (separando a capa $t_c$ de concreto resistente do concreto da nervura desprezado no cálculo conforme NBR 8800:2024 L.6.6.2-a).
  - **Nervuras Paralelas à Viga:** Como as nervuras correm paralelas ao eixo longitudinal da viga (eixo $Z$), o corte transversal da viga corta **perpendicularmente às nervuras**. Portanto, visualizam-se as **nervuras trapezoidais periódicas cortadas**, com a calha longitudinal central de largura $b_F$ assentada na mesa de aço e as nervuras vizinhas distribuídas na laje até os limites exatos $[x_{esq\_laje}, x_{dir\_laje}]$.


---

## [2026-11-22] - Suporte a Interação Incompleta (Parcial) e Verificação Normativa da Altura do Stud Bolt

### 1. Verificações Normativas da Geometria do Stud Bolt (NBR 8800:2024 L.8.1, L.6.6 e L.8.4)
- **Altura Mínima ($h_{cs,min}$):**
  - Regra geral: $h_{cs} \ge 4 \cdot d_{cs}$ (comprimento mínimo após instalação, NBR 8800 L.8.1).
  - Em Steel Deck: penetração mínima na capa de concreto acima da fôrma de $40\text{ mm}$ ($h_{cs} \ge h_F + 40\text{ mm}$, NBR 8800 L.6.6.1 e Figura L.11).
  - Verificação: $h_{cs} \ge \max(4d_{cs}, \, h_F + 40\text{ mm})$.
- **Cobrimento Superior Mínimo ($c_{sup}$):**
  - Cobrimento de concreto acima do topo da cabeça do pino: $c_{sup} = t_{total} - h_{cs} \ge 10\text{ mm}$ (NBR 8800 L.8.1 e L.8.4.1).
- **Diâmetro Máximo na Mesa ($d_{max}$):**
  - $d_{cs} \le 2.5 \cdot t_f$ (quando soldado diretamente na mesa superior do perfil I, NBR 8800 L.8.1).
- **Integração no Relatório e Diagnóstico da GUI:** Exibição clara dos valores reais e limites de $h_{cs}$, cobrimento e diâmetro com status `[OK]` ou `[INSUFICIENTE]`.

### 2. Controle de Interação Incompleta / Parcial ($\eta < 1.0$)
- **Suporte na GUI:** Adicionado seletor com 3 modos de dimensionamento da conexão:
  1. *Interação Completa Automática ($\eta = 1.00$):* adota o número exato de pinos para 100% de interação.
  2. *Interação Parcial por Grau Alvo ($\eta$):* slider de $\eta_{alvo} \in [\eta_{min}, 1.00]$ com recálculo automático da quantidade de conectores e do espaçamento.
  3. *Espaçamento Adotado Manual ($s$ em mm):* digitação direta do espaçamento, permitindo simular qualquer arranjo de pinos.
- **Visualização da LNP no Aço:** Quando a interação é parcial ($\eta < 1.0$), a Linha Neutra Plástica desce para a mesa superior do perfil de aço. O desenho gráfico em Raylib agora destaca em vermelho a zona comprimida da mesa de aço e plota a linha da LNP e o badge `LNP (Aço)` na cota exata $y_p$.
- **Suíte de Testes:** Adicionado o teste unitário `TEST_CASE("Viga Mista - Interacao Incompleta / Parcial e LNP no Aco")` validando o comportamento físico e normativo (total de 23 testes passando).


---

## [2026-11-22] - Formulação Analítica Exata para LNP na Alma e Diferenciação Visual na GUI

- **Cálculo de $M_{Rd}$ com LNP na Alma (NBR 8800:2024 L.6.3.1.1.1-b e c):**
  - Implementada a integração das resultantes e braços de alavanca dos centros de gravidade das partes comprimidas e tracionadas quando a força $C_{ad}$ excede a capacidade da mesa ($C_{ad} > b_f t_f f_{yd}$).
- **Diferenciação Visual 2D na GUI:**
  - `LNP (Mesa)`: destaca a zona comprimida da mesa superior.
  - `LNP (Alma)`: destaca a mesa superior completa mais o trecho superior comprimido da alma, com badge e linha de cota exata na cota $y_p$.


---

## [2026-11-22] - Limpeza e Alinhamento de Escopo Estrutural (Foco em Vigas Mistas / Pontes)

- **Desativação do ELS de Vibração de Pisos da Verificação Principal:**
  - O cálculo do Anexo I da NBR 8800:2024 (caminhar humano em pisos de edifícios) foi desacoplado do relatório normativo de vigas mistas e da interface gráfica, ficando preservado internamente como módulo auxiliar.
  - O status global `rel.aprovado_global` agora reflete exclusivamente os estados limites estruturais pertinentes: Flexão Fase 1, Cortante Fase 1, Conectores Stud Bolt (capacidade, grau de interação, altura e cobrimento), Flexão Fase 2, Cortante Fase 2, Armadura de Costura e ELS de Deformações (Flecha Total $L/350$ e Flecha Ativa Pós-Cura).
- **Aprimoramento do Dashboard da GUI ([app_gui.cpp](file:///C:/Users/Arthur/Documents/GitHub/VMP/gui/app_gui.cpp)):**
  - Removidos inputs de ocupação de piso de edifícios ("Garagens", "Escritórios", etc.).
  - Os 4 KPI Cards superiores agora destacam com máxima clareza:
    1. `STATUS GERAL`: APROVADO / NÃO ATENDE
    2. `MOMENTO MISTO`: $M_{Sd2} / M_{Rd}$
    3. `CONEXÃO STUDS`: $\eta$ (%) e total de conectores adotados
    4. `FLECHA SERVIÇO`: $\delta_{total}$ (mm) e relação $L/\delta$


---

## [2026-11-22] - Calibração de Proporções Visuais e Posicionamento Rigoroso da LNP

- **Causa Identificada:** Em perfis laminados reais (ex: W360x51), a espessura da mesa ($t_f \approx 11.5\text{ mm}$) representa apenas $\approx 3\%$ da altura da viga ($d = 355\text{ mm}$). Quando desenhada em escala na tela, a mesa ficava com apenas 4 a 5 pixels. Quando a LNP estava a $y_p \approx 10\text{ mm}$ (ainda dentro da mesa, pois $10.0 \le 11.5\text{ mm}$), a espessura do traço da linha vermelha (1.8px) transbordava a borda inferior da mesa desenhada, dando a ilusão ótica de que a linha já cortava a alma.
- **Correção Geométrica e Visual Implementada:**
  1. *Espessura Visual Estrutural:* Aumentada a espessura visual mínima da mesa para `std::max(7.0f, p.tf * escala)` e da alma para `std::max(4.5f, p.tw * escala)`, conferindo solidez ao perfil I e espaço gráfico suficiente para enxergar a posição da LNP.
  2. *Mapeamento Proporcional da LNP na Mesa:* Quando $y_p \le t_f$, a linha vermelha é posicionada a $y_{topo\_aco} + (y_p / t_f) \cdot t_{f,desenho}$. Isso garante matematicamente que a linha vermelha fica 100% contida dentro do retângulo da mesa desenhada na tela enquanto $y_p \le t_f$.
  3. *Cotas Numéricas Explícitas no Badge:* O badge agora exibe os valores exatos em milímetros:
     - `LNP (Mesa): yp = ... mm (tf = ... mm)`
     - `LNP (Alma): yp = ... mm (tf = ... mm)`
     eliminando qualquer dúvida visual ou ambiguidade.

## [2026-11-22] - Modernização Tipográfica e Otimização da Visualização Numérica

- **Causa da Dificuldade de Leitura dos Números:**
  1. A fonte padrão do Dear ImGui (`ProggyClean.ttf`) é uma fonte bitmap de 13px de 2004 concebida para código de baixa resolução. Seus algarismos numéricos (`0`, `8`, `3`, `6`, `9`) são blocos de pixels muito semelhantes entre si.
  2. O fator de escala global anterior (`FontGlobalScale = 1.05f`) aplicava filtragem bilinear sobre o bitmap de 13px, gerando borrão e perda de nitidez nos decimais e tabelas.
  3. No canvas 2D do Raylib (`desenhar_secao_viga_mista`), o `DrawText` utilizava a fonte raster embutida de 10px esticada, pixelando legendas e cotas numéricas.
- **Melhorias e Atualizações Implementadas:**
  1. *Carregamento Vetorial TrueType de Alta Resolução:* Instalado callback `rlImGuiSetLoadFontsCallback` carregando diretamente a fonte corporativa de engenharia do Windows **Segoe UI** (`segoeui.ttf`) em tamanho 17.5px com rasterização com `PixelSnapH = true` e `OversampleH = 3` (com fallbacks automáticos para Calibri e Arial).
  2. *Escala Nativa 1.0f:* `io.FontGlobalScale` fixado em `1.0f`, garantindo mapeamento de pixels 1:1, contornos nítidos e leitura imediata de números, separadores decimais e unidades.
  3. *Renderização Vetorial Suave no Canvas Raylib:* Carregamento de `segoeui.ttf` a 36px com filtro bilinear (`TEXTURE_FILTER_BILINEAR`) para o Raylib, com funções dedicadas `desenhar_texto_nitido` e `medir_largura_texto`.
  4. *Otimização dos Badges e Tabela de Síntese:*
     - Badges de LNP, Laje e Steel Deck redimensionados dinamicamente com base na medição exata do texto vetorial (`medir_largura_texto`), sem cortes.
     - Colunas numéricas da tabela de resultados alargadas (`Solicitante`: 120px, `Resistente/Limite`: 150px, `Utilização`: 120px) para acomodar valores de alta precisão com folga.


---

## [2026-11-22] - Barra Superior de Menus, Visibilidade Integral dos Studs e Alinhamento Central de Nervuras Paralelas

- **Barra de Menus Superior (Menu Bar) Discreta e Profissional:**
  - Removidos os seletores tipo rádio do topo do painel de parâmetros que ocupavam espaço vertical nobre.
  - Implementada barra superior de menus (`ImGui::BeginMainMenuBar`):
    - Menu `Exibição`: permite alternar discretamente entre **Tema Escuro (Dark Slate)** e **Tema Claro (Clean Engineering)**.
    - Menu `Norma`: permite alternar entre NBR 8800:2024 e NBR 8800:2008.
    - Indicador visual passivo no canto direito informando o tema ativo.
  - O layout da janela Raylib e dos painéis ImGui foi ajustado para iniciar com folga abaixo da barra de menus (`margem_y = margem + 24px`), sem qualquer sobreposição.

- **Visibilidade Integral da Altura Real dos Pinos Stud Bolt:**
  - *Diagnóstico do Problema:* Os conectores stud bolt eram renderizados antes da laje de concreto. No caso de Steel Deck ($h_F = 50\text{ mm}$, $t_c = 130\text{ mm}$, stud $h = 100\text{ mm}$), a laje de concreto desenhada por cima cobria a metade superior do pino (os $50\text{ mm}$ que penetram na capa de concreto $t_c$), gerando a falsa impressão visual de que o pino só tinha $50\text{ mm}$.
  - *Solução Aplicada:* Reordenada a ordem de renderização:
    1. Eixos baricêntricos
    2. Perfil de aço I
    3. Laje de concreto e fôrma do steel deck
    4. Conectores stud bolt desenhados com corpo metálico dourado, contornos e cabeça forjada em primeiro plano sobre a laje
    5. Linha Neutra Plástica (LNP) translúcida
    6. Legendas e cotas numéricas
  - Agora, os $100\text{ mm}$ integrais do pino ficam 100% visíveis, mostrando claramente a haste subindo $50\text{ mm}$ na nervura, cruzando a crista da fôrma e penetrando mais $50\text{ mm}$ dentro da capa de concreto com sua cabeça forjada.

- **Alinhamento Simétrico Perfeito de Nervuras Paralelas:**
  - *Diagnóstico do Problema:* O algoritmo anterior de nervuras paralelas usava divisões ad-hoc que cortavam nervuras de forma assimétrica e truncada sobre a mesa do perfil de aço.
  - *Correção Construtiva e Geométrica:* 
    - Um fundo de nervura ($w_{fundo}$) tem agora seu centro rigorosamente alinhado com o eixo central da mesa da viga (`centro_x`).
    - A partir desse fundo central assentado diretamente sobre a viga (onde os conectores stud bolt são soldados), a forma trapezoidal propaga-se de maneira estritamente periódica e simétrica para a esquerda e para a direita por todo o comprimento da laje.
    - Nenhum trapézio é cortado no meio da mesa: o fundo central apoia perfeitamente na mesa superior e as rampas sobem simetricamente para ambos os lados.


---

## [2026-11-22] - Suporte Completo a Acentuação e Centralização da Norma no Menu Superior

---

## [2026-11-22] - Harmonização Terminológica de Nervuras: Transversais vs Longitudinais

---

## [2026-11-22] - Reestruturação Completa da Monografia do TCC (`docs/TCC_VIGA_MISTA_NBR8800_2024.md`)

- **Reposicionamento Estratégico do Escopo e Objetivos:**
  - **Objetivo Geral:** Centralizado no desenvolvimento, implementação e validação da ferramenta computacional interativa (C++20, Raylib, Dear ImGui) para dimensionamento e verificação de vigas mistas biapoiadas de alma cheia (seção I), sob momentos fletores positivos e forças cortantes, em regime de construção não escorada segundo a ABNT NBR 8800:2024.
  - **Objetivos Específicos:** Reorganizados em 6 eixos claros: formulação do motor multifásico (Fases 1 e 2), conectores e fatores $R_g$ e $R_p$, estudo comparativo analítico das alterações da norma (2008 vs. 2024 com elucidação do erro tipográfico do Caso b no Anexo L), desenvolvimento da interface gráfica em tempo real, validação paramétrica numérica e preparação modular para a futura pesquisa de mestrado em Vigas Mistas Protendidas (VMP).
- **Enriquecimento Teórico e Normativo:**
  - Inclusão dos 4 sistemas de laje admitidos pela norma e distinção construtiva de nervuras transversais vs longitudinais.
  - Demonstração analítica e estática da gralha tipográfica de $\sum Q_{Rd}$ em vez de $C_{ad}$ na fórmula de $M_{Rd}$ do Caso b da NBR 8800:2024.
  - Inclusão de 4 pseudocódigos estruturados e 6 tabelas numéricas exatas com gráficos comparativos de sensibilidade.


- **Ajuste na Interface Gráfica (`gui/app_gui.cpp`):**
  - Unificada a nomenclatura prática com a terminologia normativa da ABNT NBR 8800:
    1. **Nervuras Transversais (Perpendiculares à Viga):** Destaca que as cristas de aço atravessam o vão da viga, interrompendo a continuidade do concreto inferior e confinando os pinos stud bolt em cada nervura transversal ($R_g \le 1.0$, $R_p \le 0.75$).
    2. **Nervuras Longitudinais (Paralelas à Viga):** Destaca a formação de uma calha contínua de concreto sobre a mesa superior da viga ("caminho livre" para soldagem sequencial dos pinos e continuidade do concreto ao longo do vão, $R_g = 1.0$).
  - Atualizados os rótulos do combo de seleção, notas de rodapé técnicas e os badges superiores de visualização no canvas 2D do Raylib.


- **Remoção de Duplicidade da Norma nos Dados de Entrada:**
  - O seletor de norma (`ABNT NBR 8800:2024` vs `ABNT NBR 8800:2008`) foi completamente retirado do painel "Parâmetros da Estrutura", eliminando duplicações e deixando a interface mais limpa.
  - A seleção fica agora exclusivamente no menu superior `Norma` da barra principal (`MainMenuBar`), com indicação permanente do status ativo (`NBR 8800:2024 | Tema: Escuro`) no canto direito da barra superior.

- **Suporte Integral aos Acentos da Língua Portuguesa:**
  - *Diagnóstico no Raylib:* Ao invocar `LoadFontEx(..., nullptr, 0)`, a Raylib carrega por padrão estritamente 95 caracteres ASCII (32..126). Quaisquer caracteres acentuados (`Ç`, `Ã`, `Õ`, `Á`, `É`, `Í`, `Ó`, `Ú`, `ç`, `ã`, `õ`, etc.) eram omitidos ou desenhados como interrogação (`?`).
  - *Solução no Raylib:* Criado vetor de codepoints explícitos abrangendo ASCII básico (32..126), Latin-1 Supplement (128..255), Latin Extended-A (256..383) e símbolos estruturais ($\eta$, $\le$, $\ge$).
  - *Solução no Dear ImGui:* Definido `glyph_ranges` estendido incluindo Latin básico, Latin suplementar, pontuação geral, sobrescritos/subscritos ($^2$, $^3$) e operadores matemáticos, garantindo que palavras como "Seção", "Maciça", "Plástica", "Aço", "Vão" e "Dimensões" sejam renderizadas perfeitamente sem falhas.

---

## [2026-11-26] - Vibração (Anexo I), Flechas por Fases e Calibração Integral com a Planilha V1

### 1. Novas funcionalidades
- **Criado:** `include/vibracao.h` e `src/vibracao.cpp` — avaliação simplificada do Anexo I da NBR 8800:2024 (modo A): $I_b$ com $E_{c,din} = 38$ GPa e concreto não fissurado, $f_0 = 18/\sqrt{\delta}$ (viga + flexibilidade da laje $b^3/I_s$), $B_b$, massa modal, $\beta$ (Tabela I.2), $a_p$, $a_{w,rms}$, $R$ e tabela de ocupações (Tabelas I.2/I.3, $\psi_{vib}$ de I.1.5). Na edição 2008, critério L.3.2 ($\delta$ frequente $\le 20$ mm).
- **Criado:** `include/estudo_caso.h` — dados do caso V1 da planilha (W460x52, MF-75, L = 9 m), reutilizados por testes, gerador de tabelas e GUI (menu *Exemplos*).
- **Modelo de flechas reescrito** (`calcularFlechasVM`, nova assinatura com `AcoesPiso`): $\delta_{g1}$, $\delta_1$, fluência $\delta_{fl}$, retração opcional $\delta_{sh}$, $\delta_3$ por combinação (QP/frequente/rara), $\delta_0 = \min(\text{contraflecha};\ \delta_1)$, verificação de $\delta_2+\delta_3$ (15 mm com alvenaria) e contraflecha sugerida. A sobrecarga de construção deixou de entrar na flecha final.
- **Nova seção homogeneizada de ELS** (`calcularSecaoHomogeneizadaELS`): recalcula a profundidade comprimida $x$ quando a LNE corta a laje (antes a altura era reduzida sem recalcular a LNE). Usada nas flechas, na vibração e no momento de almas semicompactas.
- `AcoesPiso`: `gamma_g1_fase2` separado de `gamma_g2`; combinações de serviço, alvenaria e retração. `VigaMistaConfig`: `ParametrosVibracao`.
- Catálogo Metform: campo `inercia_laje_mista_1e6_mm4_m` (42 fôrmas, da planilha). Novo perfil `perfil_w460x52()`.
- **Gerador `vmp_tabelas`** (src/gerar_tabelas_tcc.cpp, agora no CMake): gera `docs/DADOS_NUMERICOS_E_TABELAS_TCC.md` com o caso V1, a comparação 2008 x 2024 e estudos paramétricos (vão, k, fck).

### 2. Correções normativas
- FLA (2008): $M_r = f_y W_x$ (Tabela G.1), não $0{,}7 f_y W_x$.
- $R_p$: depende apenas de $e_{mh}$ (O.4.2.1.3 / L.4.2.1.3); removida a condição $h - h_F \ge 40$ mm.
- $R_g = 0{,}85$ para nervuras paralelas com $b_F/h_F < 1{,}5$ (antes 1,00 com mais de um pino).
- Espaçamentos 2008: $s_{min} = 4d$ com fôrma; $s_{max} = 8h$ e $\le 915$ mm só com nervuras perpendiculares (antes $\min(8h, 800)$).
- Momento positivo plástico: $y_t$ por diferença de momentos estáticos com a área de catálogo (antes, modelo de chapas: +0,4% em $M_{Rd}$ no V1).
- Compressão 2008: precedência em $Q_s$ elástico, $k_c$ com limites e $Q_a = A_{ef}/A_g$.
- `aco_a572_gr50()`: $G = 77\,000$ MPa (antes 7 700).

### 3. Interface gráfica
- Nova aba *ELS & Vibração*; coluna de vibração no painel de indicadores; menu *Exemplos*.
- $E_c$ calculado pela edição selecionada e pelo tipo de agregado (opção manual mantida).
- Perfil paramétrico: propriedades recalculadas só quando as dimensões mudam (antes eram exibidas zeradas).
- Coeficientes de ponderação editáveis; dica de $L_b = 0$ com *steel deck*; rótulo da cortante da Fase 2 corrigido (ELU).

### 4. Testes
- **Criado:** `tests/test_estudo_caso.cpp` — calibração ponta a ponta com a planilha (49 grandezas, tolerância 0,01%; desvio real ≤ 2,4e-15), gabarito independente de vibração (laje maciça, garagem), seção ELS, limite de 15 mm, critério 2008 e regras de $R_g$/$R_p$/espaçamento. Suíte: 36 testes, todos aprovados.
- Atualizados dois valores de regressão que refletiam os erros corrigidos (FLA 2008; seção semicompacta com LNE na laje: 395,01 → 383,97 kN·m, conferido à mão).

---

## [2026-11-28] - FLT da Fase 1 dispensada pela fôrma de aço (NBR 8800:2024, L.6.3.2 a)

- **Base normativa:** L.6.3.2 a) da NBR 8800:2024 — na construção não escorada, o perfil simplesmente apoiado que suporta fôrma de aço de laje mista, devidamente ligada a ele, pode ser considerado contido lateralmente antes de o concreto atingir 0,75 $f_{ck}$. Lajes de outros tipos: perfil destravado. A NBR 8800:2008 (O.2.3.2 a) não traz essa permissão.
- **Motor (`verificador.cpp/.h`):** nova função `faseConstrucaoContidaPelaForma(cfg)` (2024 + *steel deck* + não escorada). Nesse caso a FLT usa $L_b = 0$ independentemente do valor informado; `ResultadoFase1VM` ganhou `flt_dispensada` e `Lb_efetivo_mm`. FLM, FLA e cortante da Fase 1 continuam verificadas. A descrição do item "Flexão Fase 1" no quadro de diagnóstico indica a dispensa e o item normativo.
- **Premissa declarada:** fôrma devidamente ligada ao perfil (não verificável pelo programa).
- **GUI:** campo $L_b$ desabilitado quando a dispensa se aplica, com nota explicativa; na 2008 com *steel deck*, aviso de que o $L_b$ deve ser informado.
- **Testes:** novo caso em `tests/test_estudo_caso.cpp` (V1 com $L_b$ = 9 m: dispensa em 2024, FLT governando em 2008, sem dispensa para escorada ou laje maciça). Suíte: 37 testes, todos aprovados. O caso V1 já usava $L_b = 0$; tabelas do TCC inalteradas.

---

## [2026-11-28] - Sugestão de conectores mínimos autoconsistente (NBR 8800:2024, L.6.3.1.1.2)

- **Problema:** a verificação do grau de interação já era exata (η adotado é dado de entrada → $M_{Rd}(\eta)$ → $c_r$ → $\eta_i$). Porém a informação auxiliar "conectores necessários p/ grau mínimo" era $\lceil \eta_i F_{hd}/Q_{Rd} \rceil$ com o $c_r$ do η **adotado**. Ao reduzir os conectores até esse número, $M_{Rd}$ cai, $c_r$ sobe e $\eta_i$ sobe: a sugestão podia não atender (V1 com cargas da Fase 2 ×1,7: 9 pinos, η = 0,304 < η_i = 0,346).
- **Correção (`verificador.cpp`):** busca do menor $n$ por meio vão com $\eta(n) \ge \eta_i(c_r(M_{Rd}(\eta(n))))$. Como η(n) cresce e $\eta_i(n)$ não cresce com $n$, o primeiro $n$ que atende é o mínimo. Novo campo `grau_interacao_minimo_sugestao` (η_i válido para a sugestão). Na 2008 o cálculo não muda ($\eta_i$ não depende de $M_{Rd}$).
- **GUI:** a linha passa a ser rotulada como sugestão, com o η_i correspondente; o "atende / não atende" continua sendo do η adotado.
- **Testes:** novo caso em `tests/test_estudo_caso.cpp` (fatores 1,0 / 1,4 / 1,7 / 2,0: $n_{min}$ atende e $n_{min}-1$ não). Suíte: 38 testes, todos aprovados. V1 mantém 9 pinos por meio vão; tabelas do TCC inalteradas.

---

## [2026-11-28] - Remoção da retração e da vibração (alinhamento com a versão atual do TCC)

- **Retração:** mantida apenas no código, como opção desligada por padrão (`AcoesPiso::considerar_retracao = false`), para comparar com o exemplo de Carvalho (2024), que a inclui. Não é exigida pela NBR 8800 e não faz parte da verificação do TCC: o estudo de caso V1 não a considera ($\delta_2 = \delta_{fl}$) e a GUI não tem mais o controle. Novo teste "Comparação com Carvalho (2024), retração ligada" reproduz $\delta_{sh}$ = 4,564 mm e os totais da planilha (E266-E280).
- **Vibração:** removidos `src/vibracao.cpp`, `include/vibracao.h`, `ParametrosVibracao`/`CriterioVibracao`, `RelatorioVigaMista::vibracao`, `b_influencia_mm`, `calcularLarguraInfluencia` e o critério indireto da 2008 (L.3.2, `flecha_vibracao_2008_mm`). O quadro de diagnóstico não tem mais o item de vibração.
- **GUI:** aba renomeada para *ELS* (só flechas); retirados o controle de retração, a seção de vibração e a coluna de vibração do painel de indicadores.
- **Estudo de caso V1:** sem retração e sem vibração. Flechas: $\delta_{max}$ = 12,55 → 7,98 mm; $\delta_2+\delta_3$ = 12,44 → 7,88 mm. Os valores esperados nos testes são os da planilha menos $\delta_{sh}$ = 4,5642 mm (a planilha soma essa parcela). ELU e conectores inalterados.
- **Gerador `vmp_tabelas`:** linhas de retração e vibração e colunas $f_0$/$a_p$ do estudo de vão removidas; `docs/DADOS_NUMERICOS_E_TABELAS_TCC.md` regenerado.
- **Testes:** removidos os dois testes de vibração (V1 e laje maciça/garagem); teste de alvenaria mantido sem o critério de vibração 2008; adicionado o teste de comparação com Carvalho. Suíte: 37 testes, todos aprovados.
- **Não alterado:** os textos em `docs/` (LaTeX, GUIA, MEMORIA, TCC .md) ainda citam retração e vibração.

---

## [2026-11-29] - Estudo de caso V2 (laje maciça) e gerador de tabelas na numeração do Capítulo 4

- **Novo (`include/estudo_caso.h`):** `estudo_caso_v2`. Mesmos vão, perfil, espaçamento, concreto, g2 e q da V1. Laje maciça tc = 120 mm (g1 = 8,91 kN/m), pinos Ø19 × 100 mm, 12 por semivão (s = 375 mm), que é exatamente o mínimo da NBR 8800:2008. Fase inicial com Lb = 3,00 m e Cb = 1,0 (a FLT é verificada). Contraflecha de 15 mm.
- **Resultados V2:** QRd 94,13 → 70,60 kN; η 0,541 → 0,406; ηi 0,519 → 0,280; MRd 585,14 → 550,33 kN·m; δmax 9,94 → 10,51 mm. Atende nas duas edições.
- **Gerador `vmp_tabelas`:** reorganizado para gerar as Tabelas 5 a 11 do texto, no mesmo formato e na mesma ordem. Números com separador de milhar e sinal de menos (−). Na Tabela 5, a diferença relativa aparece em % com duas casas, e o maior valor vai numa nota. Saem os estudos de vão e de fck, que não são citados no texto atual. Fica o estudo de k nervuras, como apoio ao parágrafo sobre redução de conectores.
- **Testes:** dois casos novos da V2. Valores conferidos à mão: QRd, Fhd, ηi de 2008, MSd. Os demais são de regressão, a confrontar com o Apêndice B. Suíte: 39 testes, todos aprovados.

---

## [2026-12-07] - Calculadora de ações: parcelas automáticas, γ de g1 por fase e modo manual

- **Divisão das ações:** a ferramenta calcula o que decorre da geometria: concreto da laje, fôrma, perfil, sobrecarga de construção (1,0 kN/m², editável) e $b_{inf}$. O usuário informa g2 (kN/m² e kN/m para paredes), q2 (kN/m²) e a categoria de uso, que define ψ1 e ψ2 pela Tabela 2 da NBR 8800.
- **Novo núcleo (`include/calculadora_cargas.h`, namespace `cargas`):** `calcular_cargas_viga(cfg, entradas)` e `aplicar_cargas(cfg, r)`. γg1 por fase é a média ponderada por componente, pela Tabela 1: concreto moldado no local 1,25 na construção e 1,35 na combinação normal; aço (perfil e fôrma) 1,15 e 1,25. γq1, γg2 e γq2 continuam escolha do usuário.
- **Correções em relação ao assistente anterior:**
  - **Fôrma:** o peso vinha de "peso da laje − concreto", que era negativo para o MF-75 140/0,80 e caía em 0,10 kN/m². Agora vem da tabela Metform da planilha de referência: MF-50 8,39/9,97/13,11 e MF-75 9,37/11,12/14,63 kg/m². Espessuras fora da tabela são interpoladas linearmente, pois o peso é proporcional a t.
  - **Concreto do steel deck:** o consumo vem de tc + hF·bF/eF, que reproduz a coluna do catálogo para todas as fôrmas e vale também para geometria editada.
  - **Perfil:** a massa vem do catálogo (novo campo `PerfilI::massa_kg_m`). Perfil paramétrico usa Ag × 7850. Adotado g = 9,81, como na planilha.
  - **Recálculo:** as ações automáticas são recalculadas a cada quadro, antes de `verificar_viga_mista`, e não só com a aba "Vão & Cargas" aberta.
- **NBR 6120:** as tabelas de ocupação, revestimento, forro, instalações, paredes e divisórias viram um ajudante opcional (`compor_g2_q2_nbr6120`), que só preenche os campos g2/q2.
- **GUI:**
  - modo *Automático* (padrão) ou *Manual*; o Manual tem g1, q1, g2, q2, ψ e todos os γ editáveis, para comparações;
  - o menu Exemplos carrega a V1 em modo Manual;
  - o perfil paramétrico zera a massa de catálogo ao editar dimensões.
- **Estudos de caso:** `estudo_caso.h` inalterado, com os valores já calculados. Novo teste confirma que `calcular_cargas_viga` reproduz g1, q1, g2, q2, γg1 e ψ da V1 e da V2. `docs/DADOS_NUMERICOS_E_TABELAS_TCC.md` regenerado sem diferença.
- **Testes:** o teste antigo do assistente foi trocado por quatro: ajudante 6120, fôrma e consumo, reprodução de V1/V2, perfil sem massa. Suíte: 42 testes, 41 aprovados. A falha ("Estudo de caso V1 - ELU e conectores") vem de uma edição anterior não commitada em `tests/test_estudo_caso.cpp`: o esperado de MSd1 e MRd foi trocado para 136,58625 e 343,718, mas a planilha tem 136,6001 (E91) e 343,7141 (E118).

---

## [2026-12-07] - Viga V2 com a mesma disposição de conectores da V1

- **Alteração (`include/estudo_caso.h`):** a V2 deixa de usar o mínimo da NBR 8800:2008 (12 por semivão, s = 375 mm). Passa à disposição da V1: s = 274 mm, 16 por semivão, 32 no total.
- **Resultados V2 (2008 → 2024):**
  - QRd 94,13 → 70,60 kN; η 0,721 → 0,541; ηi 0,519 → 0,280;
  - MRd 621,26 → 585,14 kN·m; Ief 63 554 → 57 902 cm⁴; δmax 9,38 → 9,94 mm; σ 191,8 → 196,2 MPa.
  - Atende nas duas edições. nmin = 12 em 2008 e 9 em 2024.
  - Fase inicial inalterada (MRd 250,66 kN·m, FLT com Lb = 3 m).
- **Observação:** na 2024, η da V2 é igual ao da V1 (16 × 70,60 / 2 088,82 = 0,541), porque Rp = 0,75 nas duas lajes. Também os valores da V2 em 2024 coincidem com os da V2 antiga em 2008, já que 16 × 70,60 = 12 × 94,13.
- **Testes:** o caso "conexão igual ao mínimo da NBR 8800:2008" virou "mesma disposição de conectores da V1", com η conferido à mão (n·QRd/Fhd). Regressões atualizadas. Suíte: 42 testes, 41 aprovados; a falha da V1 (MSd1/MRd) é a edição local anterior já registrada.
- **Tabelas:** `docs/DADOS_NUMERICOS_E_TABELAS_TCC.md` regenerado (Tabelas 9, 10 e 11 e apoio da V2).

---

## [2026-12-10] - Revisão de usabilidade da GUI, linhas neutras e limitações da fôrma

- **Limitações da laje com fôrma de aço (O.2.6.1 / L.2.6.1):** novas verificações em `ResultadoRotinaE` (`verificarLimitacoesForma`, comum às duas edições): a) hF ≤ 75 mm; b) bF ≥ 50 mm; e) concreto acima da fôrma tc ≥ 50 mm. Antes não eram verificadas e a viga podia "atender" fora do campo de aplicação da norma. As limitações c) (d ≤ 19 mm) e d) (projeção ≥ 40 mm) já existiam.
- **Nervuras paralelas na 2008:** a largura necessária passa a seguir O.2.6.3-c (50 mm + 4d por pino adicional, sobre bF), como na 2024. Antes usava uma largura de fundo estimada (bF − 0,4·hF) sem base na norma.
- **Distância de 25 mm do pino à borda da mesa:** documentada como critério adotado (não é requisito da norma; os 25 mm de O.4.4.2 / L.4.4.2 são cobrimento lateral de concreto).
- **Quadro de verificações (`verificador.cpp`):** cada item informa o sentido do limite (`ItemDiagnostico::limite_minimo`). Grau de interação passa a "η ≥ ηi" em %; espaçamento vira dois itens (mínimo e máximo); altura, cobrimento e diâmetro do pino viram itens separados, cada um com seus números; novos itens "Fôrma: ...". Descrições com os itens da norma, exibidas como dica na GUI. Itens sem valor positivo têm taxa limitada a 1000 %.
- **GUI (`gui/app_gui.cpp`):**
  - desenho com as duas linhas neutras da interação parcial (LN1 na laje, a; LN2 no perfil, yp), LNP única na interação completa e aviso de alma semicompacta (sem LNP); legenda à esquerda; marcas de interrupção quando a largura da laje está fora de escala; nervuras ⊥ indicadas como concreto desprezado;
  - resultados detalhados de conectores e da seção mista movidos para abas do painel de resultados; colunas "Valor | Limite (≥/≤) | Utilização | Situação";
  - avisos das limitações junto aos campos da laje; catálogo de fôrma mostra "Personalizada" quando os valores são editados;
  - textos revisados (sem namespaces, "Rotina X" ou mistura de inglês), Ecs no lugar de Ec, kN·m, símbolos gregos e vírgula decimal (locale pt-BR na interface);
  - exemplos V1 e V2 do TCC no menu; a GUI abre na V1; modo "perfis rápidos" removido (os perfis estão no catálogo).
- **Simplificação da GUI (mesmo dia):** sem legenda nem marcas de interrupção no desenho (os valores a e yp ficam na ponta das linhas neutras; rótulos só com bef/tc/hF e o nome do perfil); quatro abas de entrada, com "Flechas" dentro de "Vão e cargas"; opções pouco usadas (E, agregado/Ecs, geometria da fôrma, NBR 6120, fase de construção, coeficientes γ, combinações de flecha) em seções recolhíveis; resultados com as abas "Verificações" (sem coluna de situação: item e barra ficam vermelhos quando não atende) e "Detalhes" (resumo da seção mista e dos conectores).
- **Aba Materiais e propriedades do perfil (mesmo dia):** nova aba "Materiais" reúne aço (fy, E), concreto (fck, agregado, Ecs) e fu do pino, que saíram das abas Perfil, Laje e Conectores. A aba Perfil lista as propriedades uma por linha (dimensões, Ag, massa; Ix, Wx, Zx, rx; Iy, Wy, Zy, ry; It, Cw, bf/2tf, h/tw); Wy e Zy, ausentes no catálogo, são calculados pela geometria. A aba Conectores mostra QRd por conector com Rg e Rp, para deixar visível que QRd muda com o número de pinos por nervura só com fôrma perpendicular (Rg 1,00 / 0,85 / 0,70); em laje maciça e nervura paralela com bF/hF ≥ 1,5 Rg = 1,00 para qualquer quantidade (O.4.2.1.2 / L.4.2.1.2), comportamento conferido no código.
- **Conferência do grau de interação mínimo (mesmo dia):** O.2.3.1.1.2 (2008, mesas iguais: ηi = 1 − E/(578 fy)·(0,75 − 0,03 Le) ≥ 0,40; ηi = 1 para Le > 25 m) e L.2.3.1.1.2 (2024: ηi = cp·cr²·η0 ≥ ηlim = 0,4 cr (1 + 0,8ρ), ≤ 1,0, com cp = 0,85/1,00 e cr = MSd/MRd ≥ 0,7) conferidos com o texto da norma; sem alteração no código. O cr usa o MRd com o grau de interação adotado (como a planilha); a rotina de conectores sozinha usa cr = 1 e o verificador refina com MSd/MRd. Testes novos para Le = 15 m (escorada e não escorada) e Le > 25 m.
- **Construção escorada (mesmo dia):** o perfil isolado na concretagem e a tensão na mesa inferior em serviço são exigências só da construção não escorada (O.2.3.2-a/b; L.2.3.2-a/b). Com "Construção escorada" marcada, essas linhas saem do quadro de verificações e não reprovam a viga (`fase1.verificacao_dispensada`); os valores continuam calculados. A aba Vão e cargas mostra a nota no lugar de Lb. Referências de itens da edição 2024 com dígito trocado pela extração do PDF corrigidas no código (L.6.x → L.2.x; L.5.3.4 → L.1.3.4). Conferido na GUI: η mínimo na aba Conectores e em Detalhes igual ao do quadro nas duas edições (V1: 52 % e 16 conectores por meio vão em 2008; 28 % e 9 em 2024). Teste novo cobre a viga escorada nas duas edições.
- **Forças da seção plastificada em Detalhes (mesmo dia):** a aba Detalhes mostra Ccd (laje), Cad (perfil comprimido) e Tad (perfil tracionado), com a relação Ccd + Cad = Tad; só para alma compacta (na semicompacta o MRd é elástico). V1 (2024): Ccd = 1130, Cad = 480, Tad = 1609 kN.
- **Diagramas da seção plastificada (mesmo dia):** o desenho ganhou abas Seção / Forças / Deformações / Tensões. Nas três últimas o corte fica à esquerda e o diagrama à direita, na mesma escala vertical. Forças: Ccd, Cad e Tad na face do corte (compressão empurra, tração puxa), braços de alavanca em relação a Tad e MRd = Ccd·zc + Cad·za. Deformações (esquemático): reta única na interação completa; na parcial, laje e perfil com a mesma curvatura, cada um com sua linha neutra, e o salto na interface marcado como escorregamento. Tensões: bloco 0,85·ηc·fcd (0,85·fcd em 2008) até a e fyd no perfil, comprimido acima de yp e tracionado abaixo. `ResultadoMomentoPositivoVM` passou a expor yc_mm e yt_mm (posição das resultantes no perfil). Conferido nos três casos: V1 (parcial), V2 com 2 pinos (completa, LNP na laje, MRd = Tad·319,5 mm = 667,4 kN·m) e V2 com tc = 45 mm (completa, LNP no perfil, 1844 + 122 = 1967 kN).
- **Bloco de concreto proporcional à tensão (mesmo dia):** na aba Tensões a largura do bloco passou a ser proporcional a 0,85·ηc·fcd (referência 0,85·50/1,40 = 30,4 MPa), para o ηc da edição 2024 (fck > 40 MPa) aparecer no desenho: bloco mais estreito e mais profundo, com a mesma área (Ccd). Com fck = 50 MPa no V1: 2008 → 30,4 MPa e a = 16,5 mm; 2024 → 28,2 MPa (ηc = 0,928) e a = 17,8 mm. Rótulo "concreto tracionado (desprezado)" movido para não sobrepor o rótulo de a.
- **Limpeza dos diagramas (mesmo dia):** a aba Deformações ficou só como representação qualitativa dos casos (o método plástico não calcula deformações): retas, linhas neutras e, na interação parcial, o escorregamento na interface, sem rótulos εc/εyd nem nota. Removidos o rótulo bef/tc/hF do desenho (bef continua em Detalhes), a nota "plastificação total" e o texto "concreto tracionado". O espaço liberado aumentou a escala vertical (limite 0,40 → 0,60) e a largura dos diagramas. Na aba Tensões aço e concreto usam a mesma escala de tensão: a largura do bloco de concreto guarda a proporção real σc/fyd (≈ 6 % no V1: 18,2 / 313,6), com mínimo de 3 px só para continuar visível.
- **Acabamento do diagrama de deformações (mesmo dia):** preenchimento desenhado por polígonos em vez de faixas de 1 px (sem degraus na diagonal) e antisserrilhamento MSAA 4x na janela (FLAG_MSAA_4X_HINT), que suaviza também as demais linhas do desenho. A parte tracionada do concreto (fissurada, desprezada) ficou discreta: preenchimento e contorno com baixa opacidade.
- **Salto na interface sem rótulo (mesmo dia):** o traço amarelo entre as retas da laje e do perfil ficou sem texto. O salto entre as retas da laje e do perfil é a diferença de deformação na interface (taxa de variação do escorregamento ao longo do vão), não o escorregamento em si, que é um deslocamento. Proporções conferidas no V1: larguras medidas no desenho = distâncias às linhas neutras (topo da laje 0,062; concreto na interface 0,25; base do aço 1).
- **Exemplo com LNP na alma (mesmo dia):** menu Exemplos ganhou "V1 com W 460 x 89,0: LNP na alma do perfil" (V1 com o perfil trocado, do catálogo). Cad = (3540 − 1130)/2 = 1205 kN supera a mesa (192 × 17,7 × 313,6 = 1066 kN), e a LNP desce para a alma: yp = 17,7 + 139 000/(10,5 × 313,6) = 59,9 mm (V1: 10,1 mm, na mesa). η = 42 % ≥ 28 %; MRd = 932,4 kN·m; atende a todas as verificações.
- **Paleta do desenho (mesmo dia):** materiais em tons neutros, como em desenho técnico: concreto cinza (antes azul, que se confundia com o azul de tração dos diagramas), aço cinza-azulado metálico mais claro (antes quase invisível no fundo escuro) e fôrma em cinza-claro de aço galvanizado (antes verde-água forte). Cores fortes ficam só para resultados (linhas neutras, compressão em vermelho, tração em azul) e para os pinos (laranja). Ajustado também o tema claro.
- **Linha neutra e região comprimida (mesmo dia):** as linhas neutras saíram do vermelho e passaram a um tom neutro (cinza-claro no tema escuro, quase preto no claro), com o prolongamento tracejado até o rótulo mais discreto. O vermelho ficou só para a compressão. No corte, a região comprimida (bloco a da laje e trecho do perfil acima de yp) deixou de ser uma mancha vermelha translúcida e virou hachura diagonal fina sobre um véu muito leve, como em desenho técnico.
- **Testes:** novo caso para as limitações da fôrma (2008 e 2024) e para o item de grau de interação. Suíte: 43 testes, 42 aprovados; a falha da V1 (MSd1) é anterior a esta revisão. `docs/DADOS_NUMERICOS_E_TABELAS_TCC.md` regenerado sem diferença.
