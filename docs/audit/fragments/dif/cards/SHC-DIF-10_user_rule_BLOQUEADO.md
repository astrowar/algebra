# SHC-DIF-10 — user rule `h(t):=t+1` : caso BLOQUEADO (referencia independente indisponivel)

**Severidade:** **BLOQUEADO** (não classificado — nada foi observado de errado no produto)
**Base:** `467de06` · **Frente:** shc-dif · **Fragmento:** `SHC-DIF-10`

## Motivo concreto do bloqueio
O verificador independente precisa de uma referencia que **não dependa do produto auditado**.
Para este caso a função é uma **regra de usuário** publicada sob o nó opaco `cfn:h`:

```
DER-A12-user-rule-h :: sem referencia (exata nem numerica): nó opaco cfn:h
```

A gramática traduzível cobre `rat/sym/const/add/mul/pow/{sin,cos,tan,exp,log,asin,acos,atan,
sinh,cosh,tanh,gamma,abs}`; regras de usuário definidas pelo próprio consumidor ficam fora dela,
e reimplementá-las no verificador violaria a independência da evidência.

## O que foi tentado
1. referência exata simbólica (SymPy) sobre `f` do probe → Skip (nó opaco);
2. degradação para evidencia numerica rotulada (diferença central / FTC) → também depende de
   avaliar o nó opaco;
3. golden externo → a nota traz apenas `golden 1/1` sem contexto verificável independentemente.

## Como destravar (proposta, NÃO executada nesta missão REPORT-ONLY)
(a) expor a definição da regra de usuario em forma simbolica consumível pelo verificador, ou
(b) um golden externo (ex.: `tests/...`) pinando `d/dx h(x)` — arquivo de produto/teste, fora do
escrito desta missão (coabitação com outro agente em `tests/**`).

## Status
Fica na **lista final de BLOQUEADOS** do relatório-mestre §8/anexo e em `report.md`.
**Não** conta como falha do produto e **não** recebe severidade S1–S5.
