# Dados numéricos e tabelas do TCC

> Arquivo gerado automaticamente por `vmp_tabelas` (src/gerar_tabelas_tcc.cpp). Não edite à mão: altere o código ou os estudos de caso (include/estudo_caso.h) e gere novamente. A numeração das tabelas segue a do Capítulo 4 do texto.

## Tabela 5 – Comparação entre a ferramenta e a solução de referência para a viga V1

| Grandeza | Referência | Ferramenta | Diferença (%) |
| :--- | ---: | ---: | ---: |
| MSd,c (kN·m) | 136,60 | 136,60 | 0,00 |
| MRd do perfil isolado (kN·m) | 343,71 | 343,71 | 0,00 |
| VRd (kN) | 643,58 | 643,58 | 0,00 |
| QRd (kN) | 70,60 | 70,60 | 0,00 |
| Fhd (kN) | 2 088,82 | 2 088,82 | 0,00 |
| n entre o apoio e o meio do vão | 16 | 16 | 0,00 |
| η | 0,5408 | 0,5408 | 0,00 |
| ηi | 0,280 | 0,280 | 0,00 |
| nmin entre o apoio e o meio do vão | 9 | 9 | 0,00 |
| MSd (kN·m) | 311,91 | 311,91 | 0,00 |
| Cad (kN) | 479,62 | 479,62 | 0,00 |
| MRd da seção mista (kN·m) | 607,73 | 607,73 | 0,00 |
| Ief (cm⁴) | 61 991 | 61 991 | 0,00 |
| Ief de longa duração (cm⁴) | 47 973 | 47 973 | 0,00 |
| δ1 (mm) | 18,87 | 18,87 | 0,00 |
| δ2, com retração (mm) | 5,44 | 5,44 | 0,00 |
| δ3, combinação quase permanente (mm) | 3,24 | 3,24 | 0,00 |
| δmax (mm) | 12,55 | 12,55 | 0,00 |
| δ2 + δ3, combinação rara (mm) | 12,44 | 12,44 | 0,00 |
| σ na face inferior do perfil (MPa) | 181,1 | 181,1 | 0,00 |

Fonte: elaborado pelo autor, com valores de referência de Carvalho (2024).

Nota para o texto: retração habilitada só nesta comparação (δsh = 4,56 mm). Maior diferença relativa: 0,0002 %, abaixo da tolerância de 0,01 %. Os valores de referência foram transcritos com seis algarismos significativos, de modo que a diferença reflete o arredondamento da transcrição.

## Tabela 6 – Comparação entre a ferramenta e o cálculo manual para a viga V2

| Grandeza | Ferramenta (2008) | Cálculo manual (2008) | Ferramenta (2024) | Cálculo manual (2024) |
| :--- | ---: | ---: | ---: | ---: |
| MRd do perfil isolado (kN·m) | 250,66 | — | 250,66 | — |
| QRd (kN) | 94,13 | — | 70,60 | — |
| Fhd (kN) | 2 088,82 | — | 2 088,82 | — |
| η | 0,5408 | — | 0,4056 | — |
| ηi | 0,5186 | — | 0,2800 | — |
| MRd da seção mista (kN·m) | 585,14 | — | 550,33 | — |
| Ief (cm⁴) | 57 902 | — | 53 008 | — |
| δmax (mm) | 9,94 | — | 10,51 | — |
| σ na face inferior do perfil (MPa) | 196,2 | — | 200,3 | — |

Fonte: elaborado pelo autor. As colunas do cálculo manual vêm do Apêndice B.

## Tabela 7 – Verificações da viga V1 segundo a ABNT NBR 8800:2024

| Verificação | Solicitante | Resistente ou limite | Utilização |
| :--- | ---: | ---: | ---: |
| Momento fletor, fase inicial | 136,60 kN·m | 343,71 kN·m | 39,7 % |
| Força cortante, fase inicial | 60,71 kN | 643,58 kN | 9,4 % |
| Grau de interação | ηi = 0,280 | η = 0,541 | 51,8 % |
| Espaçamento dos conectores | 274 mm | 915 mm | 29,9 % |
| Altura do conector | 115 mm (mínimo) | 125 mm | 92,0 % |
| Momento fletor, fase final | 311,91 kN·m | 607,73 kN·m | 51,3 % |
| Força cortante, fase final | 138,63 kN | 643,58 kN | 21,5 % |
| Tensão na face inferior do perfil | 181,1 MPa | 345,0 MPa | 52,5 % |
| Deslocamento máximo, δmax | 7,98 mm | 25,71 mm | 31,0 % |
| Deslocamento δ2 + δ3, combinação rara | 7,88 mm | 25,71 mm | 30,6 % |

Resultado: a viga **atende** a todas as verificações.

Fonte: elaborado pelo autor.

## Tabela 8 – Viga V1 segundo as edições de 2008 e de 2024

| Grandeza | ABNT NBR 8800:2008 | ABNT NBR 8800:2024 | Variação |
| :--- | ---: | ---: | ---: |
| Ec (MPa) | 26 072 | 26 072 | 0,0 % |
| QRd (kN) | 70,60 | 70,60 | 0,0 % |
| η | 0,541 | 0,541 | 0,0 % |
| ηi | 0,519 | 0,280 | −46,0 % |
| nmin entre o apoio e o meio do vão | 16 | 9 | −43,8 % |
| MRd da seção mista (kN·m) | 607,73 | 607,73 | 0,0 % |
| VRd (kN) | 643,58 | 643,58 | 0,0 % |
| δmax (mm) | 7,98 | 7,98 | 0,0 % |

Fonte: elaborado pelo autor.

### Apoio ao texto – disposições possíveis da V1 (um conector a cada k nervuras)

| k | s (mm) | n | η | ηi 2008 | ηi 2024 | Atende 2008 | Atende 2024 | MRd 2024 (kN·m) | MSd/MRd 2024 |
| ---: | ---: | ---: | ---: | ---: | ---: | :---: | :---: | ---: | ---: |
| 1 | 274 | 16 | 0,541 | 0,519 | 0,280 | Atende | Atende | 607,7 | 51,3 % |
| 2 | 548 | 8 | 0,270 | 0,519 | 0,280 | **Não atende** | **Não atende** | 508,6 | 61,3 % |
| 3 | 822 | 5 | 0,169 | 0,519 | 0,280 | **Não atende** | **Não atende** | 452,4 | 68,9 % |

## Tabela 9 – Verificações da viga V2 segundo as edições de 2008 e de 2024

| Verificação | Solicitante (2008) | Resistente ou limite (2008) | Utilização (2008) | Solicitante (2024) | Resistente ou limite (2024) | Utilização (2024) |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: |
| Momento fletor, fase inicial | 149,11 kN·m | 250,66 kN·m | 59,5 % | 149,11 kN·m | 250,66 kN·m | 59,5 % |
| Força cortante, fase inicial | 66,27 kN | 643,58 kN | 10,3 % | 66,27 kN | 643,58 kN | 10,3 % |
| Grau de interação | ηi = 0,519 | η = 0,541 | 95,9 % | ηi = 0,280 | η = 0,406 | 69,0 % |
| Espaçamento dos conectores | 375 mm | 960 mm | 39,1 % | 375 mm | 960 mm | 39,1 % |
| Altura do conector | 76 mm (mínimo) | 100 mm | 76,0 % | 76 mm (mínimo) | 100 mm | 76,0 % |
| Momento fletor, fase final | 325,39 kN·m | 585,14 kN·m | 55,6 % | 325,39 kN·m | 550,33 kN·m | 59,1 % |
| Força cortante, fase final | 144,62 kN | 643,58 kN | 22,5 % | 144,62 kN | 643,58 kN | 22,5 % |
| Tensão na face inferior do perfil | 196,2 MPa | 345,0 MPa | 56,9 % | 200,3 MPa | 345,0 MPa | 58,1 % |
| Deslocamento máximo, δmax | 9,94 mm | 25,71 mm | 38,7 % | 10,51 mm | 25,71 mm | 40,9 % |
| Deslocamento δ2 + δ3, combinação rara | 7,96 mm | 25,71 mm | 31,0 % | 8,61 mm | 25,71 mm | 33,5 % |

Resultado: NBR 8800:2008 — **atende**; NBR 8800:2024 — **atende** a todas as verificações.

Fonte: elaborado pelo autor.

## Tabela 10 – Viga V2 segundo as edições de 2008 e de 2024

| Grandeza | ABNT NBR 8800:2008 | ABNT NBR 8800:2024 | Variação |
| :--- | ---: | ---: | ---: |
| QRd (kN) | 94,13 | 70,60 | −25,0 % |
| Fhd (kN) | 2 088,82 | 2 088,82 | 0,0 % |
| n entre o apoio e o meio do vão | 12 | 12 | 0,0 % |
| η | 0,541 | 0,406 | −25,0 % |
| ηi | 0,519 | 0,280 | −46,0 % |
| MRd da seção mista (kN·m) | 585,14 | 550,33 | −5,9 % |
| Ief (cm⁴) | 57 902 | 53 008 | −8,5 % |
| δmax (mm) | 9,94 | 10,51 | 5,7 % |
| σ na face inferior do perfil (MPa) | 196,2 | 200,3 | 2,1 % |

Fonte: elaborado pelo autor.

## Tabela 11 – Síntese das vigas V1 e V2 nas duas edições

| Grandeza | V1 (2008) | V1 (2024) | V2 (2008) | V2 (2024) |
| :--- | ---: | ---: | ---: | ---: |
| QRd (kN) | 70,60 | 70,60 | 94,13 | 70,60 |
| η | 0,541 | 0,541 | 0,541 | 0,406 |
| ηi | 0,519 | 0,280 | 0,519 | 0,280 |
| Margem η − ηi | 0,022 | 0,261 | 0,022 | 0,126 |
| nmin entre o apoio e o meio do vão | 16 | 9 | 12 | 9 |
| MRd da seção mista (kN·m) | 607,73 | 607,73 | 585,14 | 550,33 |
| δmax (mm) | 7,98 | 7,98 | 9,94 | 10,51 |
| Atende a todas as verificações | Sim | Sim | Sim | Sim |

Fonte: elaborado pelo autor.

## Apoio ao texto – grandezas intermediárias da viga V1

Ações lineares: g1 = 7,942 kN/m; qc = 2,80 kN/m; g2 = 4,34 kN/m; q = 9,10 kN/m.

| Grandeza | Símbolo | NBR 8800:2008 | NBR 8800:2024 | Unidade |
| :--- | :---: | ---: | ---: | :---: |
| Largura efetiva | $b_{ef}$ | 2 250 | 2 250 | mm |
| Momento solicitante, fase inicial | $M_{Sd,c}$ | 136,60 | 136,60 | kN·m |
| Comprimento destravado efetivo | $L_b$ | 0 | 0 | mm |
| $M_{Rd}$ por FLT | $M_{Rd,FLT}$ | 343,71 | 343,71 | kN·m |
| $M_{Rd}$ por FLM | $M_{Rd,FLM}$ | 343,71 | 343,71 | kN·m |
| $M_{Rd}$ por FLA | $M_{Rd,FLA}$ | 343,71 | 343,71 | kN·m |
| Momento resistente do perfil isolado | $M_{Rd,a}$ | 343,71 | 343,71 | kN·m |
| Força cortante resistente | $V_{Rd}$ | 643,58 | 643,58 | kN |
| Coeficientes de grupo e posição | $R_g \cdot R_p$ | 0,75 | 0,75 | — |
| Resistência de um conector | $Q_{Rd}$ | 70,60 | 70,60 | kN |
| Força de cisalhamento de cálculo | $F_{hd}$ | 2 088,82 | 2 088,82 | kN |
| Espaçamento adotado | $s$ | 274 | 274 | mm |
| Conectores entre apoio e meio do vão (adotados) | $n$ | 16 | 16 | un |
| Conectores para interação completa | $n_{compl}$ | 30 | 30 | un |
| Grau de interação | $\eta$ | 0,5408 | 0,5408 | — |
| Grau de interação mínimo | $\eta_i$ | 0,5186 | 0,2800 | — |
| Conectores mínimos entre apoio e meio do vão | $n_{min}$ | 16 | 9 | un |
| Momento solicitante, fase final | $M_{Sd}$ | 311,91 | 311,91 | kN·m |
| Compressão no concreto | $C_{cd}$ | 1 129,58 | 1 129,58 | kN |
| Compressão no perfil | $C_{ad}$ | 479,62 | 479,62 | kN |
| Altura do bloco comprimido na laje | $a$ | 27,56 | 27,56 | mm |
| LNP a partir do topo do perfil | $y_p$ | 10,06 | 10,06 | mm |
| Momento resistente da seção mista | $M_{Rd}$ | 607,73 | 607,73 | kN·m |
| Força cortante solicitante, fase final | $V_{Sd}$ | 138,63 | 138,63 | kN |
| Inércia homogeneizada, curta duração | $I_{tr}$ | 76 609 | 76 609 | cm⁴ |
| Inércia homogeneizada, longa duração | $I_{tr,\infty}$ | 57 546 | 57 546 | cm⁴ |
| Inércia efetiva, curta duração | $I_{ef}$ | 61 991 | 61 991 | cm⁴ |
| Inércia efetiva, longa duração | $I_{ef,\infty}$ | 47 973 | 47 973 | cm⁴ |
| Flecha de $g_1$ no perfil isolado | $\delta_{g1}$ | 15,88 | 15,88 | mm |
| Flecha das permanentes, curta duração | $\delta_1$ | 18,87 | 18,87 | mm |
| Flecha de longa duração | $\delta_2$ | 0,87 | 0,87 | mm |
| Flecha das variáveis (quase permanente) | $\delta_3$ | 3,24 | 3,24 | mm |
| Flecha total sem contraflecha | $\delta_1+\delta_2+\delta_3$ | 22,98 | 22,98 | mm |
| Contraflecha | $\delta_0$ | 15,00 | 15,00 | mm |
| Flecha máxima | $\delta_{max}$ | 7,98 | 7,98 | mm |
| Flecha pós-cura (combinação rara) | $\delta_2+\delta_3$ | 7,88 | 7,88 | mm |
| Limite $L/350$ | $\delta_{lim}$ | 25,71 | 25,71 | mm |
| Tensão na face inferior do perfil | $\sigma$ | 181,1 | 181,1 | MPa |

## Apoio ao texto – grandezas intermediárias da viga V2

Ações lineares: g1 = 8,910 kN/m; qc = 2,80 kN/m; g2 = 4,34 kN/m; q = 9,10 kN/m. Coeficientes equivalentes de g1: 1,2443 (construção) e 1,3443 (normal).

| Grandeza | Símbolo | NBR 8800:2008 | NBR 8800:2024 | Unidade |
| :--- | :---: | ---: | ---: | :---: |
| Largura efetiva | $b_{ef}$ | 2 250 | 2 250 | mm |
| Momento solicitante, fase inicial | $M_{Sd,c}$ | 149,11 | 149,11 | kN·m |
| Comprimento destravado efetivo | $L_b$ | 3 000 | 3 000 | mm |
| $M_{Rd}$ por FLT | $M_{Rd,FLT}$ | 250,66 | 250,66 | kN·m |
| $M_{Rd}$ por FLM | $M_{Rd,FLM}$ | 343,71 | 343,71 | kN·m |
| $M_{Rd}$ por FLA | $M_{Rd,FLA}$ | 343,71 | 343,71 | kN·m |
| Momento resistente do perfil isolado | $M_{Rd,a}$ | 250,66 | 250,66 | kN·m |
| Força cortante resistente | $V_{Rd}$ | 643,58 | 643,58 | kN |
| Coeficientes de grupo e posição | $R_g \cdot R_p$ | 1,00 | 0,75 | — |
| Resistência de um conector | $Q_{Rd}$ | 94,13 | 70,60 | kN |
| Força de cisalhamento de cálculo | $F_{hd}$ | 2 088,82 | 2 088,82 | kN |
| Espaçamento adotado | $s$ | 375 | 375 | mm |
| Conectores entre apoio e meio do vão (adotados) | $n$ | 12 | 12 | un |
| Conectores para interação completa | $n_{compl}$ | 23 | 30 | un |
| Grau de interação | $\eta$ | 0,5408 | 0,4056 | — |
| Grau de interação mínimo | $\eta_i$ | 0,5186 | 0,2800 | — |
| Conectores mínimos entre apoio e meio do vão | $n_{min}$ | 12 | 9 | un |
| Momento solicitante, fase final | $M_{Sd}$ | 325,39 | 325,39 | kN·m |
| Compressão no concreto | $C_{cd}$ | 1 129,58 | 847,18 | kN |
| Compressão no perfil | $C_{ad}$ | 479,62 | 620,82 | kN |
| Altura do bloco comprimido na laje | $a$ | 27,56 | 20,67 | mm |
| LNP a partir do topo do perfil | $y_p$ | 10,06 | 55,25 | mm |
| Momento resistente da seção mista | $M_{Rd}$ | 585,14 | 550,33 | kN·m |
| Força cortante solicitante, fase final | $V_{Sd}$ | 144,62 | 144,62 | kN |
| Inércia homogeneizada, curta duração | $I_{tr}$ | 71 049 | 71 049 | cm⁴ |
| Inércia homogeneizada, longa duração | $I_{tr,\infty}$ | 57 285 | 57 285 | cm⁴ |
| Inércia efetiva, curta duração | $I_{ef}$ | 57 902 | 53 008 | cm⁴ |
| Inércia efetiva, longa duração | $I_{ef,\infty}$ | 47 781 | 44 243 | cm⁴ |
| Flecha de $g_1$ no perfil isolado | $\delta_{g1}$ | 17,81 | 17,81 | mm |
| Flecha das permanentes, curta duração | $\delta_1$ | 21,01 | 21,31 | mm |
| Flecha de longa duração | $\delta_2$ | 0,68 | 0,69 | mm |
| Flecha das variáveis (quase permanente) | $\delta_3$ | 3,25 | 3,51 | mm |
| Flecha total sem contraflecha | $\delta_1+\delta_2+\delta_3$ | 24,94 | 25,51 | mm |
| Contraflecha | $\delta_0$ | 15,00 | 15,00 | mm |
| Flecha máxima | $\delta_{max}$ | 9,94 | 10,51 | mm |
| Flecha pós-cura (combinação rara) | $\delta_2+\delta_3$ | 7,96 | 8,61 | mm |
| Limite $L/350$ | $\delta_{lim}$ | 25,71 | 25,71 | mm |
| Tensão na face inferior do perfil | $\sigma$ | 196,2 | 200,3 | MPa |
