# SHC-ALG-01 · collect() — SEMENTE (iii-a): GENÉRICO ou FORMA-CASADA?

**Atalho auditado:** `collect`/`collect_report` (src/algebra/polynomial.cpp, lote 35eaba5 ~+67 linhas:
`collected_term`/`collect_powers` sobre `pv_split`+`KFrac`).

**Hipótese:** o agrupamento por potência seria forma-casada (só coef numérico + x puro).

**Veredito: REFUTADO — é REGRA GENÉRICA.** O motor canoniza via `canon_polynomial` e agrupa por
monômio canônico (`pv_split`: posição == expoente da variável-principal; resto = coeficiente em
Fração canônica K). Coeficientes simbólicos/paramétricos fundem de verdade (`a·x+b·x → x·(a+b)`);
atomos transcendentes entram opacos e o agrupamento vale (`sin(x)·x+sin(x) → (sin(x)+1)·x`,
CL-07/08/09); fusão de semelhantes exata (CL-18 `2x²+3x²→5x²`).

**Evidência (.szwork/shc-alg/p_collect.jsonl, 20 variantes):**
| grupo | resultado |
|---|---|
| CL-01..03,10,17,18 baseline/params/fusão | agrupamento correto (coef K renderizado) |
| CL-04..06 potências negativas/fracionárias | AUSÊNCIA NOMEADA `outside_polynomial_domain`, identidade preservada (honesto; Laurent/frac fora do domínio declarado) |
| CL-07..09 transcendentes como átomos-coef | agrupa corretamente |
| CL-11 multi-variável {x,y} | funciona ((x²+1)y+xy²… forma coletada) |
| CL-12 variável composta | recusa nomeada `non_atomic_variable` (COR-02) |
| CL-13 termos O(...) (BigO) | atravessam INERTES sem agrupar — report=None (S5 informacional: BigO não tem semântica de coef K) |
| CL-15/16 coefficient/coefficient_list/degree | Wolfram-like coerente; degree(sen x+x) honestamente non-poly |

**Severidade: OK** (ausências dos vizinhos = lacunas S5 declaradas de escopo: Laurent/racionais em x,
álgebra de termo-O). Nenhum valor errado; canal DES-12 nomeia cada recusa.