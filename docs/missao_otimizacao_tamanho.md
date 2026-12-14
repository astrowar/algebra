# Missão consolidada: Otimização de tamanho (flash) e memória (RAM) do SymMath

> Texto canônico único — substitui integralmente o brief original + os steerings posteriores.
> Especificação-base do usuário preservada; adaptações ao repo fundidas no corpo (marcadas ⟦ADAP⟧).

## 1. Objetivo
Reduzir, de forma MEDIDA e SEGURA, flash do alvo embarcado e RAM (estática, heap, pilha), sem alterar comportamento.

- Primária: bytes de flash do alvo embarcado (baseline histórico 44.046 B via build-embed MinGW; teto contratual 65.536 B no portão ctest — números COMPARATIVOS, ver §3.0).
- Secundárias em ordem: RAM estática (.data+.bss); pico de heap e alocações/operação; profundidade de pilha das recursivas (canon, derivação, integração); linhas de código só como desempate.
- Nenhuma mudança vale por parecer mais limpa. Só vale se a medição melhorar.

## 2. Regras invioláveis (violou, reverte)
1. Additive-only: include/symmath/** só RECEBE declarações novas; nunca alterar/remover assinatura, enum ou tipo públicos. Exigiu? → PROPOSTA no relatório, não implementa.
2. Sem inversão de camada: src/internal/** (especialmente poly_canon — kernel do oráculo) não chama API pública salvo TODAS as condições de §5.3.
3. Ausência > palpite: nenhuma ausência (nullopt/NotSupported/false honesto) vira valor fabricado, nem o contrário.
4. Goldens intocáveis: proibido editar/afrouxar/regenerar goldens para passar; especialmente D01/D04 e adversariais de core_integrity_test.cpp. Golden que quebra = mudança errada.
5. F10: BoundKind::Estimated nunca promovido a Rigorous.
6. Ordem de avaliação e semântica de falha preservadas (abortar no primeiro nullopt; mesmo CanonBudget; mesma ordem dos operandos — afeta chave canônica de monômios).
7. Uma mudança por vez. ⟦ADAP-A⟧ Commit individual via mantenedor-docs com GATE DE ACK: espera o hash da mudança N commitada antes de iniciar N+1 (evita revert em cascata no working tree). Este agente NUNCA escreve git diretamente.
8. Medir no alvo; ⟦ADAP-B⟧ dois proxies lado a (§3.0). Host serve só triagem relativa.
9. Não tocar arquivos de frentes ativas (manifest, TODO.md — decisões consolidadas no §DEC deste mesmo arquivo) sem necessidade direta; conflito → parar e relatar.
10. Sem dependências novas, flags globais novas no build do repo, -ffast-math ou mudanças em resultados numéricos/ordenamento canônico.

⟦ADAP-E⟧ EXCLUSÕES TEMPORÁRIAS até as decisões marcadas executarem: poly_canon.cpp (DEC-02/08), trig_identities.cpp (DEC-04/06), calc_detail.cpp fold_sum (N3). Começar pelos módulos intocados por decisão; poly_canon por ÚLTIMO (fold_operands mora lá).

## 3. Medição (antes de qualquer edição)
⟦ADAP-B⟧ 3.0 DUAL-PROXY: todo número reportado em DUAS colunas — (a) MinGW/build-embed (compatível com histórico 44.046 B; COFF oscilante) e (b) WSL Ubuntu/Linux ELF (build-wsl dedicado: GCC -Oz/-Os + -ffunction-sections -fdata-sections -Wl,--gc-sections + -fno-exceptions -fno-rtti + -DSYMMATH_NO_EXCEPTIONS -DSYMMATH_NO_IO). Reprodução dupla roda no ELF estável. Ranking divergente entre proxies → decisão humana governa.

3.1 Baseline docs/size_ledger.md: HEAD; size_budget/module_budget; size -A e nm --size-sort -S (top-60 símbolos COM módulo de cada um); config exata de compilação dos dois builds; reprodutibilidade medida 2×; desvio proxy declarado como aproximação (inline/libstdc++ diferem de xtensa).

3.2 ctest completo verde ANTES de começar (MinGW canônico; nenhum teste pulado). Base quebrada → parar e relatar.

3.3 RAM dinâmica host (WSL preferencial): hook new/delete contando alocações+pico num conjunto fixo (provas + derivada/limite); pilha via -fstack-usage nos caminhos recursivos. ⟦ADAP-C⟧ esses números são SOMENTE comparativos antes/depois (ponteiros 8B x86-64 vs 4B ESP32 sobrestimam estruturas) — nunca absolutos, nunca contra orçamento real do chip.

⟦ADAP-B2⟧ LTO: mensurável em Linux (indisponível no MinGW) — medir delta num build-wsl experimental e registrar como DADO DE PROPOSTA (§9); não aplicar flags novas aos builds do repo.

⟦ADAP-B3⟧ Xtensa: verificar toolchain no WSL (~/.espressif, which xtensa-esp32-elf-gcc); NÃO instalar sozinho; ausente → alavanca sugerida no relatório com estimativa (usuário mencionou ter hardware; verificação real agendada quando disponível). Mudanças aceitas via proxy entram como 'proxy-accepted'; regressão no xtensa real vira candidata a revert. Aceitação exige redução também dos SÍMBOLOS AFETADOS (nm --size-sort), não só do total oscilante. Proibido comparar números de proxy com o teto de 65.536 B ou tratar 44.046 como xtensa confirmado.

## 4. Descoberta de candidatos (fontes em ordem)
1. Top 20–60 símbolos do ELF embarcado (atacar o que pesa, não o que incomoda).
2. Instanciações de template duplicadas (nm -C).
3. Funções quase idênticas entre módulos (jscpd/PMD-CPD só geram LISTA; nunca decisão).
4. Padrões repetidos: acumular-com-optional+abort-no-primeiro-nulopty; fold manual; conversões Expression↔RatZ repetidas; cópias de args().
5. Cópias evitáveis: const auto x = expr.args() vs span/const&; vector por valor em assinaturas internas; reserve() ausente.
6. RAM estática: static não-const → constexpr/const (vão p/ flash); buffers estáticos sobredimensionados.
7. Overhead de abstração: std::function, iostream, string formatado, exceções/RTTI nos caminhos do kernel.
8. Código morto não removido pelo linker — confirmar pelo .map (Linux), não por impressão.

Ledger: arquivo:linha, categoria, ganho ESTIMADO, risco (baixo/médio/alto), regra §2 relevante; ordenar por ganho/risco. ⟦ADAP-F⟧ Expectativa calibrada do usuário: helpers deduplicados rendem dezenas–poucas centenas de bytes; ganhos GRANDES tendem a vir de std::function, templates duplicados e tabelas static não-const. Parar com ganhos pequenos + 5 rejeitados consecutivos é resultado VÁLIDO — não forçar escopo.

## 5. Classificação
5.1 Risco baixo preferido: helper interno duplicado→helper único static/anônimo/template-inline; cópia→span/const&; imutável→constexpr/const; templates→corpo não-template compartilhado.
5.2 Risco médio (verificação extra): unificar funções parecidas (confirmar EQUIVALÊNCIA incluindo budget, ordem, condição de falha); qualquer mudança em poly_canon/trig_identities/calc_detail(fold_sum)/oráculo — caminhos quentes COM regressão documentada (docs/TODO.md §INT-PAR, antes parametric_audit.md). [(de fora até as exclusões §2 liberarem)]
5.3 Código interno pode usar API pública só com TODAS: sem ciclo de dependência; função pública estável+golden próprio; sem heap/nó Expression intermediário no caminho; aceita acumulador (RatZ) sem boxing; preserva saída antecipada/ordem/CanonBudget&; delta flash e alocações ≤0 medido. Falhou um → helper INTERNO compartilhado (try_fold template lambda inline, sem std::function). Extrair só se padrão aparece em ≥3 lugares.
5.4 Proibido (relatar como proposta): mudar superfície pública; remover/silenciar modo de falha; trocar ℚ/bignum por double; alterar ordem canônica; reescritas amplas de quentes sem ganho medido anterior.

## 6. Ciclo por mudança (idêntico toda iteração)
1. Próximo candidato do ledger (maior ganho/risco; respeitando exclusões §2).
2. Teste de caracterização ANTES pine o comportamento atual (falhas/nullopt/budget esgotado) se não existir.
3. UMA mudança mínima.
4. Compilar AMBOS proxies + medir (size_budget/module_budget no MinGW; size -A/nm no WSL).
5. ctest completo + goldens + conformidade + inventários API (api_docs_inventory/api_surface_signatures); regeneração de golden proibida.
6. RAM dinâmica (comparativa) + frame de pilha da função alterada.
7. ACEITA se: flash↓≥64B OU RAM mensurável sem custo de complexidade, E símbolos afetados ↓ (--size-sort), E nenhuma secundária piorou, E 100% verde, E regra §2 intacta. Senão REVERTE (edição-de-volta; motivo registrado).
8. mantenedor-docs commita: 'perf(size): <o que> [-<N>B flash(proxy-minGW/proxy-wsl), <±M>B RAM, <±K> allocs]'; corpo cita ledger+befores/afters+comandos. AGUARDAR ACK antes do próximo passo.
9. Atualizar docs/size_ledger.md (baseline corrente, feito/rejeitado e porquê).

## 7. Limiares e política de rejeição
Aceitar só ≥64 B flash OU RAM mensurável sem custo. <64B+aumenta complexidade → rejeitar. Oscilação: repetir 2×; irreproduzível → rejeitar. Flash↓+RAM↑ (ou vice-versa): não aceitar sozinho; PROPOSTA com os dois números. Respeitar 200 KiB/módulo e 65.536 B no portão; nunca gastar folga ganha em outra mudança na mesma sessão.

## 8. Parada (qualquer)
5 candidatos consecutivos rejeitados; top-60 analisado; teste falhou com causa não óbvia (não consertar teste); conflito com frente ativa; 15 commits aceitos (padrão) ou instrução posterior.
⟦ADAP-G⟧ Gate humano adicional: NÃO iniciar mudanças antes da revisão do usuário sobre docs/size_ledger.md publicado (baseline dual + ordem propuesta de candidatos).

## 9. Relatório final docs/TODO.md §MED
Baseline→final dual-proxy (flash total, por módulo, .data/.bss, pico heap, alocações, pilha máx comparativa); ACEITAS (hash+delta por proxy, marca proxy-accepted); REJEITADAS com motivo; PROPOSTAS humanas (API pública; flash×RAM; LTO com delta medido no WSL; toolchain xtensa); candidatos não tratados por ganho/risco; alavancas fora de escopo apenas SUGERIDAS com estimativa.

## 10. Postura
Conservador por construção: "provavelmente equivalente" ≠ "provadamente equivalente" — trate como não equivalente. Revert é resultado válido. Otimização não medida não existe. Nada além do escopo.