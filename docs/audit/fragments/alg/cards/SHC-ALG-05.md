# SHC-ALG-05 · candidate_impl: colapso piragráfico MORTO em somas ≥3 termos (guard erra contagem)

**Atalho/local afetado:** `candidate_impl` src/internal/trig_identities.cpp **l.879-881**:
```cpp
if (base.type() != NodeType::Add) return std::nullopt;
const auto collapsed = collapse_terms(flatten_add(base), budget);
if (!collapsed || collapsed->size() == base.args().size()) return std::nullopt;   // <-- l.881
```

**Mecânica do defeito (medido, dbg_hyper/dbg3):**
- Somas construídas por operadores são NESTED: `s2+c2+t2` serializa como `add(add(s2,c2),t2)`
  → `base.args().size()==2`. `flatten_add` achata para 3 termos; o colapso s²+c²→1 reduz para
  {replacement, t2} = 2 termos; o guard compara 2 == 2 ("nada reduziu") → nullopt.
- Consequência medida: `trig_id_candidate(s²+c²+tan²)` = null; `full_simplify` = entrada intacta
  (CO-20/TR-SIMP-08); idem hiperbólico h3 e quatro-termos com w extra (dbg3).
- MAS `equivalent(s²+c²+tan², 1+tan²)` = TRUE (CO-17; C6 mpmath PASS) — o caminho de PROVA usa
  outra机制 (rewrite+razão racional) e por isso não sofre. Output do simplify é ausência honesta,
  nunca valor errado → classe S3 (compleitude), não S1.

**Componente irmão (mesma classe):** pipeline single-shot de candidatas — `build_candidates`
(src/algebra/simplify.cpp ~l.246-260) aplica CADA transformação à expressão ORIGINAL; chains
canon→identity são perdidas. Gatilho medido: `-cosh²+sinh²` construído com literal zero
(`number(0)-c2+s2` → `add(add(0,-c2),s2)`, dbg_hyper): colapso bloqueado pelo MESMO guard l.881
(contagem pós-flatten vs args não-flat) e, mesmo sem o zero, a forma canônica que o fold produziria
não recebe o identity_transformation numa segunda rodada.

**Repro:** `.szwork/shc-alg/dbg3.exe`, `dbg_hyper.exe`; linhas p_collapse CO-17/CO-20 vs TR-PIN-04.
**Fix sugerido (não implementado — report-only):** comparar contra o nº de termos PÓS-flattening
(e.g. retornar o vetor flattened junto) + option de iterar candidatas até ponto fixo.

**Severidade: S3** (gap declarado de completude; sem valor errado publicado).