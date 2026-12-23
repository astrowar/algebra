# Princípios de projeto

Regras gerais que valem para todo o código novo e para refatorações. Cada regra
nasce de um custo medido ou de um bug real — não é estética.

## 1. Parada precoce: nunca faça trabalho pesado que pode ser descartado

Se uma leitura pesada (achatamento de árvore, canonicalização polinomial, varredura
de candidatos) só será aceita quando uma condição simples de forma se verificar
(quantidade de fatores, grau, tamanho, presença de um cabeçalho), **a condição é
parâmetro de parada precoce da leitura**, não um teste posterior.

```cpp
// ERRADO — varre a árvore inteira para descobrir que há 20 fatores e descartar.
std::vector<Expression> factors;
canon_flatten(e, NodeType::Mul, factors);
if (factors.size() != 2u) return std::nullopt;

// CERTO — aborta na 3ª folha, sem tocar no resto da árvore.
const auto factors = canon_flatten_range(e, NodeType::Mul, 2, 2);
if (!factors) return std::nullopt;

// ERRADO — canonicaliza o polinômio para descobrir que o grau não é 2.
const auto dense = univariate_coeffs(exponent, x, Assumptions{});
if (!dense || dense->size() != 3u) return std::nullopt;

// CERTO — pré-varredura barata de grau exato descarta antes do canon_polynomial.
const auto dense = univariate_coeffs(exponent, x, Assumptions{}, /*max_degree=*/2);
if (!dense || dense->size() != 3u) return std::nullopt;
```

Regras de aplicação:

- Leituras com faixa de aceitação ganham parâmetro de faixa: `min`/`max` em
  achatamento, `max_degree` em leitura polinomial, teto de candidatos em varreduras.
  A leitura aborta assim que a faixa é violada; o teste posterior de exatidão
  (`size() != 3`, coeficientes) continua existindo — ele decide a *forma*, o
  parâmetro só evita o trabalho inútil.
- A pré-varredura de parada deve ser **só de rejeição segura**: só descarta quando
  a condição está provada (grau exato acima do teto, contador acima do máximo).
  Grau desconhecido, forma não-polinomial ou qualquer dúvida ⇒ segue para o caminho
  completo, que continua sendo a única verdade. Jamais rejeitar por palpite.
- O mesmo vale para guardas de recurso: orçamento (`CanonBudget`), teto de
  candidatos e teto de profundidade são avaliados *dentro* do laço, não depois.
- Se uma função já tem teto implícito ("só aceito 2 fatores"), exponha-o como
  parâmetro em vez de deixar o chamador verificar depois. Um chamador novo que
  precise de outra faixa não deve reimplementar a leitura.

Origem: achado na revisão de `row_gauss_moment`/`row_gauss_odd_moment`
(`integrate.cpp`, `dense->size() != 3u` após `univariate_coeffs` completo) e nos
sete sites `canon_flatten` + `factors.size() != 2u` do mesmo arquivo.
