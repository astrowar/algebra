# Funções não interpretadas — design

Documento de design companion de `PLANO_FUNCOES_IMPLICITAS.md` (que traz a análise
crítica e os batches). Aqui ficam as IDEIAS documentadas como contratos desta árvore:
o mecanismo, a semântica, os exemplos e as fronteiras. Filosofia da casa sempre no
comando: recusa honesta em vez de fabricar; hipótese registrada nunca suposta em
silêncio; ROM estática (`-fno-exceptions -fno-rtti`, alvo ESP32).

## 1. Conceito

Uma **função não interpretada** existe no CAS sem expressão fechada: o usuário fornece
apenas **axiomas** — relações funcionais com domínio quantificado — e o CAS usa esses
axiomas para avaliar, simplificar e deduzir. Exemplo canônico:

```
f(x) = x·f(x−1)        (∀x ∈ ℝ, ou ∀x ∈ ℤ⁺ — o domínio MUDA o que é verdadadeiro)
f(0)  = 0              (condição de contorno / nó)
```

Disso segue `f(1)=0`, `f(2)=0`, … e até `∀n∈ℕ₀, f(n)=0` — mas **não** segue
`f(x)=0 para todo real`: as premissas não cobrem esse passo. A fronteira entre o que
se deduz e o que fica Unknown é o produto, não um detalhe.

## 2. Catálogo de mecanismos (o que o usuário pode declarar)

| Mecanismo | Exemplo | Uso pelo CAS | Batch |
|---|---|---|---|
| Definição explícita | `f(x) := x²+1` | avaliação direta (**já existe**: `define_function`) | — |
| Relação funcional | `f(x) = x·f(x−1)` | expansão dirigida / avaliação literal | A+B |
| Condição de contorno | `f(0) = 0` | fecha a recorrência em literais | A+B |
| Paridade | `f(−x) = f(x)` | reflexões (twin de `funclib::Parity`) | D+famílias |
| Periodicidade | `f(x+2π) = f(x)` | redução de argumento | futuro |
| Aditividade | `f(x+y) = f(x)+f(y)` | `f(0)=0`, `f(nx)=n·f(x)`; `f(x)=cx` só com continuidade | futuro |
| Propriedade diferencial | `f′(x) = f(x)` | `f″=f`, `∫f = f+C`; `f=eˣ` só no domínio real+c-respectivo | futuro |
| Equação multiplicativa | `f(x+y)=f(x)·f(y)` | `f(2x)=f(x)²`, `f(−x)=1/f(x)`, `f≠0` dedutível | futuro |
| Restrição de domínio | `x ∈ ℕ` | valida toda dedução acima | D |

Regra de ouro (já praticada nas famílias de regras): cada mecânico vive em **um** lugar
e todo consumidor o alcança pelo mesmo despacho — nativos e funções de usuário
compartILHAM o vocabulário (`Parity`, `FunctionSemantics`, condições).

## 3. Semântica dos resultados — mapeamento para o que já existe

O blueprint externo propõe `PROVED/DISPROVED/UNKNOWN/INCONSISTENT/RESOURCE_LIMIT`.
NÃO criamos um novo sistema de vereditos: mapeamos sobre os existentes.

| Blueprint | Nesta árvore | Onde |
|---|---|---|
| PROVED | `EqualityStatus::Equal` (com certificado quando aplicável) | `equality/` |
| DISPROVED | `EqualityStatus::NotEqual` (witness de refutação) | `equality/` |
| UNKNOWN | `EqualityStatus::Unknown` + motivo | `equality/` |
| RESOURCE_LIMIT | `RewriteStop::ResourceLimit` / budget de firing | `rewrite/replace.cpp` |
| INCONSISTENT | contradição detectável entre axiomas via `check_equality` sob contexto comum (Batch C); relatório de conflito é apresentação, não veredito novo | — |

Portanto `prove(f(10)==0)` **é** `check_equality(f(10), 0, ctx{axiomas}) == Equal`, e
`f(x)=γ(x+1)` responde `Unknown` — exatamente como o blueprint exige, sem motor paralelo.

## 4. Formato dos axiomas (Batch A)

Em AST, nunca strings (decisão da casa — ver §4 do blueprint quanto a JSON; aqui o
"JSON" seria o próprio `Expr`):

```cpp
struct Axiom {
    UExpr lhs;                    // f(x)            — padrão universal
    UExpr rhs;                    // x·f(x−1)
    Condition domain;             // parse_condition("x > 0") / membership ℕ (Batch D)
    std::string id;               // rastreabilidade ("A1") p/ relatório de conflito
};
using AxiomSet = std::vector<Axiom>;   // por função, junto do FunctionDefinition
```

- Variáveis livres de um axioma são **universalmente quantificadas** no domínio
  declarado — sem domínio declarado, o axioma é recusado (consistência depende disso;
  ver §5.1).
- Axiomas NÃO são regras executáveis armazenas: a geração de regra dirigida
  (pattern/replacement com orçamento) acontece no ponto de uso (Batch B/C), como o
  blueprint bem sugere — armazenamento declarativo, execução derivada.

## 5. Fronteiras matemáticas registradas (antes de codar expectativas)

### 5.1 Consistência é relativa ao domínio
`f(x)=x·f(x−1)` + `f(0)=1`:
- universal sobre **ℝ** → contraditório (x=0 dá f(0)=0·f(−1)=0 ≠ 1) → INCONSISTENT legítimo;
- restrito a **ℤ⁺** → consistente (é a recorrência do fatorial/Γ).
Consequência de design: o campo `domain` do `Axiom` não é opcional decorativo — é o que
torna o veredito de contradição significante.

### 5.2 Identificação de Γ permanece Unknown
Recorrência + `f(0)=1` NÃO identificam γ no domínio real (falta log-convexidade /
Bohr–Mollerup). O CAS responde `Unknown`; nunca "gamma(x+1)". Quando `Gamma` existir de
verdade (`TODO_CAPACIDAD` §4), a ponte será um axioma adicional, não heurística.

### 5.3 Aditividade não implica linearity sem hipótese
`f(x+y)=f(x)+f(y)` ⊢ `f(0)=0`, `f(−x)=−f(x)`, `f(nx)=n·f(x)` (n inteiro).
`f(x)=c·x` exige continuidade — hipótese `continuous` já transportada pelo
`UserFunctionProps`; registrada, nunca suposta.

### 5.4 Indução simbólica (6b) fica fora
`∀n∈ℕ₀, f(n)=0` por indução exige teoria de domínio inteiro + motor indutivo: research
work. O recorte viável AGORA é 6a — avaliação literal (`f(5)` desdobra até o nó sob
budget). Nada de meio-caminho que emita PROVADO simulado.

## 6. Rejeições (não-fazer, com motivo)

- **SMT / e-graphs / equality saturation / Knuth–Bendix**: dependência externa ou custo
  de ROM incompatível com a biblioteca estática embedded. O motor de igualdade próprio
  (tiers + witness + certificados) cobre o caso central.
- **Prova automática de terminação/confluência de CTRS**: substituída pelo par
  orçamento + `CycleDetected` que já existe na reescrita. Para este alvo, budget é a
  resposta certa; prova de terminação é over-engineering registrado.

## 7. Ligação com o existente

- `define_function` (`rules/definitions.hpp`) continua sendo o caminho da definição
  EXPLÍCITA; axiomas são a camada adjacente (relação funcional), não substituição.
- `funclib::Entry`/famílias em `src/rules/` seguem donos do conhecimento dos built-ins;
  Batch C passa os axiomas de usuário ao `EqualityContext.functions` — mesmo canal das
  `FunctionSemantics` de hoje.
- A tabela de aceitação do blueprint (f(100)=0 → PROVED; f(−1)=0 → UNKNOWN; f(2)=1 →
  DISPROVED; paridade/periodicidades/aditividade…) vira bateria de testes do Batch B/C
  em `tests/expression_axiom_tests.cpp`, com IDs AXM-xx no estilo PV/RF/UD da casa.