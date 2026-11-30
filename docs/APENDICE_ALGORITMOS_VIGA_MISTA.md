# APÊNDICE A — ALGORITMOS DA FERRAMENTA COMPUTACIONAL

Este apêndice descreve, em pseudocódigo e em fluxograma, as rotinas do motor de cálculo usadas na verificação de vigas mistas de aço e concreto biapoiadas. O texto acompanha a versão atual do código-fonte (`src/verificador.cpp` e `src/rotinas_nbr8800.cpp`). Quando as edições de 2008 e de 2024 da ABNT NBR 8800 diferem, a diferença é indicada no próprio algoritmo e resumida na Seção A.12.

## Convenções

- Unidades internas: N e mm. Os esforços são apresentados em kN e kN·m.
- `←` indica atribuição; `⌈x⌉` e `⌊x⌋` indicam arredondamento para cima e para baixo.
- Coeficientes de ponderação das resistências: $\gamma_{a1} = 1{,}10$ (aço), $\gamma_c = 1{,}40$ (concreto) e $\gamma_{cs} = 1{,}25$ (conectores).
- Coeficientes de ponderação das ações (valores padrão, editáveis): Fase 1, $\gamma_{g1} = 1{,}25$ e $\gamma_{q1} = 1{,}30$; Fase 2, $\gamma_{g1} = \gamma_{g2} = 1{,}40$ e $\gamma_{q2} = 1{,}50$.
- O perfil é I duplamente simétrico, de modo que $\rho = A_{fb}/A_{ft} = 0$ no grau de interação mínimo de 2024.
- Cada edição tem sua própria implementação (`nbr8800::v2008` e `nbr8800::v2024`). O verificador escolhe a implementação pela edição selecionada.
- Ficam fora deste apêndice as rotinas presentes no código mas não usadas na viga biapoiada: compressão do perfil e momento negativo com flambagem lateral com distorção.

---

## A.1 Fluxo geral da verificação (`verificar_viga_mista`)

**Entrada:** configuração da viga (perfil, aço, concreto, laje, conector, geometria, ações e edição da norma).
**Saída:** relatório com os resultados das Fases 1 e 2, dos conectores, da armadura de costura e do ELS, quadro de verificações e aprovação global.

```text
1.  Calcular as propriedades geométricas do perfil (A.2)
2.  bef ← bef informado, se > 0; senão Largura efetiva (A.2)
3.  FASE 1 (perfil isolado, concreto fresco)
      qSd1 ← γg1·g1 + γq1·q1
      MSd1 ← qSd1·L²/8 ;  VSd1 ← qSd1·L/2
      flt_dispensada ← (edição = 2024) E (laje = steel deck) E (não escorada)
      Lb,ef ← 0 se flt_dispensada; senão Lb
      MRd1 ← Momento resistente do perfil (A.3) com Lb,ef e Cb
      VRd  ← Força cortante resistente (A.4)
4.  CONECTORES
      QRd, Fhd, n_adotado, η ← Conectores (A.5)
5.  FASE 2 (seção mista)
      qSd2 ← γg1,2·g1 + γg2·g2 + γq2·q2
      MSd2 ← qSd2·L²/8 ;  VSd2 ← qSd2·L/2
      MRd2 ← Momento resistente positivo (A.6) com Fhd,con = η·Fhd
      VRd2 ← VRd                                (só o perfil resiste ao cortante)
      SE edição = 2024:
          ηi ← Grau de interação mínimo (A.7) com MSd2 e MRd2
          n_min ← Busca do número mínimo de conectores (A.8)
      SENÃO:
          ηi ← Grau de interação mínimo de 2008 (A.7)
          n_min ← ⌈ηi·Fhd/QRd⌉
6.  ARMADURA DE COSTURA (A.9) com η·Fhd
7.  ELS: flechas e tensão na mesa inferior (A.10 e A.11), com η adotado
8.  Montar o quadro de verificações (A.13)
    aprovado_global ← todos os itens aprovados
```

```mermaid
flowchart TD
    A["Entrada: VigaMistaConfig"] --> B["Propriedades do perfil e bef"]
    B --> C["Fase 1: qSd1, MSd1, VSd1"]
    C --> D{"2024 e steel deck e não escorada?"}
    D -- sim --> E["Lb,ef = 0 (FLT dispensada, L.6.3.2 a)"]
    D -- não --> F["Lb,ef = Lb"]
    E --> G["MRd1 do perfil (FLT, FLM, FLA) e VRd"]
    F --> G
    G --> H["Conectores: QRd, Fhd, n adotado, η"]
    H --> I["Fase 2: qSd2, MSd2, VSd2"]
    I --> J["MRd2 da seção mista com η·Fhd"]
    J --> K{"Edição 2024?"}
    K -- sim --> L["ηi com cr = MSd2/MRd2 e busca de n mínimo"]
    K -- não --> M["ηi de 2008 e n mínimo direto"]
    L --> N["Armadura de costura"]
    M --> N
    N --> O["ELS: flechas e tensão na mesa inferior"]
    O --> P["Quadro de verificações"]
    P --> Q{"Todos os itens atendem?"}
    Q -- sim --> R["Viga APROVADA"]
    Q -- não --> S["Viga REPROVADA"]
```

---

## A.2 Dados geométricos: propriedades do perfil e largura efetiva

**Propriedades do perfil.** Partindo de $d$, $b_f$, $t_f$, $t_w$ e $r$, o código calcula $A_g$, $I_x$, $I_y$, $W_x$, $Z_x$, $r_x$, $r_y$, $I_t$ e $C_w$. Também define as esbeltezas $\lambda_f = b_f/(2t_f)$ e $\lambda_w = d'/t_w$, e usa $C_w = t_f b_f^3 (d - t_f)^2/24$.

**Largura efetiva da laje** (O.2.2 / L.2.2):

```text
ENTRADA: L, viga de borda?, distâncias às vigas adjacentes (e, d), distância à borda
SAÍDA:   bef

SE viga de borda:
    bef ← min(L/8; dist_borda) + min(L/8; dist_viga_adjacente/2)
SENÃO:
    bef ← min(L/8; dist_esq/2) + min(L/8; dist_dir/2)
```

---

## A.3 Momento fletor resistente do perfil isolado (Fase 1)

**Entrada:** perfil, aço, $L_{b,ef}$, $C_b$, $\gamma_{a1}$.
**Saída:** $M_{Rd}$ e as resistências parciais FLT, FLM e FLA.

```text
1. Mpl ← min(Zx·fy ; 1,5·Wx·fy) ;  Mr ← 0,7·fy·Wx

2. FLT (flambagem lateral com torção)
   SE Lb,ef = 0:  MRd,FLT ← Mpl/γa1            (contenção contínua ou FLT dispensada)
   SENÃO:
       λ ← Lb,ef/ry ;  λp ← 1,76·√(E/fy) ;  β1 ← 0,7·fy·Wx/(E·It)
       2008: λr ← 1,38·√(Iy·It)/(ry·It·β1) · √(1 + √(1 + 27·Cw·β1²/Iy))
       2024: λr ← 1,38·Cb·√(Iy·It)/(ry·It·β1) · √(1 + √(1 + 27·Cw·β1²/(Cb²·Iy)))
       Mcr ← Cb·π²·E·Iy/Lb² · √(Cw/Iy·(1 + 0,039·It·Lb²/Cw))
       SE λ ≤ λp:      MRd,FLT ← Mpl/γa1
       SENÃO SE λ ≤ λr:
           2008: MRd,FLT ← (Cb/γa1)·[Mpl − (Mpl − Mr)·(λ − λp)/(λr − λp)]
           2024: MRd,FLT ← (1/γa1)·[Mpl − (Mpl − Mr)·(λ − λp)/(λr − λp)]
           MRd,FLT ← min(MRd,FLT ; Mpl/γa1)
       SENÃO:          MRd,FLT ← min(Mcr ; Mpl)/γa1

3. FLM (flambagem local da mesa), igual nas duas edições
   λf ← bf/(2tf) ;  λp ← 0,38·√(E/fy)
   laminado: λr ← 0,83·√(E/(0,7·fy))
   soldado:  kc ← clamp(4/√(h/tw); 0,35; 0,76) ;  λr ← 0,95·√(E/(0,7·fy/kc))
   SE λf ≤ λp:      MRd,FLM ← Mpl/γa1
   SENÃO SE λf ≤ λr: interpolação linear entre Mpl e Mr, limitada a Mpl/γa1
   SENÃO:          Mcr ← 0,69·E·Wx/λf² (laminado) ou 0,90·kc·E·Wx/λf² (soldado)
                   MRd,FLM ← min(Mcr ; Mpl)/γa1

4. FLA (flambagem local da alma)
   λw ← d'/tw ;  λp ← 3,76·√(E/fy) ;  λr ← 5,70·√(E/fy) ;  Mr,FLA ← fy·Wx
   SE λw ≤ λp:      MRd,FLA ← Mpl/γa1
   SENÃO SE λw ≤ λr: interpolação linear entre Mpl e Mr,FLA, limitada a Mpl/γa1
   SENÃO:          MRd,FLA ← 0  (alma esbelta: fora do escopo, reprova)

5. MRd ← min(MRd,FLT ; MRd,FLM ; MRd,FLA)
   perfil_esbelto ← algum dos três é nulo
```

```mermaid
flowchart TD
    A["Mpl = min(Zx·fy; 1,5·Wx·fy), Mr = 0,7·fy·Wx"] --> B{"Lb,ef = 0?"}
    B -- sim --> C["MRd,FLT = Mpl/γa1"]
    B -- não --> D["λ = Lb/ry; calcular λp, λr e Mcr"]
    D --> E{"λ ≤ λp?"}
    E -- sim --> C
    E -- não --> F{"λ ≤ λr?"}
    F -- sim --> G["Interpolação linear entre Mpl e Mr"]
    F -- não --> H["MRd,FLT = min(Mcr; Mpl)/γa1"]
    C --> I["FLM: λf = bf/2tf contra λp e λr"]
    G --> I
    H --> I
    I --> J["FLA: λw = d'/tw contra λp e λr"]
    J --> K{"λw > λr?"}
    K -- sim --> L["MRd,FLA = 0: perfil esbelto"]
    K -- não --> M["MRd = min(FLT; FLM; FLA)"]
    L --> M
```

---

## A.4 Força cortante resistente do perfil

**Entrada:** perfil, aço, espaçamento entre enrijecedores $a$ (0 = sem enrijecedores), $\gamma_{a1}$.
**Saída:** $V_{Rd}$. É a mesma resistência nas Fases 1 e 2.

```text
1. sem_enrijecedor ← (a = 0) OU (a/h > 3) OU (a/h > (260/(h/tw))²)
   SE sem_enrijecedor:  kv ← 5,00 (2008) | 5,34 (2024)
   SENÃO:               kv ← 5 + 5/(a/h)²
2. Vpl ← 0,60·d·tw·fy
3. λ ← λw ;  λp ← 1,10·√(kv·E/fy) ;  λr ← 1,37·√(kv·E/fy)
4. SE λ ≤ λp:       VRd ← Vpl/γa1
   SENÃO SE λ ≤ λr:  VRd ← (λp/λ)·Vpl/γa1
   SENÃO:           VRd ← 1,24·(λp/λ)²·Vpl/γa1
```

```mermaid
flowchart TD
    A["kv: 5,00 (2008) ou 5,34 (2024) sem enrijecedores"] --> B["Vpl = 0,6·d·tw·fy"]
    B --> C{"λ ≤ λp?"}
    C -- sim --> D["VRd = Vpl/γa1"]
    C -- não --> E{"λ ≤ λr?"}
    E -- sim --> F["VRd = (λp/λ)·Vpl/γa1"]
    E -- não --> G["VRd = 1,24·(λp/λ)²·Vpl/γa1"]
```

---

## A.5 Conectores de cisalhamento e grau de interação adotado

**Entrada:** perfil, aço, concreto ($f_{ck}$, $E_c$), laje (tipo, orientação das nervuras, $t_c$, $h_F$, $b_F$, $e_F$, $b_{ef}$), conector (tipo, $d$, $h$, $f_u$, $n_t$ por linha, $k$ nervuras entre linhas, $e_{mh}$, espaçamento informado), $L$.
**Saída:** $Q_{Rd}$, $F_{hd}$, espaçamento $s$, número adotado por semivão $n$, grau de interação $\eta$, número para interação completa e verificações geométricas.

```text
1. Força de cisalhamento longitudinal para interação completa
   ηc ← 1,00 (2008) | min(1; (40/fck)^(1/3)) (2024)
   Fhd ← min( Aa·fy/γa1 ; 0,85·ηc·(fck/γc)·bef·tc )

2. Resistência de um conector
   SE perfil U laminado:
       QRd ← 0,3·(tf,cs + 0,5·tw,cs)·Lcs·√(fck·Ec)/γcs
   SENÃO (pino com cabeça):
       Acs ← π·d²/4
       SE laje maciça:             Rg ← 1,00 ;  Rp ← 1,00 (2008) | 0,75 (2024)
       SENÃO SE nervuras perpendiculares:
           Rg ← 1,00 (nt = 1) | 0,85 (nt = 2) | 0,70 (nt ≥ 3)
           Rp ← 0,75 se emh ≥ 50 mm; senão 0,60
       SENÃO (nervuras paralelas):
           Rg ← 1,00 se bF/hF ≥ 1,5; senão 0,85 ;  Rp ← 0,75
       (Rg e Rp informados pelo usuário substituem os valores acima)
       QRd ← min( Acs·√(fck·Ec)/(2·γcs) ; Rg·Rp·Acs·fu/γcs )

3. Interação completa:  n_compl ← ⌈Fhd/QRd⌉  (por semivão)

4. Disposição adotada (dado de entrada do usuário)
   SE steel deck com nervuras perpendiculares:
       s ← k·eF ;  alerta_ancoragem ← s > 450 mm
       n ← ⌊(L/2)/s⌋·nt
   SENÃO SE espaçamento informado > 0:
       s ← s_informado ;  n ← ⌊(L/2)/s⌋·nt
   SENÃO:
       n ← n_compl ;  s ← (L/2)/⌈n_compl/nt⌉

5. η ← min(1; n·QRd/Fhd)

6. Limites de espaçamento longitudinal
   s_min ← 4d (steel deck) | 6d (laje maciça)       [perfil U: max(h; Lcs)]
   s_max ← min(8·(tc + hF); 915 mm) (deck perpendicular) | 8·(tc + hF)
   espaçamento_atende ← s_min ≤ s ≤ s_max

7. Verificações geométricas do pino
   h_min ← max(4d ; hF + 40 mm se steel deck)        → altura_atende ← h ≥ h_min
   cobrimento ← tc + hF − h                           → cobrimento_atende ← ≥ 10 mm
   diâmetro: d ≤ 19 mm com steel deck; d ≤ 2,5·tf se nt > 1
   transversal: bf,nec ← (nt − 1)·4d + 2·25 mm        → bf ≥ bf,nec
   nervuras paralelas:
       2008: largura no fundo da nervura max(20; bF − 0,40·hF) ≥ bf,nec
       2024: bF ≥ 50 + 4d·(nt − 1)
   perfil U com steel deck: não permitido
```

```mermaid
flowchart TD
    A["Fhd = min(Aa·fyd; 0,85·ηc·fcd·bef·tc)"] --> B{"Tipo de conector"}
    B -- "perfil U" --> C["QRd = 0,3·(tf + 0,5tw)·Lcs·√(fck·Ec)/γcs"]
    B -- "pino" --> D{"Tipo de laje"}
    D -- maciça --> E["Rg = 1,00; Rp = 1,00 (2008) ou 0,75 (2024)"]
    D -- "deck perpendicular" --> F["Rg por nt; Rp por emh"]
    D -- "deck paralelo" --> G["Rg por bF/hF; Rp = 0,75"]
    E --> H["QRd = min(concreto; Rg·Rp·Acs·fu/γcs)"]
    F --> H
    G --> H
    C --> I["n_compl = ⌈Fhd/QRd⌉"]
    H --> I
    I --> J{"Disposição"}
    J -- "deck perpendicular" --> K["s = k·eF; n = ⌊L/2s⌋·nt"]
    J -- "s informado" --> L["n = ⌊L/2s⌋·nt"]
    J -- "nada informado" --> M["n = n_compl"]
    K --> N["η = min(1; n·QRd/Fhd)"]
    L --> N
    M --> N
    N --> O["Limites de espaçamento e verificações geométricas"]
```

---

## A.6 Momento fletor resistente positivo da viga mista (Fase 2)

**Entrada:** perfil, aço, concreto, laje, força transmitida pela conexão $F_{hd,con} = \eta \cdot F_{hd}$.
**Saída:** $M_{Rd}$, caso de cálculo (a, b ou c), posição da linha neutra plástica $y_p$, altura comprimida da laje $a$.

```text
1. fyd ← fy/γa1 ;  fcd ← fck/γc
   ηc ← 1,00 (2008) | min(1; (40/fck)^(1/3)) (2024)
   Cc,max ← 0,85·ηc·fcd·bef·tc ;  Fa ← Aa·fyd ;  Fhd,max ← min(Cc,max; Fa)
   parcial ← Fhd,con < Fhd,max
   Ccd ← Fhd,con se parcial; senão Fhd,max ;  η ← Ccd/Fhd,max

2. SE λw ≤ 3,76·√(E/fy):                                   (alma compacta: análise plástica)
     SE NÃO parcial E Cc,max ≥ Fa:                         (caso a: LNP na laje)
         a   ← Fa/(0,85·ηc·fcd·bef)
         MRd ← Fa·(d/2 + hF + tc − a/2)
     SENÃO:                                                (caso b: LNP no perfil; caso c: interação parcial)
         a   ← Ccd/(0,85·ηc·fcd·bef) se parcial; senão tc
         Cad ← (Fa − Ccd)/2 ;  Tad ← Cad + Ccd
         SE Cad ≤ bf·tf·fyd:                               (LNP na mesa superior)
             yp ← Cad/(bf·fyd) ;  yc ← yp/2 ;  Ac ← bf·yp
         SENÃO:                                            (LNP na alma)
             yp ← tf + h·(Cad − bf·tf·fyd)/(h·tw·fyd)
             Ac ← bf·tf + tw·(yp − tf)
             yc ← [bf·tf²/2 + tw·(yp − tf)·(yp + tf)/2]/Ac
         yt  ← [Aa·d/2 − Ac·(d − yc)]/(Aa − Ac)             (centroide da parte tracionada, a partir da face inferior)
         MRd ← Cad·(d − yt − yc) + Ccd·(tc − a/2 + hF + d − yt)

3. SENÃO SE λw ≤ 5,70·√(E/fy):                             (alma semicompacta: análise elástica)
     seção homogeneizada de curta duração, n = E/Ec (A.10, passo 1)
     Wef,i ← Wx + √η·(Wtr,i − Wx)
     2008: MRd ← min( Wef,i·fyd ; n·Wtr,s·fcd )
     2024: MRd ← min( Wef,i·fyd ; n·Wtr,s·0,85·ηc·fcd )

4. SENÃO: alma esbelta, não aplicável (MRd ← 0, reprova)
```

```mermaid
flowchart TD
    A["Cc,max, Fa, Fhd,max; parcial = η·Fhd < Fhd,max"] --> B{"λw ≤ 3,76·√(E/fy)?"}
    B -- sim --> C{"Interação completa e Cc,max ≥ Fa?"}
    C -- sim --> D["Caso a: LNP na laje; MRd = Fa·(d/2 + hF + tc − a/2)"]
    C -- não --> E["Cad = (Fa − Ccd)/2"]
    E --> F{"Cad ≤ bf·tf·fyd?"}
    F -- sim --> G["LNP na mesa superior"]
    F -- não --> H["LNP na alma"]
    G --> I["yt e MRd = Cad·(d − yt − yc) + Ccd·braço"]
    H --> I
    B -- não --> J{"λw ≤ 5,70·√(E/fy)?"}
    J -- sim --> K["Seção homogeneizada; Wef = Wx + √η·(Wtr − Wx)"]
    K --> L["MRd = min(Wef·fyd; tensão limite no concreto)"]
    J -- não --> M["Alma esbelta: não aplicável"]
```

---

## A.7 Grau de interação mínimo

**Entrada:** aço, $L$, escorada, $M_{Sd}$, $M_{Rd}$ (estes dois só em 2024).
**Saída:** $\eta_i$.

```text
NBR 8800:2008 (O.2.3.1.1.2, mesas iguais)
    SE L > 25 m:  ηi ← 1,00
    SENÃO:        ηi ← clamp( 1 − E/(578·fy)·(0,75 − 0,03·L[m]) ; 0,40 ; 1,00 )

NBR 8800:2024 (L.2.3.1.1.2)
    cp   ← 1,00 se escorada; senão 0,85
    cr   ← clamp(MSd/MRd ; 0,70 ; 1,00)
    η0   ← 1 − E/(580·fy)·[0,75 − 0,45ρ − (0,030 − 0,015ρ)·L[m]]     (ρ = 0)
    ηlim ← 0,40·cr·(1 + 0,8ρ)
    ηi   ← min( 1 ; max(cp·cr²·η0 ; ηlim) )

Verificação (as duas edições): grau_interacao_atende ← η ≥ ηi
```

Em 2024, $\eta_i$ depende de $M_{Rd}$, e $M_{Rd}$ depende do grau de interação. Para a **verificação** isso não cria um ciclo. O usuário informa a disposição dos conectores, então $\eta$ é dado de entrada. O algoritmo calcula $M_{Rd}(\eta)$ (A.6), depois $c_r$ e $\eta_i$, e compara $\eta$ com $\eta_i$.

```mermaid
flowchart TD
    A["η adotado (A.5)"] --> B["MRd(η) (A.6)"]
    B --> C{"Edição"}
    C -- 2008 --> D["ηi = 1 − E/(578·fy)·(0,75 − 0,03L) ≥ 0,40"]
    C -- 2024 --> E["cp = 1,00 ou 0,85; cr = clamp(MSd/MRd; 0,70; 1,00)"]
    E --> F["η0 e ηlim = 0,40·cr"]
    F --> G["ηi = min(1; max(cp·cr²·η0; ηlim))"]
    D --> H{"η ≥ ηi?"}
    G --> H
    H -- sim --> I["Atende"]
    H -- não --> J["Não atende"]
```

---

## A.8 Número mínimo de conectores sugerido (NBR 8800:2024)

Esta rotina não interfere na verificação. Ela apenas informa ao usuário o menor número de conectores que atenderia ao grau mínimo. Quanto menos conectores, menor o $M_{Rd}$; com isso $c_r$ aumenta e $\eta_i$ também. Por isso, calcular $\lceil \eta_i \cdot F_{hd}/Q_{Rd} \rceil$ com o $\eta_i$ da disposição adotada pode dar um número que não atende. O código faz uma busca crescente. Como $\eta(n)$ cresce com $n$ e $\eta_i(n)$ não cresce, o primeiro $n$ que atende é o mínimo.

**Entrada:** $F_{hd}$, $Q_{Rd}$, $n_{compl}$, $M_{Sd}$, dados da seção.
**Saída:** $n_{min}$ por semivão e o $\eta_i$ correspondente.

```text
n_min ← n_compl                      (a interação completa sempre atende)
PARA n ← 1 ATÉ n_compl:
    ηn   ← min(1; n·QRd/Fhd)
    MRdn ← Momento resistente positivo (A.6) com Fhd,con = ηn·Fhd
    ηi,n ← Grau de interação mínimo 2024 (A.7) com MSd e MRdn
    SE ηn ≥ ηi,n:
        n_min ← n ;  ηi,sug ← ηi,n
        INTERROMPER
n_total,min ← 2·n_min
```

Na edição de 2008, $\eta_i$ não depende de $M_{Rd}$, e o código usa diretamente $n_{min} = \lceil \eta_i \cdot F_{hd}/Q_{Rd} \rceil$.

```mermaid
flowchart TD
    A["n = 1"] --> B["ηn = min(1; n·QRd/Fhd)"]
    B --> C["MRd(ηn)"]
    C --> D["ηi,n com cr = MSd/MRd(ηn)"]
    D --> E{"ηn ≥ ηi,n?"}
    E -- sim --> F["n_min = n"]
    E -- não --> G{"n < n_compl?"}
    G -- sim --> H["n = n + 1"]
    H --> B
    G -- não --> I["n_min = n_compl"]
```

---

## A.9 Armadura de costura (fendilhamento longitudinal da laje)

**Entrada:** laje, concreto, força transmitida $\eta \cdot F_{hd}$, $L$.
**Saída:** solicitação por unidade de comprimento, verificação das bielas e área de armadura transversal. O resultado fica no relatório, mas não entra no quadro de aprovação global.

```text
1. Lm ← L/2
   νSd ← η·Fhd/Lm                                 (kN/m)
2. ηc ← 1,00 (2008) | min(1; (40/fck)^(1/3)) (2024)
   νRd,max ← 0,20·ηc·(fck/γc)·tc ;  atende_bielas ← νSd ≤ νRd,max
3. As,cos ← νSd/fyd,arm   com fyd,arm = 500/1,15 MPa (CA-50)
   comprimento da barra ← bef/2
```

---

## A.10 Seção homogeneizada para o ELS

**Entrada:** perfil, laje, razão modular $n$.
**Saída:** linha neutra elástica $y_{LN}$ (medida a partir da face inferior do perfil), $I_{tr}$, $W_{tr,i}$, $W_{tr,s}$.

```text
1. btr ← bef/n ;  topo ← d + hF + tc
2. y0 ← [Aa·d/2 + btr·tc·(d + hF + tc/2)]/(Aa + btr·tc)   (supondo toda a laje comprimida)
3. SE y0 > d + hF (linha neutra dentro da laje; concreto tracionado desprezado):
       D  ← tc + hF + d/2
       x  ← [−Aa + √(Aa² + 2·btr·Aa·D)]/btr          (equilíbrio btr·x²/2 = Aa·(D − x))
       yLN ← topo − x
       Itr ← btr·x³/3 + Ix + Aa·(D − x)²
   SENÃO:
       yLN ← y0
       Itr ← Ix + Aa·(y0 − d/2)² + btr·tc³/12 + btr·tc·(d + hF + tc/2 − y0)²
4. Wtr,i ← Itr/yLN ;  Wtr,s ← Itr/(topo − yLN)
```

---

## A.11 Flechas e tensão na mesa inferior (ELS)

**Entrada:** perfil, laje, $E_c$, $L$, $g_1$ (peso próprio e concreto da Fase 1), $g_2$ (permanentes da Fase 2), $q$, $\psi_1$, $\psi_2$, $\eta$, escorada, contraflecha, combinações escolhidas para a flecha máxima e para a flecha de danos, alvenaria solidarizada.
**Saída:** parcelas de flecha, $\delta_{max}$, $\delta_2 + \delta_3$, tensão na mesa inferior e verificações.

```text
1. Seções homogeneizadas (A.10)
     curta duração: n ← E/Ec ;  longa duração: n∞ ← 3·E/Ec
2. Interação parcial
     Ief  ← Ix + √η·(Itr − Ix) ;     Ief,∞  ← Ix + √η·(Itr,∞ − Ix)
     Wef  ← Wx + √η·(Wtr,i − Wx) ;   Wef,∞  ← Wx + √η·(Wtr,i,∞ − Wx)
     k ← 5·L⁴/(384·E) ;  f ← 1/Ief,∞ − 1/Ief      (parcela de fluência)
3. Ações permanentes
     SE não escorada:
         δg1 ← k·g1/Ix ;  δ1 ← δg1 + k·g2/Ief ;  δfl ← k·g2·f
     SENÃO:
         δg1 ← 0 ;  δ1 ← k·(g1 + g2)/Ief ;  δfl ← k·(g1 + g2)·f
     δ2 ← δfl  (+ δsh, ver nota)
4. Ação variável, para cada combinação c ∈ {flecha máxima, danos}
     ψc ← ψ2 (quase permanente) | ψ1 (frequente) | 1,0 (rara)
     δ3(c) ← k·ψc·q/Ief + k·ψ2·q·f
5. Verificação das flechas (Anexo B / Tabela B.1)
     δ0 ← min(contraflecha ; δ1)
     δmax ← δ1 + δ2 + δ3(máx) − δ0 ;  limite ← L/350
     δdano ← δ2 + δ3(danos) ;  limite_dano ← min(L/350 ; 15 mm) se alvenaria solidarizada; senão L/350
     contraflecha sugerida ← ⌊δg1/5⌋·5 mm
6. Tensão na mesa inferior (combinação rara, O.2.3.2 b / L.2.3.2 b)
     Mg1 ← g1·L²/8 ;  Mg2 ← g2·L²/8 ;  Mq ← q·L²/8
     SE não escorada:  σ ← Mg1/Wx + Mg2/Wef,∞ + Mq/Wef
     SENÃO:            σ ← (Mg1 + Mg2)/Wef,∞ + Mq/Wef
     tensao_atende ← σ ≤ fy
```

**Nota sobre a retração.** A ABNT NBR 8800 não exige o cálculo da flecha de retração, e ela não faz parte da verificação deste trabalho. O código mantém essa parcela apenas como opção, desligada por padrão e sem controle na interface, para reproduzir o exemplo de Carvalho (2024). Quando ligada, segue o comentário I3 da AISC 360-16: $P_{sh} = \varepsilon_{sh} \cdot (E_c/3) \cdot b_{ef} \cdot t_c$, $e_{sh} = d + h_F + t_c/2 - y_{LN,\infty}$ e $\delta_{sh} = P_{sh} \cdot e_{sh} \cdot L^2/(8 E \cdot I_{ef,\infty})$, somada a $\delta_2$.

```mermaid
flowchart TD
    A["Seções homogeneizadas: n = E/Ec e 3E/Ec"] --> B["Ief, Ief,∞, Wef, Wef,∞ com √η"]
    B --> C{"Escorada?"}
    C -- não --> D["δ1 = k·g1/Ix + k·g2/Ief; δ2 = k·g2·f"]
    C -- sim --> E["δ1 = k·(g1 + g2)/Ief; δ2 = k·(g1 + g2)·f"]
    D --> F["δ3 para flecha máxima e para danos"]
    E --> F
    F --> G["δmax = δ1 + δ2 + δ3 − δ0 ≤ L/350"]
    G --> H["δ2 + δ3 ≤ L/350 ou 15 mm com alvenaria"]
    H --> I["σ na mesa inferior ≤ fy"]
```

---

## A.12 Diferenças entre as edições tratadas no código

| Aspecto | NBR 8800:2008 | NBR 8800:2024 |
|---|---|---|
| Módulo do concreto | $E_c = 4760\sqrt{f_{ck}}$ | $E_c = 0{,}85 \cdot \alpha_E \cdot 5600\sqrt{f_{ck}}$ |
| Redutor $\eta_c$ do concreto | 1,00 | $\min[1; (40/f_{ck})^{1/3}]$ |
| FLT na Fase 1 com *steel deck* não escorado | verificada com $L_b$ informado | dispensada (L.6.3.2 a) |
| FLT: $C_b$ | multiplica a interpolação | entra em $\lambda_r$ |
| $k_v$ sem enrijecedores | 5,00 | 5,34 |
| $R_p$, pino em laje maciça | 1,00 | 0,75 |
| Pino em nervura paralela | largura no fundo $\geq (n_t-1) 4d + 50$ | $b_F \geq 50 + 4d(n_t - 1)$ |
| Grau de interação mínimo | só depende de $f_y$ e $L$ | depende de $c_p$ e de $c_r = M_{Sd}/M_{Rd}$ |
| Número mínimo de conectores | expressão direta | busca crescente (A.8) |
| Alma semicompacta, limite no concreto | $f_{cd}$ | $0{,}85 \eta_c f_{cd}$ |

---

## A.13 Quadro de verificações e aprovação global

Cada item compara a solicitação ou o valor exigido com a resistência ou o valor disponível. A viga é aprovada quando todos os itens atendem.

| Item | Solicitação / exigido | Resistência / disponível | Critério |
|---|---|---|---|
| Flexão, Fase 1 | $M_{Sd,1}$ | $M_{Rd}$ do perfil (A.3) | $M_{Sd,1} \leq M_{Rd}$ e perfil não esbelto |
| Cortante, Fase 1 | $V_{Sd,1}$ | $V_{Rd}$ (A.4) | $V_{Sd,1} \leq V_{Rd}$ |
| Grau de interação | $\eta_i$ (A.7) | $\eta$ adotado (A.5) | $\eta \geq \eta_i$ |
| Espaçamento longitudinal | $s$ | $s_{min}$ e $s_{max}$ | $s_{min} \leq s \leq s_{max}$ |
| Altura e cobrimento do conector | $h_{min}$ | $h$ | altura, cobrimento e diâmetro atendem |
| Geometria transversal | $b_{f,nec}$ | $b_f$ (ou largura da nervura) | largura disponível $\geq$ necessária |
| Flexão, Fase 2 | $M_{Sd,2}$ | $M_{Rd}$ misto (A.6) | $M_{Sd,2} \leq M_{Rd}$ e seção aplicável |
| Cortante, Fase 2 | $V_{Sd,2}$ | $V_{Rd}$ do perfil | $V_{Sd,2} \leq V_{Rd}$ |
| Tensão na mesa inferior (ELS) | $\sigma$ | $f_y$ | $\sigma \leq f_y$ |
| Flecha máxima (ELS) | $\delta_{max}$ | $L/350$ | $\delta_{max} \leq L/350$ |
| Flecha de danos (ELS) | $\delta_2 + \delta_3$ | $L/350$ ou 15 mm | $\delta_2 + \delta_3 \leq$ limite |
