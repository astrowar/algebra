# Modulo: core — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 1098 funcoes · 607 definicoes · 620 com `///` · 439 sem doc.

## Public (564)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::Assumptions::Assumptions` (— · 0 param) | `include/symmath/core/assumptions.hpp:73` | 1 | `/**` Cria uma coleção de hipóteses vazia. |
| `symmath::Assumptions::Assumptions` (— · 1 param) | `include/symmath/core/assumptions.hpp:78` | 1 | `/**` Cria uma coleção a partir de uma lista de hipóteses. |
| `symmath::Assumptions::Assumptions` (— · 1 param) | `include/symmath/core/assumptions.hpp:83` | 1 | `/**` Cria uma coleção a partir de uma lista de inicialização. |
| `symmath::Assumptions::empty` (bool · 0 param) | `include/symmath/core/assumptions.hpp:96` | 1 | `/**` Testa se a coleção está vazia. |
| `symmath::Assumptions::has_complex` (bool · 1 param) | `include/symmath/core/assumptions.hpp:144` | 1 | `/**` Testa se x foi declarado complexo ou isso decorre do reticulado. |
| `symmath::Assumptions::has_decreasing` (bool · 1 param) | `include/symmath/core/assumptions.hpp:180` | 1 | `/**` Testa se f foi declarado decrescente. |
| `symmath::Assumptions::has_equal` (bool · 2 param) | `include/symmath/core/assumptions.hpp:194` | 1 | `/**` Testa se foi declarada a igualdade entre lhs e rhs. |
| `symmath::Assumptions::has_even` (bool · 1 param) | `include/symmath/core/assumptions.hpp:156` | 1 | `/**` Testa se f foi declarado par por identidade de função abstrata. |
| `symmath::Assumptions::has_function_of` (bool · 2 param) | `include/symmath/core/assumptions.hpp:187` | 1 | `/**` Testa se foi declarado que f depende da variável indicada. |
| `symmath::Assumptions::has_imaginary` (bool · 1 param) | `include/symmath/core/assumptions.hpp:150` | 1 | `/**` Testa se x foi declarado imaginário puro. |
| `symmath::Assumptions::has_increasing` (bool · 1 param) | `include/symmath/core/assumptions.hpp:174` | 1 | `/**` Testa se f foi declarado crescente. |
| `symmath::Assumptions::has_injective` (bool · 1 param) | `include/symmath/core/assumptions.hpp:168` | 1 | `/**` Testa se f foi declarado injetivo. |
| `symmath::Assumptions::has_integer` (bool · 1 param) | `include/symmath/core/assumptions.hpp:119` | 1 | `/**` Testa se n foi declarado inteiro. |
| `symmath::Assumptions::has_negative` (bool · 1 param) | `include/symmath/core/assumptions.hpp:131` | 1 | `/**` Testa se foi declarado explicitamente que x é negativo. |
| `symmath::Assumptions::has_nonnegative` (bool · 1 param) | `include/symmath/core/assumptions.hpp:208` | 1 | `/**` Testa se x foi declarado não-negativo (x >= 0). |
| `symmath::Assumptions::has_nonzero` (bool · 1 param) | `include/symmath/core/assumptions.hpp:137` | 1 | `/**` Testa se x foi declarado não nulo. |
| `symmath::Assumptions::has_odd` (bool · 1 param) | `include/symmath/core/assumptions.hpp:162` | 1 | `/**` Testa se f foi declarado ímpar por identidade de função abstrata. |
| `symmath::Assumptions::has_positive` (bool · 1 param) | `include/symmath/core/assumptions.hpp:125` | 1 | `/**` Testa se x foi declarado positivo ou se isso decorre de declaração maior que racional não negativo. |
| `symmath::Assumptions::has_real` (bool · 1 param) | `include/symmath/core/assumptions.hpp:113` | 1 | `/**` Testa se x foi declarado real ou é literal racional. |
| `symmath::Assumptions::implies_positive` (bool · 1 param) | `include/symmath/core/assumptions.hpp:201` | 1 | `/**` Testa se x foi declarado positivo, sem inferência além da declaração. |
| `symmath::Assumptions::items` (const std::vector<Assumption>& · 0 param) | `include/symmath/core/assumptions.hpp:106` | 1 | `/**` Retorna as hipóteses da coleção. |
| `symmath::Assumptions::size` (std::size_t · 0 param) | `include/symmath/core/assumptions.hpp:101` | 1 | `/**` Retorna a quantidade de hipóteses. |
| `symmath::Assumptions::with` (Assumptions · 1 param) | `include/symmath/core/assumptions.hpp:90` | 1 | `/**` Retorna uma nova coleção com o item acrescentado. |
| `symmath::Expression::Expression` (— · 0 param) | `include/symmath/core/expression.hpp:540` | 1 | `/**` Cria uma expressão nula, que representa ausência. |
| `symmath::Expression::Expression` (— · 1 param) | `include/symmath/core/expression.hpp:549` | 1 | `/**` Copia uma expressão, incrementando a posse do nó. |
| `symmath::Expression::Expression` (— · 1 param) | `include/symmath/core/expression.hpp:554` | 1 | `/**` Move uma expressão, deixando a origem nula. |
| `symmath::Expression::Expression` (— · 1 param) | `include/symmath/core/expression.hpp:571` | 1 | `/**` Cria uma expressão adotando um ponteiro de nó. |
| `symmath::Expression::args` (std::vector<Expression> · 0 param) | `include/symmath/core/expression.hpp:659` | 1 | `/**` Retorna os operandos diretos do nó. |
| `symmath::Expression::fn_kind` (FnKind · 0 param) | `include/symmath/core/expression.hpp:630` | 1 | `/**` Retorna o enumerador da função do nó Fn, ou FnKind::None quando não é Fn. |
| `symmath::Expression::is_null` (bool · 0 param) | `include/symmath/core/expression.hpp:577` | 1 | `/**` Testa se a expressão é nula. |
| `symmath::Expression::node` (const NodePtr& · 0 param) | `include/symmath/core/expression.hpp:673` | 1 | `/**` Retorna o ponteiro de nó interno. |
| `symmath::Expression::numeric_payload` (double · 0 param) | `include/symmath/core/expression.hpp:616` | 5 | `/**` Retorna o payload aproximado de um nó Numeric, ou 0.0 para outros tipos. |
| `symmath::Expression::operator=` (Expression& · 1 param) | `include/symmath/core/expression.hpp:560` | 1 | `/**` Atribui uma cópia de uma expressão. |
| `symmath::Expression::operator=` (Expression& · 1 param) | `include/symmath/core/expression.hpp:566` | 1 | `/**` Atribui por movimento. |
| `symmath::Expression::operator==` (bool · 1 param) | `include/symmath/core/expression.hpp:666` | 1 | `/**` Testa igualdade estrutural com outra expressão. |
| `symmath::Expression::operatorbool` (— · 0 param) | `include/symmath/core/expression.hpp:582` | 1 | `/**` Testa se a expressão não é nula. |
| `symmath::Expression::rational_value` (Rational · 0 param) | `include/symmath/core/expression.hpp:610` | 1 | `/**` Retorna o valor racional do nó, ou Rational() quando não é racional. |
| `symmath::Expression::symbol_identity` (Identifier · 0 param) | `include/symmath/core/expression.hpp:625` | 1 | `/**` Retorna a identidade simbólica do nó, ou Identifier() vazio quando não é símbolo/constante. |
| `symmath::Expression::try_fn_kind` (std::optional<FnKind> · 0 param) | `include/symmath/core/expression.hpp:646` | 1 | `/**` Retorna o enumerador somente quando é Fn. |
| `symmath::Expression::try_numeric_payload` (std::optional<double> · 0 param) | `include/symmath/core/expression.hpp:652` | 1 | `/**` Retorna o payload aproximado somente quando é Numeric. |
| `symmath::Expression::try_rational` (std::optional<Rational> · 0 param) | `include/symmath/core/expression.hpp:636` | 1 | `/**` Retorna o racional do nó somente quando é racional. |
| `symmath::Expression::try_symbol_identity` (std::optional<Identifier> · 0 param) | `include/symmath/core/expression.hpp:641` | 1 | `/**` Retorna a identidade somente quando é símbolo ou constante. |
| `symmath::Expression::type` (NodeIdentity · 0 param) | `include/symmath/core/expression.hpp:594` | 6 | `/**` Retorna a identidade do nó (família + subtipo). |
| `symmath::Expression::~Expression` (— · 0 param) | `include/symmath/core/expression.hpp:544` | 1 | `/**` Destrói a expressão, liberando a posse do nó. |
| `symmath::FrontierReport::failed` (bool · 0 param) | `include/symmath/core/failure.hpp:82` | 1 | `/**` Testa se o relatório carrega falha. |
| `symmath::GaussianValue::GaussianValue` (— · 0 param) | `include/symmath/core/gaussian_value.hpp:37` | 1 | `/**` Cria o zero exato em Q(i), (0, 0). |
| `symmath::GaussianValue::GaussianValue` (— · 1 param) | `include/symmath/core/gaussian_value.hpp:46` | 1 | `/**` Copia um valor gaussiano. |
| `symmath::GaussianValue::GaussianValue` (— · 1 param) | `include/symmath/core/gaussian_value.hpp:51` | 1 | `/**` Move um valor gaussiano. |
| `symmath::GaussianValue::GaussianValue` (— · 2 param) | `include/symmath/core/gaussian_value.hpp:96` | 1 | `/**` Cria um valor gaussiano a partir das partes. |
| `symmath::GaussianValue::gaussian_value` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:102` | 1 | `/**` Fábrica de valor gaussiano usada internamente. |
| `symmath::GaussianValue::imaginary_part` (const Rational& · 0 param) | `include/symmath/core/gaussian_value.hpp:74` | 1 | `/**` Retorna a parte imaginária. |
| `symmath::GaussianValue::is_zero` (bool · 0 param) | `include/symmath/core/gaussian_value.hpp:88` | 1 | `/**` Testa se o valor é o zero exato. |
| `symmath::GaussianValue::operator=` (GaussianValue& · 1 param) | `include/symmath/core/gaussian_value.hpp:57` | 1 | `/**` Atribui uma cópia de um valor gaussiano. |
| `symmath::GaussianValue::operator=` (GaussianValue& · 1 param) | `include/symmath/core/gaussian_value.hpp:63` | 1 | `/**` Atribui por movimento. |
| `symmath::GaussianValue::operator==` (bool · 2 param) | `include/symmath/core/gaussian_value.hpp:82` | 1 | `/**` Testa igualdade estrutural campo a campo em Q(i). |
| `symmath::GaussianValue::real_part` (const Rational& · 0 param) | `include/symmath/core/gaussian_value.hpp:69` | 1 | `/**` Retorna a parte real. |
| `symmath::GaussianValue::~GaussianValue` (— · 0 param) | `include/symmath/core/gaussian_value.hpp:41` | 1 | `/**` Destrói o valor gaussiano. |
| `symmath::Head::Head` (— · 0 param) | `include/symmath/core/head.hpp:24` | 1 | `/**` Cria um cabeçalho estrutural padrão. |
| `symmath::Head::functional` (Head · 1 param) | `include/symmath/core/head.hpp:40` | 1 | `/**` Cria um cabeçalho funcional a partir de um termo arbitrário. |
| `symmath::Head::functional_term` (Expression · 0 param) | `include/symmath/core/head.hpp:61` | 1 | `/**` Retorna o termo funcional, ou Expression() quando não funcional. |
| `symmath::Head::kind` (HeadKind · 0 param) | `include/symmath/core/head.hpp:46` | 1 | `/**` Retorna a espécie do cabeçalho. |
| `symmath::Head::operator==` (bool · 1 param) | `include/symmath/core/head.hpp:68` | 1 | `/**` Testa igualdade de espécie e conteúdo do cabeçalho. |
| `symmath::Head::structural` (Head · 1 param) | `include/symmath/core/head.hpp:30` | 1 | `/**` Cria um cabeçalho estrutural a partir de um tipo de nó. |
| `symmath::Head::structural_type` (NodeIdentity · 0 param) | `include/symmath/core/head.hpp:51` | 1 | `/**` Retorna o tipo estrutural, ou Rational quando não estrutural. |
| `symmath::Head::symbolic` (Head · 1 param) | `include/symmath/core/head.hpp:35` | 1 | `/**` Cria um cabeçalho simbólico associado a um símbolo. |
| `symmath::Head::symbolic_name` (Identifier · 0 param) | `include/symmath/core/head.hpp:56` | 1 | `/**` Retorna o nome simbólico, ou Identifier() vazio quando não simbólico. |
| `symmath::Identifier::Identifier` (— · 0 param) | `include/symmath/core/identifier.hpp:36` | 1 | `/**` Cria um identificador vazio. |
| `symmath::Identifier::Identifier` (— · 2 param) | `include/symmath/core/identifier.hpp:44` | 1 | `/**` Cria um identificador a partir de texto e procedência. |
| `symmath::Identifier::data` (const char* · 0 param) | `include/symmath/core/identifier.hpp:76` | 1 | `/**` Retorna o texto como C-string. |
| `symmath::Identifier::empty` (bool · 0 param) | `include/symmath/core/identifier.hpp:50` | 1 | `/**` Testa se o identificador está vazio. |
| `symmath::Identifier::generated` (bool · 0 param) | `include/symmath/core/identifier.hpp:60` | 1 | `/**` Testa se o identificador foi gerado. |
| `symmath::Identifier::length` (std::uint16_t · 0 param) | `include/symmath/core/identifier.hpp:65` | 1 | `/**` Retorna o comprimento do texto. |
| `symmath::Identifier::operator!=` (bool · 2 param) | `include/symmath/core/identifier.hpp:91` | 1 | `/**` Testa desigualdade de texto ou procedência. |
| `symmath::Identifier::operator<` (bool · 2 param) | `include/symmath/core/identifier.hpp:98` | 1 | `/**` Ordena identificadores por texto e, em empate, por procedência. |
| `symmath::Identifier::operator==` (bool · 2 param) | `include/symmath/core/identifier.hpp:84` | 1 | `/**` Testa igualdade de texto e procedência. |
| `symmath::Identifier::origin` (Origin · 0 param) | `include/symmath/core/identifier.hpp:55` | 1 | `/**` Retorna a procedência do identificador. |
| `symmath::Identifier::text` (std::string_view · 0 param) | `include/symmath/core/identifier.hpp:71` | 1 | `/**` Retorna uma visão sem cópia do texto. |
| `symmath::IdentifierGenerator::IdentifierGenerator` (— · 0 param) | `include/symmath/core/identifier_generator.hpp:24` | 1 | `/**` Cria um gerador com base e contador vazios. |
| `symmath::IdentifierGenerator::IdentifierGenerator` (— · 2 param) | `include/symmath/core/identifier_generator.hpp:30` | 1 | `/**` Cria um gerador a partir de uma base e um contador inicial. |
| `symmath::IdentifierGenerator::advance` (IdentifierGenerator · 0 param) | `include/symmath/core/identifier_generator.hpp:54` | 1 | `/**` Retorna o sucessor imutável com o contador incrementado. |
| `symmath::IdentifierGenerator::base` (const Identifier& · 0 param) | `include/symmath/core/identifier_generator.hpp:36` | 1 | `/**` Retorna a base do gerador. |
| `symmath::IdentifierGenerator::counter` (unsigned long long · 0 param) | `include/symmath/core/identifier_generator.hpp:41` | 1 | `/**` Retorna o contador atual. |
| `symmath::IdentifierGenerator::generate` (Identifier · 0 param) | `include/symmath/core/identifier_generator.hpp:48` | 1 | `/**` Gera o token derivado do estado atual sem consumir o gerador. |
| `symmath::Integer::Integer` (— · 0 param) | `include/symmath/core/integer.hpp:221` | 1 | `/**` Cria o inteiro zero. |
| `symmath::Integer::Integer` (— · 1 param) | `include/symmath/core/integer.hpp:230` | 1 | `/**` Copia um inteiro. |
| `symmath::Integer::Integer` (— · 1 param) | `include/symmath/core/integer.hpp:235` | 1 | `/**` Move um inteiro. |
| `symmath::Integer::Integer` (— · 1 param) | `include/symmath/core/integer.hpp:252` | 1 | `/**` Cria um inteiro a partir de um long long. |
| `symmath::Integer::Integer` (— · 2 param) | `include/symmath/core/integer.hpp:259` | 1 | `/**` Cria um inteiro a partir de magnitude não negativa e sinal. |
| `symmath::Integer::abs` (Integer · 0 param) | `include/symmath/core/integer.hpp:357` | 1 | `/**` Retorna o valor absoluto do inteiro. |
| `symmath::Integer::bit_length` (int · 0 param) | `include/symmath/core/integer.hpp:293` | 1 | `/**` Retorna o comprimento em bits da magnitude. |
| `symmath::Integer::compare` (int · 1 param) | `include/symmath/core/integer.hpp:426` | 1 | `/**` Compara com outro inteiro por sinal e magnitude. |
| `symmath::Integer::divmod` (IntegerDivision · 1 param) | `include/symmath/core/integer.hpp:336` | 1 | `/**` Divide por outro inteiro devolvendo quociente e resto juntos. |
| `symmath::Integer::fits_long_long` (bool · 0 param) | `include/symmath/core/integer.hpp:298` | 1 | `/**` Testa se o valor cabe em long long. |
| `symmath::Integer::from_decimal` (Integer · 1 param) | `include/symmath/core/integer.hpp:267` | 1 | `/**` Analisa um inteiro a partir de dígitos decimais com sinal opcional. |
| `symmath::Integer::gcd` (Integer · 2 param) | `include/symmath/core/integer.hpp:370` | 1 | `/**` Calcula o máximo divisor comum dos valores absolutos. |
| `symmath::Integer::hash_integer` (std::size_t · 1 param) | `include/symmath/core/integer.hpp:433` | 1 | `/**` Calcula o hash de um inteiro. |
| `symmath::Integer::is_negative` (bool · 0 param) | `include/symmath/core/integer.hpp:278` | 1 | `/**` Testa se o inteiro é negativo. |
| `symmath::Integer::is_zero` (bool · 0 param) | `include/symmath/core/integer.hpp:273` | 1 | `/**` Testa se o inteiro é zero. |
| `symmath::Integer::limbs` (std::size_t · 0 param) | `include/symmath/core/integer.hpp:288` | 1 | `/**` Retorna a quantidade de palavras de 32 bits da magnitude. |
| `symmath::Integer::operator!=` (bool · 2 param) | `include/symmath/core/integer.hpp:390` | 1 | `/**` Testa desigualdade numérica entre inteiros. |
| `symmath::Integer::operator%` (Integer · 1 param) | `include/symmath/core/integer.hpp:351` | 1 | `/**` Retorna o resto da divisão inteira com o sinal do dividendo. |
| `symmath::Integer::operator*` (Integer · 1 param) | `include/symmath/core/integer.hpp:328` | 1 | `/**` Multiplica dois inteiros devolvendo um novo valor. |
| `symmath::Integer::operator+` (Integer · 1 param) | `include/symmath/core/integer.hpp:316` | 1 | `/**` Soma dois inteiros devolvendo um novo valor. |
| `symmath::Integer::operator-` (Integer · 0 param) | `include/symmath/core/integer.hpp:310` | 1 | `/**` Retorna o oposto do inteiro. |
| `symmath::Integer::operator-` (Integer · 1 param) | `include/symmath/core/integer.hpp:322` | 1 | `/**` Subtrai outro inteiro devolvendo um novo valor. |
| `symmath::Integer::operator/` (Integer · 1 param) | `include/symmath/core/integer.hpp:344` | 1 | `/**` Retorna o quociente truncado da divisão inteira. |
| `symmath::Integer::operator<` (bool · 2 param) | `include/symmath/core/integer.hpp:397` | 1 | `/**` Testa se a é menor que b. |
| `symmath::Integer::operator<=` (bool · 2 param) | `include/symmath/core/integer.hpp:404` | 1 | `/**` Testa se a é menor ou igual a b. |
| `symmath::Integer::operator=` (Integer& · 1 param) | `include/symmath/core/integer.hpp:241` | 1 | `/**` Atribui uma cópia de um inteiro. |
| `symmath::Integer::operator=` (Integer& · 1 param) | `include/symmath/core/integer.hpp:247` | 1 | `/**` Atribui por movimento. |
| `symmath::Integer::operator==` (bool · 2 param) | `include/symmath/core/integer.hpp:383` | 1 | `/**` Testa igualdade numérica entre inteiros. |
| `symmath::Integer::operator>` (bool · 2 param) | `include/symmath/core/integer.hpp:411` | 1 | `/**` Testa se a é maior que b. |
| `symmath::Integer::operator>=` (bool · 2 param) | `include/symmath/core/integer.hpp:418` | 1 | `/**` Testa se a é maior ou igual a b. |
| `symmath::Integer::pow` (Integer · 1 param) | `include/symmath/core/integer.hpp:363` | 1 | `/**` Eleva o inteiro a uma potência inteira por quadrados binários. |
| `symmath::Integer::sign` (int · 0 param) | `include/symmath/core/integer.hpp:283` | 1 | `/**` Retorna o sinal do inteiro. |
| `symmath::Integer::to_decimal` (std::string · 0 param) | `include/symmath/core/integer.hpp:375` | 1 | `/**` Converte o inteiro para sua representação decimal. |
| `symmath::Integer::to_long_long` (long long · 0 param) | `include/symmath/core/integer.hpp:304` | 1 | `/**` Converte o valor para long long. |
| `symmath::Integer::~Integer` (— · 0 param) | `include/symmath/core/integer.hpp:225` | 1 | `/**` Destrói o inteiro, liberando a magnitude. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 0 param) | `include/symmath/core/expression.hpp:237` | 1 | `/**` Cria um handle nulo. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:242` | 3 | `/**` Copia um handle, incrementando a contagem de referências. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:249` | 1 | `/**` Move um handle, deixando a origem nula. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:255` | 4 | `/**` Copia um handle de tipo convertível, incrementando a contagem. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:263` | 2 | `/**` Move um handle de tipo convertível, deixando a origem nula. |
| `symmath::IntrusivePtr::get` (T* · 0 param) | `include/symmath/core/expression.hpp:307` | 1 | `/**` Retorna o ponteiro armazenado. |
| `symmath::IntrusivePtr::make` (IntrusivePtr · 1 param) | `include/symmath/core/expression.hpp:330` | 7 | `/**` Constrói um objeto numa única alocação com contagem inicial 1. |
| `symmath::IntrusivePtr::operator*` (T& · 0 param) | `include/symmath/core/expression.hpp:317` | 1 | `/**` Acessa o nó armazenado como referência. |
| `symmath::IntrusivePtr::operator->` (T* · 0 param) | `include/symmath/core/expression.hpp:312` | 1 | `/**` Acessa o nó armazenado como ponteiro. |
| `symmath::IntrusivePtr::operator=` (IntrusivePtr& · 1 param) | `include/symmath/core/expression.hpp:276` | 9 | `/**` Atribui uma cópia de um handle, liberando a posse antiga. |
| `symmath::IntrusivePtr::operator=` (IntrusivePtr& · 1 param) | `include/symmath/core/expression.hpp:290` | 7 | `/**` Atribui por movimento, liberando a posse antiga e deixando a origem nula. |
| `symmath::IntrusivePtr::operatorbool` (— · 0 param) | `include/symmath/core/expression.hpp:302` | 1 | `/**` Testa se o handle não é nulo. |
| `symmath::IntrusivePtr::use_count` (std::size_t · 0 param) | `include/symmath/core/expression.hpp:323` | 1 | `/**` Retorna a contagem forte de referências. |
| `symmath::IntrusivePtr::~IntrusivePtr` (— · 0 param) | `include/symmath/core/expression.hpp:269` | 1 | `/**` Libera a posse do handle, destruindo o nó quando a contagem zera. |
| `symmath::Limbs::Limbs` (— · 0 param) | `include/symmath/core/integer.hpp:44` | 1 | `/**` Cria uma magnitude vazia, equivalente a zero. |
| `symmath::Limbs::Limbs` (— · 2 param) | `include/symmath/core/integer.hpp:50` | 1 | `/**` Cria uma magnitude com count palavras preenchidas. |
| `symmath::Limbs::Limbs` (— · 1 param) | `include/symmath/core/integer.hpp:55` | 1 | `/**` Copia uma magnitude. |
| `symmath::Limbs::Limbs` (— · 1 param) | `include/symmath/core/integer.hpp:60` | 1 | `/**` Move uma magnitude, deixando a origem vazia. |
| `symmath::Limbs::at` (std::uint32_t& · 1 param) | `include/symmath/core/integer.hpp:95` | 1 | `/**` Acessa uma palavra mutável por índice. |
| `symmath::Limbs::at` (const std::uint32_t& · 1 param) | `include/symmath/core/integer.hpp:102` | 1 | `/**` Acessa uma palavra constante por índice. |
| `symmath::Limbs::back` (std::uint32_t · 0 param) | `include/symmath/core/integer.hpp:120` | 1 | `/**` Retorna a última palavra da magnitude. |
| `symmath::Limbs::begin` (const std::uint32_t* · 0 param) | `include/symmath/core/integer.hpp:157` | 1 | `/**` Retorna o início da magnitude como ponteiro constante. |
| `symmath::Limbs::begin` (std::uint32_t* · 0 param) | `include/symmath/core/integer.hpp:162` | 1 | `/**` Retorna o início da magnitude como ponteiro mutável. |
| `symmath::Limbs::clear_sign` (void · 0 param) | `include/symmath/core/integer.hpp:151` | 1 | `/**` Limpa o sinal da magnitude. |
| `symmath::Limbs::data` (std::uint32_t* · 0 param) | `include/symmath/core/integer.hpp:196` | 1 | `/**` Retorna o armazenamento mutável das palavras. |
| `symmath::Limbs::data` (const std::uint32_t* · 0 param) | `include/symmath/core/integer.hpp:201` | 1 | `/**` Retorna o armazenamento constante das palavras. |
| `symmath::Limbs::discard_heap` (void · 0 param) | `include/symmath/core/integer.hpp:205` | 1 | `/**` Libera o buffer heap e volta ao armazenamento inline. |
| `symmath::Limbs::empty` (bool · 0 param) | `include/symmath/core/integer.hpp:82` | 1 | `/**` Testa se a magnitude está vazia. |
| `symmath::Limbs::end` (const std::uint32_t* · 0 param) | `include/symmath/core/integer.hpp:167` | 1 | `/**` Retorna o fim da magnitude como ponteiro constante. |
| `symmath::Limbs::end` (std::uint32_t* · 0 param) | `include/symmath/core/integer.hpp:172` | 1 | `/**` Retorna o fim da magnitude como ponteiro mutável. |
| `symmath::Limbs::grow_to` (void · 1 param) | `include/symmath/core/integer.hpp:211` | 1 | `/**` Garante capacidade para count palavras, dobrando o buffer quando necessário. |
| `symmath::Limbs::is_negative` (bool · 0 param) | `include/symmath/core/integer.hpp:142` | 1 | `/**` Testa se o sinal hospedado na magnitude é negativo. |
| `symmath::Limbs::operator=` (Limbs& · 1 param) | `include/symmath/core/integer.hpp:66` | 1 | `/**` Atribui uma cópia de uma magnitude. |
| `symmath::Limbs::operator=` (Limbs& · 1 param) | `include/symmath/core/integer.hpp:72` | 1 | `/**` Atribui por movimento, deixando a origem vazia. |
| `symmath::Limbs::operator[]` (std::uint32_t& · 1 param) | `include/symmath/core/integer.hpp:108` | 1 | `/**` Acessa uma palavra mutável por operador de índice. |
| `symmath::Limbs::operator[]` (const std::uint32_t& · 1 param) | `include/symmath/core/integer.hpp:114` | 1 | `/**` Acessa uma palavra constante por operador de índice. |
| `symmath::Limbs::pop_back` (void · 0 param) | `include/symmath/core/integer.hpp:125` | 1 | `/**` Remove a última palavra da magnitude. |
| `symmath::Limbs::push_back` (void · 1 param) | `include/symmath/core/integer.hpp:130` | 1 | `/**` Acrescenta uma palavra ao fim da magnitude. |
| `symmath::Limbs::resize` (void · 2 param) | `include/symmath/core/integer.hpp:136` | 1 | `/**` Redimensiona a magnitude preenchendo com fill. |
| `symmath::Limbs::set_negative` (void · 1 param) | `include/symmath/core/integer.hpp:147` | 1 | `/**` Define o sinal da magnitude. |
| `symmath::Limbs::size` (std::size_t · 0 param) | `include/symmath/core/integer.hpp:87` | 1 | `/**` Retorna a quantidade de palavras. |
| `symmath::Limbs::~Limbs` (— · 0 param) | `include/symmath/core/integer.hpp:76` | 1 | `/**` Libera o buffer heap da magnitude, se houver. |
| `symmath::Node::Node` (— · 1 param) | `include/symmath/core/expression.hpp:474` | 1 | `/**` Constrói um nó do tipo pedido, construindo só o membro ativo do payload. |
| `symmath::Node::Node` (— · 1 param) | `include/symmath/core/expression.hpp:479` | 1 | `/**` Copia um nó, incluindo payload ativo e filhos. |
| `symmath::Node::Node` (— · 1 param) | `include/symmath/core/expression.hpp:484` | 1 | `/**` Move um nó, incluindo payload ativo e filhos. |
| `symmath::Node::boolean_value_ref` (bool& · 0 param) | `include/symmath/core/expression.hpp:523` | 1 | `/**` Acesso validado (mutável) ao payload `boolean` (Logic::Boolean). |
| `symmath::Node::boolean_value_ref` (bool · 0 param) | `include/symmath/core/expression.hpp:525` | 1 | `/**` Acesso validado (const) ao payload `boolean` (Logic::Boolean). |
| `symmath::Node::extended_ref` (ExtendedKind& · 0 param) | `include/symmath/core/expression.hpp:515` | 1 | `/**` Acesso validado (mutável) ao payload `extended` (Numeric::Extended). |
| `symmath::Node::extended_ref` (ExtendedKind · 0 param) | `include/symmath/core/expression.hpp:517` | 1 | `/**` Acesso validado (const) ao payload `extended` (Numeric::Extended). |
| `symmath::Node::fn_payload_ref` (const FnPayload& · 0 param) | `include/symmath/core/expression.hpp:511` | 1 | `/**` Acesso validado (const) ao payload `fn_payload` (Functional::Fn). |
| `symmath::Node::fn_payload_ref` (FnPayload& · 0 param) | `include/symmath/core/expression.hpp:513` | 1 | `/**` Acesso validado (mutável) ao payload `fn_payload` (Functional::Fn). |
| `symmath::Node::numeric_value_ref` (const NumericValue& · 0 param) | `include/symmath/core/expression.hpp:504` | 1 | `/**` Acesso VALIDADO à união: cada accessor rejeita via trap se a identidade |
| `symmath::Node::numeric_value_ref` (NumericValue& · 0 param) | `include/symmath/core/expression.hpp:505` | 1 | ↪ doc na declaração (header) |
| `symmath::Node::operator=` (Node& · 1 param) | `include/symmath/core/expression.hpp:492` | 1 | `/**` Cópia de nó por atribuição é proibida; nós são imutáveis após adoção. |
| `symmath::Node::operator=` (Node& · 1 param) | `include/symmath/core/expression.hpp:496` | 1 | `/**` Movimento de nó por atribuição é proibido; nós são imutáveis após adoção. |
| `symmath::Node::relation_ref` (RelationKind& · 0 param) | `include/symmath/core/expression.hpp:519` | 1 | `/**` Acesso validado (mutável) ao payload `relation` (Logic::Relation \| Logic::LogicalOp). |
| `symmath::Node::relation_ref` (RelationKind · 0 param) | `include/symmath/core/expression.hpp:521` | 1 | `/**` Acesso validado (const) ao payload `relation` (Logic::Relation \| Logic::LogicalOp). |
| `symmath::Node::symbol_id_ref` (const Identifier& · 0 param) | `include/symmath/core/expression.hpp:507` | 1 | `/**` Acesso validado (const) ao payload `symbol_id` (Atomic::Symbol \| Atomic::Constant). |
| `symmath::Node::symbol_id_ref` (Identifier& · 0 param) | `include/symmath/core/expression.hpp:509` | 1 | `/**` Acesso validado (mutável) ao payload `symbol_id` (Atomic::Symbol \| Atomic::Constant). |
| `symmath::Node::~Node` (— · 0 param) | `include/symmath/core/expression.hpp:488` | 1 | `/**` Destrói o nó, destruindo o payload ativo e drenando os filhos iterativamente. |
| `symmath::NodeIdentity::operator<=>` (auto · 1 param) | `include/symmath/core/node/node_identity_fwd.hpp:21` | 1 | `/**` Ordem total canonica: familia primeiro, depois subtipo — nunca o subtipo sozinho. |
| `symmath::NodeIdentity::operator==` (bool · 1 param) | `include/symmath/core/node/node_identity_fwd.hpp:19` | 1 | `/**` Igualdade por família e subtipo (a identidade completa, nunca só o ordinal). |
| `symmath::Numeric::Numeric` (— · 0 param) | `include/symmath/core/numeric_value.hpp:35` | 1 | `/**` Cria o valor aproximado zero. |
| `symmath::Numeric::Numeric` (— · 1 param) | `include/symmath/core/numeric_value.hpp:40` | 1 | `/**` Cria um valor aproximado a partir de um double. |
| `symmath::Numeric::approximately_equal` (bool · 2 param) | `include/symmath/core/numeric_value.hpp:64` | 4 | `/**` Testa igualdade aproximada com tolerância nomeada. |
| `symmath::Numeric::compare` (int · 2 param) | `include/symmath/core/numeric_value.hpp:74` | 5 | `/**` Compara dois valores aproximados com tolerância. |
| `symmath::Numeric::is_finite` (bool · 0 param) | `include/symmath/core/numeric_value.hpp:56` | 1 | `/**` Testa se o valor é finito. |
| `symmath::Numeric::is_zero` (bool · 0 param) | `include/symmath/core/numeric_value.hpp:51` | 1 | `/**` Testa se o valor é zero. |
| `symmath::Numeric::operator*` (Numeric · 1 param) | `include/symmath/core/numeric_value.hpp:97` | 1 | `/**` Multiplica dois valores aproximados propagando NaN e infinito. |
| `symmath::Numeric::operator+` (Numeric · 1 param) | `include/symmath/core/numeric_value.hpp:85` | 1 | `/**` Soma dois valores aproximados propagando NaN e infinito. |
| `symmath::Numeric::operator-` (Numeric · 1 param) | `include/symmath/core/numeric_value.hpp:91` | 1 | `/**` Subtrai um valor aproximado propagando NaN e infinito. |
| `symmath::Numeric::operator/` (Numeric · 1 param) | `include/symmath/core/numeric_value.hpp:103` | 1 | `/**` Divide por um valor aproximado propagando NaN e infinito. |
| `symmath::Numeric::to_string` (std::string · 1 param) | `include/symmath/core/numeric_value.hpp:110` | 1 | `/**` Formata o valor decimal com casas decimais controladas. |
| `symmath::Numeric::value` (double · 0 param) | `include/symmath/core/numeric_value.hpp:46` | 1 | `/**` Retorna o valor double interno. |
| `symmath::NumericValue::NumericValue` (— · 0 param) | `include/symmath/core/numeric_facade.hpp:43` | 1 | `/**` Cria o zero exato como identidade canônica. |
| `symmath::NumericValue::NumericValue` (— · 1 param) | `include/symmath/core/numeric_facade.hpp:48` | 1 | `/**` Cria um valor exato a partir de um int. |
| `symmath::NumericValue::NumericValue` (— · 1 param) | `include/symmath/core/numeric_facade.hpp:53` | 1 | `/**` Cria um valor exato a partir de um long long. |
| `symmath::NumericValue::NumericValue` (— · 1 param) | `include/symmath/core/numeric_facade.hpp:58` | 1 | `/**` Cria um valor exato a partir de um Rational. |
| `symmath::NumericValue::NumericValue` (— · 1 param) | `include/symmath/core/numeric_facade.hpp:63` | 1 | `/**` Cria um valor aproximado a partir de um double. |
| `symmath::NumericValue::integer` (NumericValue · 1 param) | `include/symmath/core/numeric_facade.hpp:70` | 1 | `/**` Fábrica explícita de valor exato inteiro. |
| `symmath::NumericValue::is_exact` (bool · 0 param) | `include/symmath/core/numeric_facade.hpp:98` | 1 | `/**` Testa se o valor é exato. |
| `symmath::NumericValue::is_machine` (bool · 0 param) | `include/symmath/core/numeric_facade.hpp:93` | 1 | `/**` Testa se o valor é aproximado. |
| `symmath::NumericValue::kind` (NumericKind · 0 param) | `include/symmath/core/numeric_facade.hpp:88` | 1 | `/**` Retorna a espécie derivada do armazenamento. |
| `symmath::NumericValue::machine` (NumericValue · 1 param) | `include/symmath/core/numeric_facade.hpp:82` | 1 | `/**` Fábrica explícita de valor aproximado. |
| `symmath::NumericValue::rational` (NumericValue · 1 param) | `include/symmath/core/numeric_facade.hpp:76` | 1 | `/**` Fábrica explícita de valor exato racional. |
| `symmath::NumericValue::to_double` (std::optional<double> · 0 param) | `include/symmath/core/numeric_facade.hpp:109` | 1 | `/**` Converte explicitamente o valor para double. |
| `symmath::NumericValue::to_rational` (std::optional<Rational> · 0 param) | `include/symmath/core/numeric_facade.hpp:104` | 1 | `/**` Retorna o racional somente quando o valor é exato. |
| `symmath::Rational::Rational` (— · 0 param) | `include/symmath/core/rational_value.hpp:20` | 1 | `/**` Cria o racional zero, 0/1. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:29` | 1 | `/**` Copia um racional. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:34` | 1 | `/**` Move um racional. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:51` | 1 | `/**` Cria o racional n/1 a partir de um Integer. |
| `symmath::Rational::Rational` (— · 2 param) | `include/symmath/core/rational_value.hpp:58` | 1 | `/**` Cria um racional normalizado a partir de numerador e denominador arbitrários. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:64` | 1 | `/**` Cria um racional inteiro a partir de um long long. |
| `symmath::Rational::Rational` (— · 2 param) | `include/symmath/core/rational_value.hpp:70` | 1 | `/**` Cria um racional a partir de numerador e denominador long long. |
| `symmath::Rational::denominator` (const Integer& · 0 param) | `include/symmath/core/rational_value.hpp:81` | 1 | `/**` Retorna o denominador normalizado positivo. |
| `symmath::Rational::is_integer` (bool · 0 param) | `include/symmath/core/rational_value.hpp:102` | 1 | `/**` Testa se o racional é inteiro. |
| `symmath::Rational::is_negative` (bool · 0 param) | `include/symmath/core/rational_value.hpp:97` | 1 | `/**` Testa se o racional é negativo. |
| `symmath::Rational::is_one` (bool · 0 param) | `include/symmath/core/rational_value.hpp:92` | 1 | `/**` Testa se o racional é um. |
| `symmath::Rational::is_zero` (bool · 0 param) | `include/symmath/core/rational_value.hpp:87` | 1 | `/**` Testa se o racional é zero. |
| `symmath::Rational::numerator` (const Integer& · 0 param) | `include/symmath/core/rational_value.hpp:76` | 1 | `/**` Retorna o numerador normalizado. |
| `symmath::Rational::operator!=` (bool · 2 param) | `include/symmath/core/rational_value.hpp:122` | 1 | `/**` Testa desigualdade numérica entre racionais. |
| `symmath::Rational::operator<` (bool · 2 param) | `include/symmath/core/rational_value.hpp:151` | 1 | `/**` Testa se a é menor que b por produto cruzado exato. |
| `symmath::Rational::operator<=` (bool · 2 param) | `include/symmath/core/rational_value.hpp:129` | 1 | `/**` Testa se a é menor ou igual a b por produto cruzado exato. |
| `symmath::Rational::operator=` (Rational& · 1 param) | `include/symmath/core/rational_value.hpp:40` | 1 | `/**` Atribui uma cópia de um racional. |
| `symmath::Rational::operator=` (Rational& · 1 param) | `include/symmath/core/rational_value.hpp:46` | 1 | `/**` Atribui por movimento. |
| `symmath::Rational::operator==` (bool · 2 param) | `include/symmath/core/rational_value.hpp:115` | 1 | `/**` Testa igualdade numérica entre racionais. |
| `symmath::Rational::operator>` (bool · 2 param) | `include/symmath/core/rational_value.hpp:136` | 1 | `/**` Testa se a é maior que b. |
| `symmath::Rational::operator>=` (bool · 2 param) | `include/symmath/core/rational_value.hpp:143` | 1 | `/**` Testa se a é maior ou igual a b. |
| `symmath::Rational::sign` (int · 0 param) | `include/symmath/core/rational_value.hpp:107` | 1 | `/**` Retorna o sinal do racional. |
| `symmath::Rational::~Rational` (— · 0 param) | `include/symmath/core/rational_value.hpp:24` | 1 | `/**` Destrói o racional. |
| `symmath::RationalInterval::RationalInterval` (— · 0 param) | `include/symmath/core/interval.hpp:37` | 1 | `/**` Cria o ponto zero [0, 0]. |
| `symmath::RationalInterval::add` (RationalInterval · 1 param) | `include/symmath/core/interval.hpp:67` | 1 | `/**` Soma dois intervalos pela composição finita de extremos. |
| `symmath::RationalInterval::build` (std::optional<RationalInterval> · 2 param) | `include/symmath/core/interval.hpp:44` | 1 | `/**` Constrói um intervalo validado por ordem. |
| `symmath::RationalInterval::contains` (bool · 1 param) | `include/symmath/core/interval.hpp:132` | 1 | `/**` Testa se um ponto pertence ao intervalo, limites inclusos. |
| `symmath::RationalInterval::disjoint` (bool · 1 param) | `include/symmath/core/interval.hpp:114` | 1 | `/**` Testa se os intervalos são disjuntos. |
| `symmath::RationalInterval::div` (std::optional<RationalInterval> · 1 param) | `include/symmath/core/interval.hpp:96` | 1 | `/**` Divide por outro intervalo sem zero. |
| `symmath::RationalInterval::intersection` (std::optional<RationalInterval> · 1 param) | `include/symmath/core/interval.hpp:126` | 1 | `/**` Calcula a interseção de dois intervalos. |
| `symmath::RationalInterval::is_point` (bool · 0 param) | `include/symmath/core/interval.hpp:60` | 1 | `/**` Testa se o intervalo é um ponto. |
| `symmath::RationalInterval::lower` (const Rational& · 0 param) | `include/symmath/core/interval.hpp:50` | 1 | `/**` Retorna o limite inferior. |
| `symmath::RationalInterval::mul` (RationalInterval · 1 param) | `include/symmath/core/interval.hpp:79` | 1 | `/**` Multiplica dois intervalos pelo mínimo e máximo dos quatro produtos. |
| `symmath::RationalInterval::neg` (RationalInterval · 0 param) | `include/symmath/core/interval.hpp:84` | 1 | `/**` Nega o intervalo invertendo os extremos. |
| `symmath::RationalInterval::overlaps` (bool · 1 param) | `include/symmath/core/interval.hpp:120` | 1 | `/**` Testa se os intervalos se sobrepõem. |
| `symmath::RationalInterval::pow` (std::optional<RationalInterval> · 1 param) | `include/symmath/core/interval.hpp:102` | 1 | `/**` Eleva o intervalo a potência inteira não negativa por produto repetido. |
| `symmath::RationalInterval::scale` (RationalInterval · 1 param) | `include/symmath/core/interval.hpp:90` | 1 | `/**` Escala o intervalo por um fator racional. |
| `symmath::RationalInterval::sqrt` (std::optional<RationalInterval> · 0 param) | `include/symmath/core/interval.hpp:107` | 1 | `/**` Calcula a raiz extremo a extremo quando ambos são quadrados perfeitos. |
| `symmath::RationalInterval::sub` (RationalInterval · 1 param) | `include/symmath/core/interval.hpp:73` | 1 | `/**` Subtrai outro intervalo por negação e soma. |
| `symmath::RationalInterval::upper` (const Rational& · 0 param) | `include/symmath/core/interval.hpp:55` | 1 | `/**` Retorna o limite superior. |
| `symmath::RefHeader::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:391` | 1 | `/**` Adota um ponteiro já alocado como posse do handle. |
| `symmath::RefHeader::header_at` (RefHeader* · 1 param) | `include/symmath/core/expression.hpp:358` | 3 | `/**` Retorna o cabeçalho de contagem na base da alocação. |
| `symmath::RefHeader::header_of` (RefHeader* · 1 param) | `include/symmath/core/expression.hpp:366` | 5 | `/**` Retorna o cabeçalho de contagem de um objeto. |
| `symmath::RefHeader::release` (void · 0 param) | `include/symmath/core/expression.hpp:375` | 10 | `/**` Libera a posse, destruindo o nó iterativamente quando a contagem zera. |
| `symmath::SymbolAttributes::SymbolAttributes` (— · 0 param) | `include/symmath/core/attributes.hpp:40` | 1 | `/**` Cria um conjunto de atributos vazio. |
| `symmath::SymbolAttributes::SymbolAttributes` (— · 1 param) | `include/symmath/core/attributes.hpp:45` | 1 | `/**` Cria um conjunto a partir de uma lista de atributos. |
| `symmath::SymbolAttributes::SymbolAttributes` (— · 1 param) | `include/symmath/core/attributes.hpp:50` | 1 | `/**` Cria um conjunto a partir de uma lista de inicialização. |
| `symmath::SymbolAttributes::attributes` (const std::vector<Attribute>& · 0 param) | `include/symmath/core/attributes.hpp:76` | 1 | `/**` Retorna os atributos do conjunto. |
| `symmath::SymbolAttributes::empty` (bool · 0 param) | `include/symmath/core/attributes.hpp:81` | 1 | `/**` Testa se o conjunto está vazio. |
| `symmath::SymbolAttributes::has` (bool · 1 param) | `include/symmath/core/attributes.hpp:57` | 1 | `/**` Testa se o atributo está no conjunto. |
| `symmath::SymbolAttributes::size` (std::size_t · 0 param) | `include/symmath/core/attributes.hpp:86` | 1 | `/**` Retorna a quantidade de atributos. |
| `symmath::SymbolAttributes::with` (SymbolAttributes · 1 param) | `include/symmath/core/attributes.hpp:64` | 1 | `/**` Retorna um novo conjunto com o atributo acrescentado. |
| `symmath::SymbolAttributes::without` (SymbolAttributes · 1 param) | `include/symmath/core/attributes.hpp:70` | 1 | `/**` Retorna um novo conjunto sem o atributo. |
| `symmath::ValidityResult::failed` (bool · 0 param) | `include/symmath/core/logic.hpp:62` | 1 | `/**` Testa se o resultado carrega uma recusa nomeada. |
| `symmath::abs` (Expression · 1 param) | `include/symmath/core/expression.hpp:1344` | 1 | `/**` Constrói o nó Fn abs sem avaliar. |
| `symmath::abstract_function` (Expression · 1 param) | `include/symmath/core/expression.hpp:936` | 1 | `/**` Cria uma função abstrata sem corpo como nó Fn com identidade e sem argumentos. |
| `symmath::add` (Expression · 1 param) | `include/symmath/core/expression.hpp:1157` | 1 | `/**` Cria um nó Add a partir de uma lista de inicialização. |
| `symmath::all` (Index · 0 param) | `include/symmath/core/index.hpp:72` | 1 | `/**` Cria um índice que seleciona todas as partes em ordem. |
| `symmath::all_node_descriptors` (std::vector<const NodeDescriptor*> · 0 param) | `include/symmath/core/node/node_descriptor.hpp:38` | 1 | `/**` Lista todos os descritores registrados, em ordem de família/subtipo. |
| `symmath::alpha_equivalent` (bool · 2 param) | `include/symmath/core/equivalence.hpp:116` | 1 | `/**` Equivalência alfa: igual a expr_equal, mas parâmetros de Lambda e |
| `symmath::apply_function` (Expression · 2 param) | `include/symmath/core/expression.hpp:814` | 2 | `/**` Cria um nó Apply aplicando um termo a argumentos. |
| `symmath::apply_to_args` (Expression · 2 param) | `include/symmath/core/expression.hpp:1144` | 1 | `/**` Cria um nó Apply usando os argumentos de um alvo como entrada. |
| `symmath::approximate` (Expression · 1 param) | `include/symmath/core/expression.hpp:722` | 1 | `/**` Cria um nó Numeric a partir de um valor aproximado explícito. |
| `symmath::arccos` (Expression · 1 param) | `include/symmath/core/expression.hpp:1374` | 1 | `/**` Constrói o nó Fn arccos sem avaliar. |
| `symmath::arcsin` (Expression · 1 param) | `include/symmath/core/expression.hpp:1369` | 1 | `/**` Constrói o nó Fn arcsin sem avaliar. |
| `symmath::arctan` (Expression · 1 param) | `include/symmath/core/expression.hpp:1379` | 1 | `/**` Constrói o nó Fn arctan sem avaliar. |
| `symmath::assumptions` (Assumptions · 1 param) | `include/symmath/core/assumptions.hpp:346` | 1 | `/**` Cria uma coleção de hipóteses a partir de uma lista de inicialização. |
| `symmath::attribute_name` (const char* · 1 param) | `include/symmath/core/attributes.hpp:33` | 1 | `/**` Retorna o nome canônico de um Attribute. |
| `symmath::attributes` (SymbolAttributes · 1 param) | `include/symmath/core/attributes.hpp:97` | 1 | `/**` Cria um SymbolAttributes a partir de uma lista de inicialização. |
| `symmath::bessel_j` (Expression · 2 param) | `include/symmath/core/expression.hpp:1323` | 1 | `/**` Constrói o nó Fn BesselJ(nu, x) sem avaliar (função de Bessel de 1ª espécie). |
| `symmath::bessel_y` (Expression · 2 param) | `include/symmath/core/expression.hpp:1329` | 1 | `/**` Constrói o nó Fn BesselY(nu, x) sem avaliar (função de Bessel de 2ª espécie). |
| `symmath::beta` (Expression · 2 param) | `include/symmath/core/expression.hpp:1317` | 1 | `/**` Constrói o nó Fn beta sem avaliar. |
| `symmath::bool_value_of` (bool · 1 param) | `include/symmath/core/expression.hpp:1067` | 1 | `/**` Retorna o valor de um nó Logic::Boolean. |
| `symmath::boolean_literal` (Expression · 1 param) | `include/symmath/core/expression.hpp:1055` | 1 | `/**` Cria um nó Logic::Boolean literal (folha, sem operandos). |
| `symmath::catalog_fn_names` (std::vector<std::string_view> · 0 param) | `include/symmath/core/expression.hpp:214` | 1 | `/**` Retorna os nomes de todas as funções nativas do catálogo. |
| `symmath::ceiling` (Expression · 1 param) | `include/symmath/core/expression.hpp:1394` | 1 | `/**` Constrói o nó Fn ceiling sem avaliar. |
| `symmath::compare_values` (OrderResult · 2 param) | `include/symmath/core/equivalence.hpp:77` | 1 | `/**` Ordena matematicamente dois valores quando a ordem é provável. |
| `symmath::complex` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:239` | 1 | `/**` Cria a hipótese de que x é complexo [C-F05]. |
| `symmath::complex_imaginary_part` (std::optional<Expression> · 1 param) | `include/symmath/core/expression.hpp:747` | 1 | `/**` Retorna a parte imaginária de um Complex. |
| `symmath::complex_infinity` (Expression · 0 param) | `include/symmath/core/expression.hpp:886` | 1 | `/**` Cria um nó Extended de infinito complexo. |
| `symmath::complex_number` (Expression · 2 param) | `include/symmath/core/expression.hpp:716` | 1 | `/**` Cria um nó Complex com partes real e imaginária. |
| `symmath::complex_real_part` (std::optional<Expression> · 1 param) | `include/symmath/core/expression.hpp:741` | 1 | `/**` Retorna a parte real de um Complex. |
| `symmath::cond_and` (Expression · 1 param) | `include/symmath/core/expression.hpp:990` | 1 | `/**` Cria o relacional lógico nível expressão and. |
| `symmath::cond_equal` (Expression · 2 param) | `include/symmath/core/expression.hpp:955` | 1 | `/**` Cria o relacional nível expressão ==. |
| `symmath::cond_geq` (Expression · 2 param) | `include/symmath/core/expression.hpp:979` | 1 | `/**` Cria o relacional nível expressão >=. |
| `symmath::cond_greater` (Expression · 2 param) | `include/symmath/core/expression.hpp:973` | 1 | `/**` Cria o relacional nível expressão >. |
| `symmath::cond_implies` (Expression · 2 param) | `include/symmath/core/logic.hpp:88` | 1 | `/**` Codifica implicação sem nó novo: `a -> b` é `¬a ∨ b` sobre os |
| `symmath::cond_leq` (Expression · 2 param) | `include/symmath/core/expression.hpp:985` | 1 | `/**` Cria o relacional nível expressão <=. |
| `symmath::cond_less` (Expression · 2 param) | `include/symmath/core/expression.hpp:967` | 1 | `/**` Cria o relacional nível expressão <. |
| `symmath::cond_not` (Expression · 1 param) | `include/symmath/core/expression.hpp:1000` | 1 | `/**` Cria o relacional lógico nível expressão not. |
| `symmath::cond_not_equal` (Expression · 2 param) | `include/symmath/core/expression.hpp:961` | 1 | `/**` Cria o relacional nível expressão !=. |
| `symmath::cond_or` (Expression · 1 param) | `include/symmath/core/expression.hpp:995` | 1 | `/**` Cria o relacional lógico nível expressão or. |
| `symmath::condition_policy_name` (const char* · 1 param) | `include/symmath/core/assumptions.hpp:419` | 1 | `/**` Retorna o nome diagnóstico de uma ConditionPolicy. |
| `symmath::conj` (Expression · 1 param) | `include/symmath/core/expression.hpp:1399` | 1 | `/**` Constrói o nó Fn Conj sem avaliar (conjugado complexo inerte; ver FnKind::Conj). |
| `symmath::conjunction` (Assumptions · 2 param) | `include/symmath/core/assumptions.hpp:221` | 1 | `/**` Concatena duas coleções em uma nova coleção. |
| `symmath::constant` (Expression · 1 param) | `include/symmath/core/expression.hpp:710` | 1 | `/**` Cria um nó Constant com identidade textual sem valor numérico. |
| `symmath::cos` (Expression · 1 param) | `include/symmath/core/expression.hpp:1291` | 1 | `/**` Constrói o nó Fn cos sem avaliar. |
| `symmath::cosh` (Expression · 1 param) | `include/symmath/core/expression.hpp:1359` | 1 | `/**` Constrói o nó Fn cosh sem avaliar. |
| `symmath::coth` (Expression · 1 param) | `include/symmath/core/expression.hpp:1435` | 1 | `/**` Constrói coth(x) como cosh(x) * pow(sinh(x), -1). |
| `symmath::count_nodes` (std::size_t · 1 param) | `include/symmath/core/expression.hpp:1479` | 1 | `/**` Conta o número total de nós da floresta, raiz incluída. |
| `symmath::csc` (Expression · 1 param) | `include/symmath/core/expression.hpp:1417` | 1 | `/**` Constrói csc(x) como açúcar estrutural pow(sin(x), -1). |
| `symmath::csch` (Expression · 1 param) | `include/symmath/core/expression.hpp:1429` | 1 | `/**` Constrói csch(x) como açúcar estrutural pow(sinh(x), -1). |
| `symmath::custom_function` (Expression · 2 param) | `include/symmath/core/expression.hpp:911` | 1 | `/**` Cria um nó Fn de função definida pelo usuário. |
| `symmath::custom_function_name` (Identifier · 1 param) | `include/symmath/core/expression.hpp:929` | 1 | `/**` Retorna a identidade de uma função custom. |
| `symmath::decreasing_on` (Result<Assumption> · 3 param) | `include/symmath/core/assumptions.hpp:314` | 2 | `/**` Cria a hipótese de que f é decrescente em um intervalo. |
| `symmath::derivative_term` (Expression · 2 param) | `include/symmath/core/expression.hpp:1042` | 2 | `/**` Cria um nó Derivative com função e ordens por variável. |
| `symmath::describe` (const NodeDescriptor* · 1 param) | `include/symmath/core/node/node_descriptor.hpp:32` | 1 | `/**` Consulta o descritor de uma identidade. |
| `symmath::deserialize_expression` (std::optional<Expression> · 1 param) | `include/symmath/core/serialization.hpp:33` | 1 | `/**` Desserializa texto produzido por serialize_expression. |
| `symmath::ei` (Expression · 1 param) | `include/symmath/core/expression.hpp:1339` | 1 | `/**` Constrói o nó Fn ei sem avaliar. |
| `symmath::equal` (Assumption · 2 param) | `include/symmath/core/assumptions.hpp:340` | 1 | `/**` Cria a hipótese de igualdade lhs == rhs. |
| `symmath::equivalent` (bool · 2 param) | `include/symmath/core/equivalence.hpp:40` | 1 | `/**` Testa equivalência matemática entre duas expressões. |
| `symmath::equivalent` (bool · 3 param) | `include/symmath/core/equivalence.hpp:48` | 2 | `/**` Testa equivalência matemática sob hipóteses declaradas. |
| `symmath::equivalent` (bool · 3 param) | `include/symmath/core/equivalence.hpp:57` | 2 | `/**` Testa equivalência matemática com orçamento explícito de trabalho. |
| `symmath::erf` (Expression · 1 param) | `include/symmath/core/expression.hpp:1384` | 1 | `/**` Constrói o nó Fn erf sem avaliar. |
| `symmath::error_of` ([[nodiscard]] inline const Error& · 1 param) | `include/symmath/core/error.hpp:64` | 7 | `/**` Extrai o erro de um Result de falha. |
| `symmath::error_of` ([[nodiscard]] inline const Error& · 1 param) | `include/symmath/core/error.hpp:78` | 5 | `/**` Extrai o erro de um MaybeResult de falha. |
| `symmath::estimate_footprint` (std::size_t · 1 param) | `include/symmath/core/complexity.hpp:53` | 1 | `/**` Estima a ocupação em bytes da representação de uma expressão. |
| `symmath::euler` (Expression · 0 param) | `include/symmath/core/constants.hpp:21` | 1 | `/**` Retorna o nó Constant "e", base do logaritmo natural. |
| `symmath::evaluate_cost` (long long · 2 param) | `include/symmath/core/complexity.hpp:45` | 1 | `/**` Avalia um critério de custo sobre uma expressão. |
| `symmath::even` (Result<Assumption> · 1 param) | `include/symmath/core/assumptions.hpp:277` | 1 | `/**` Cria a hipótese de paridade par para uma função abstrata. |
| `symmath::exact_sqrt` (std::optional<Rational> · 1 param) | `include/symmath/core/rational_value.hpp:209` | 1 | `/**` Calcula a raiz quadrada exata de um racional. |
| `symmath::exact_sqrt` (std::optional<Rational> · 1 param) | `include/symmath/core/rational_value.hpp:216` | 1 | `/**` Calcula a raiz quadrada exata de um inteiro. |
| `symmath::exact_sqrt_refusal_name` (const char* · 1 param) | `include/symmath/core/rational_value.hpp:183` | 1 | `/**` Retorna o nome diagnóstico de um ExactSqrtRefusal. |
| `symmath::exact_sqrt_report` (ExactSqrtResult · 1 param) | `include/symmath/core/rational_value.hpp:195` | 1 | `/**` Calcula a raiz quadrada exata de um racional, com recusa nomeada. |
| `symmath::exact_sqrt_report` (ExactSqrtResult · 1 param) | `include/symmath/core/rational_value.hpp:202` | 1 | `/**` Calcula a raiz quadrada exata de um inteiro, com recusa nomeada. |
| `symmath::exp` (Expression · 1 param) | `include/symmath/core/expression.hpp:1301` | 1 | `/**` Constrói o nó Fn exp sem avaliar. |
| `symmath::expr_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1445` | 1 | `/**` Testa igualdade estrutural entre duas expressões. |
| `symmath::expression_from_numeric` (std::optional<Expression> · 1 param) | `include/symmath/core/numeric_core.hpp:49` | 1 | `/**` Converte um valor da facade de volta para expressão. |
| `symmath::expression_hash` (std::size_t · 1 param) | `include/symmath/core/equivalence.hpp:104` | 1 | `/**` Hash estrutural determinístico de uma expressão (docs/nodes_passo2.md §7.2). |
| `symmath::expression_head` (NodeIdentity · 1 param) | `include/symmath/core/expression.hpp:1151` | 1 | `/**` Retorna o cabeçalho estrutural do nó, ou seja, seu tipo. |
| `symmath::extended_kind_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:95` | 1 | `/**` Retorna o nome diagnóstico de um ExtendedKind. |
| `symmath::extended_kind_of` (ExtendedKind · 1 param) | `include/symmath/core/expression.hpp:903` | 1 | `/**` Retorna a espécie de um nó Extended. |
| `symmath::failure_family_name` (const char* · 1 param) | `include/symmath/core/failure_matrix.hpp:475` | 1 | `/**` Retorna o nome diagnóstico de uma família de falha. |
| `symmath::failure_kind_name` (const char* · 1 param) | `include/symmath/core/failure.hpp:50` | 1 | `/**` Retorna o nome diagnóstico canônico de um FailureKind. |
| `symmath::failure_matrix_as_text` (std::string · 0 param) | `include/symmath/core/failure_matrix.hpp:488` | 1 | `/**` Formata a matriz inteira como texto humano, uma linha por entrada. |
| `symmath::failure_matrix_lookup` (const FailureMatrixEntry* · 1 param) | `include/symmath/core/failure_matrix.hpp:482` | 1 | `/**` Busca um literal canônico em todas as famílias. |
| `symmath::family_of` (NodeFamily · 1 param) | `include/symmath/core/node/node_identity.hpp:23` | 1 | `/**` Retorna a família do nó de uma expressão. |
| `symmath::floor` (Expression · 1 param) | `include/symmath/core/expression.hpp:1389` | 1 | `/**` Constrói o nó Fn floor sem avaliar. |
| `symmath::fn_kind_name` (std::string_view · 1 param) | `include/symmath/core/expression.hpp:209` | 1 | `/**` Retorna o nome ASCII de um enumerador de função. |
| `symmath::fn_kind_of` (FnKind · 1 param) | `include/symmath/core/expression.hpp:203` | 1 | `/**` Converte um nome externo no enumerador do catálogo de funções. |
| `symmath::for_each_failure_matrix_entry` (std::size_t · 1 param) | `include/symmath/core/failure_matrix.hpp:495` | 9 | `/**` Itera somente leitura sobre a matriz chamando o callback por entrada. |
| `symmath::format` (std::string · 1 param) | `include/symmath/core/format.hpp:27` | 1 | `/**` Formata uma expressão como dump prefixado estável. |
| `symmath::format` (std::string · 1 param) | `include/symmath/core/format.hpp:34` | 1 | `/**` Formata uma hipótese como texto diagnosticável. |
| `symmath::format` (std::string · 1 param) | `include/symmath/core/format.hpp:40` | 1 | `/**` Formata uma coleção de hipóteses como conjunção textual. |
| `symmath::format_into` (std::size_t · 3 param) | `include/symmath/core/format.hpp:50` | 1 | `/**` Escreve a formatação de uma expressão em buffer do chamador sem alocar. |
| `symmath::format_into` (std::size_t · 3 param) | `include/symmath/core/format.hpp:60` | 1 | `/**` Escreve a formatação de hipóteses em buffer do chamador sem alocar. |
| `symmath::free_symbols_of` (std::vector<Identifier> · 1 param) | `include/symmath/core/free_symbols.hpp:35` | 1 | `/**` Coleta os símbolos livres, em ordem de primeira aparição. |
| `symmath::from_end` (Index · 1 param) | `include/symmath/core/index.hpp:64` | 4 | `/**` Cria um índice contado a partir do fim. |
| `symmath::function_of` (Result<Assumption> · 2 param) | `include/symmath/core/assumptions.hpp:322` | 1 | `/**` Cria a hipótese de que f é função da variável indicada. |
| `symmath::gamma` (Expression · 1 param) | `include/symmath/core/expression.hpp:1311` | 1 | `/**` Constrói o nó Fn gamma sem avaliar. |
| `symmath::gaussian_add` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:128` | 1 | `/**` Soma dois valores gaussianos. |
| `symmath::gaussian_collapsed_rational` (std::optional<Rational> · 1 param) | `include/symmath/core/gaussian_value.hpp:176` | 1 | `/**` Colapsa um valor gaussiano para Rational quando a parte imaginária é zero. |
| `symmath::gaussian_div` (std::optional<GaussianValue> · 2 param) | `include/symmath/core/gaussian_value.hpp:149` | 2 | `/**` Divide dois valores gaussianos por racionalização exata. |
| `symmath::gaussian_mul` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:142` | 1 | `/**` Multiplica dois valores gaussianos. |
| `symmath::gaussian_neg` (GaussianValue · 1 param) | `include/symmath/core/gaussian_value.hpp:121` | 1 | `/**` Nega um valor gaussiano. |
| `symmath::gaussian_pow` (std::optional<GaussianValue> · 2 param) | `include/symmath/core/gaussian_value.hpp:157` | 2 | `/**` Eleva um valor gaussiano a potência inteira. |
| `symmath::gaussian_pow_signed` (std::optional<GaussianValue> · 2 param) | `include/symmath/core/gaussian_value.hpp:168` | 2 | `/**` Eleva um valor gaussiano a potência inteira com expoente assinado [D-04]. |
| `symmath::gaussian_sub` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:135` | 1 | `/**` Subtrai dois valores gaussianos. |
| `symmath::gaussian_to_double` (std::optional<double> · 1 param) | `include/symmath/core/gaussian_value.hpp:182` | 1 | `/**` Converte um valor gaussiano para double quando colapsa para Rational em alcance. |
| `symmath::gaussian_value` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:114` | 1 | `/**` Cria um valor gaussiano a partir das partes reais. |
| `symmath::getNodeProperties` (NodeProperty · 1 param) | `include/symmath/core/node/node_properties.hpp:55` | 1 | `/**` Retorna o conjunto de propriedades de uma identidade na tabela |
| `symmath::greater` (Assumption · 2 param) | `include/symmath/core/assumptions.hpp:328` | 1 | `/**` Cria a hipótese de desigualdade estrita lhs > rhs. |
| `symmath::hasProperty` (bool · 2 param) | `include/symmath/core/node/node_properties.hpp:64` | 1 | `/**` Testa se uma identidade possui uma propriedade intrínseca. |
| `symmath::has_free_symbol` (bool · 1 param) | `include/symmath/core/free_symbols.hpp:28` | 1 | `/**` Testa se `expression` contém algum símbolo livre. |
| `symmath::hash_integer` (std::size_t · 1 param) | `include/symmath/core/integer.hpp:456` | 1 | `/**` Calcula o hash de um inteiro. |
| `symmath::head` (Head · 1 param) | `include/symmath/core/head.hpp:84` | 1 | `/**` Retorna o cabeçalho extensível de qualquer expressão. |
| `symmath::head_kind_name` (std::string_view · 1 param) | `include/symmath/core/head.hpp:91` | 1 | `/**` Retorna o nome diagnóstico de um HeadKind. |
| `symmath::hold` (Expression · 2 param) | `include/symmath/core/expression.hpp:832` | 1 | `/**` Cria um nó Hold com o modo de segurança indicado. |
| `symmath::hold_kind_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:825` | 1 | `/**` Retorna o nome diagnóstico de um HoldKind. |
| `symmath::hold_kind_of` (HoldKind · 1 param) | `include/symmath/core/expression.hpp:838` | 1 | `/**` Retorna o modo de um nó Hold. |
| `symmath::identifier_text` (std::string_view · 1 param) | `include/symmath/core/identifier.hpp:111` | 1 | `/**` Retorna o texto diagnóstico do identificador. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/algebraic_node.hpp:18` | 3 | `/**` Identidade (família Algebraic + subtipo) de um subtipo da família Algebraic. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/atomic_node.hpp:16` | 3 | `/**` Identidade (família Atomic + subtipo) de um subtipo da família Atomic. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/calculus_node.hpp:24` | 3 | `/**` Identidade (família Calculus + subtipo) de um subtipo da família Calculus. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/evaluation_node.hpp:16` | 3 | `/**` Identidade (família Evaluation + subtipo) de um subtipo da família Evaluation. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/functional_node.hpp:17` | 3 | `/**` Identidade (família Functional + subtipo) de um subtipo da família Functional. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/linear_algebra_node.hpp:19` | 3 | `/**` Identidade (família LinearAlgebra + subtipo) de um subtipo da família LinearAlgebra. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/logic_node.hpp:19` | 3 | `/**` Identidade (família Logic + subtipo) de um subtipo da família Logic. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/numeric_node.hpp:24` | 3 | `//` Fábrica validada de identidade para esta família: o subtipo é o ordinal do |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/quantum_node.hpp:21` | 3 | `/**` Identidade (família Quantum + subtipo) de um subtipo da família Quantum. |
| `symmath::identity_of` (NodeIdentity · 1 param) | `include/symmath/core/node/types/structural_node.hpp:16` | 3 | `/**` Identidade (família Structural + subtipo) de um subtipo da família Structural. |
| `symmath::igcd` (Integer · 2 param) | `include/symmath/core/rational_value.hpp:164` | 1 | `/**` Calcula o máximo divisor comum de dois inteiros. |
| `symmath::imaginary` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:244` | 1 | `/**` Cria a hipótese de que x é imaginário puro [C-F05]. |
| `symmath::imaginary_unit` (Expression · 0 param) | `include/symmath/core/constants.hpp:26` | 1 | `/**` Retorna o nó Constant "I", a unidade imaginária. |
| `symmath::inactive` (Expression · 1 param) | `include/symmath/core/expression.hpp:942` | 1 | `/**` Cria um nó Inactive que nunca avalia seu conteúdo. |
| `symmath::increasing_on` (Result<Assumption> · 3 param) | `include/symmath/core/assumptions.hpp:305` | 2 | `/**` Cria a hipótese de que f é crescente em um intervalo. |
| `symmath::indeterminate` (Expression · 0 param) | `include/symmath/core/expression.hpp:891` | 1 | `/**` Cria um nó Extended de valor indeterminado. |
| `symmath::index_equal` (bool · 2 param) | `include/symmath/core/index.hpp:89` | 1 | `/**` Testa igualdade estrutural entre índices. |
| `symmath::index_kind_name` (const char* · 1 param) | `include/symmath/core/index.hpp:41` | 1 | `/**` Retorna o nome diagnóstico de um IndexKind. |
| `symmath::injective` (Result<Assumption> · 2 param) | `include/symmath/core/assumptions.hpp:297` | 1 | `/**` Cria a hipótese de injetividade de f em um domínio. |
| `symmath::integer` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:249` | 1 | `/**` Cria a hipótese de que n é inteiro. |
| `symmath::integral_term` (Expression · 2 param) | `include/symmath/core/expression.hpp:1093` | 1 | `/**` Cria um nó Calculus::Integral indefinido não avaliado (2 args: integrando, variável). |
| `symmath::integral_term` (Expression · 4 param) | `include/symmath/core/expression.hpp:1101` | 2 | `/**` Cria um nó Calculus::Integral definido não avaliado (4 args: integrando, variável, limites). |
| `symmath::interval_order_valid` (bool · 2 param) | `include/symmath/core/interval.hpp:144` | 1 | `/**` Testa se a ordem dos limites é válida. |
| `symmath::interval_refusal_name` (const char* · 1 param) | `include/symmath/core/interval.hpp:30` | 1 | `/**` Retorna o nome diagnóstico de um IntervalRefusal. |
| `symmath::invariant_violation` (const char* · 1 param) | `include/symmath/core/node_invariants.hpp:27` | 1 | `/**` Retorna o nome do problema encontrado, ou nullptr quando válido. |
| `symmath::is_algebraic` (bool · 1 param) | `include/symmath/core/expression.hpp:70` | 1 | `/**` True somente quando a família de `identity` é Algebraic. |
| `symmath::is_any_of` (bool · 2 param) | `include/symmath/core/expression.hpp:54` | 4 | `//` Forma compacta de uma cadeia `is_kind(...) \|\| is_kind(...) \|\| ...` sobre |
| `symmath::is_any_of` (bool · 2 param) | `include/symmath/core/expression.hpp:59` | 4 | `/**` True quando `identity` é um dos subtipos de família dados (pelo menos um). |
| `symmath::is_approximate` (bool · 1 param) | `include/symmath/core/expression.hpp:728` | 1 | `/**` Testa se a expressão é um nó Numeric. |
| `symmath::is_atomic` (bool · 1 param) | `include/symmath/core/expression.hpp:68` | 1 | `/**` True somente quando a família de `identity` é Atomic. |
| `symmath::is_boolean` (bool · 1 param) | `include/symmath/core/expression.hpp:1061` | 1 | `/**` Testa se a expressão é um nó Logic::Boolean. |
| `symmath::is_calculus` (bool · 1 param) | `include/symmath/core/expression.hpp:78` | 1 | `/**` True somente quando a família de `identity` é Calculus. |
| `symmath::is_complex_number` (bool · 1 param) | `include/symmath/core/expression.hpp:753` | 1 | `/**` Testa se a expressão é um nó Complex. |
| `symmath::is_conditional` (bool · 1 param) | `include/symmath/core/expression.hpp:1006` | 1 | `/**` Testa se a expressão é um relacional ou lógico nível expressão. |
| `symmath::is_constant_named` (bool · 2 param) | `include/symmath/core/constants.hpp:34` | 1 | `/**` Testa se o nó é Constant com exatamente o nome textual informado. |
| `symmath::is_constructible_identity` (bool · 1 param) | `include/symmath/core/node/node_identity.hpp:95` | 1 | `/**` Indica identidade construtível: válida e não reservada. |
| `symmath::is_custom_function` (bool · 1 param) | `include/symmath/core/expression.hpp:923` | 1 | `/**` Testa se a expressão é um nó Fn de função custom. |
| `symmath::is_derivative` (bool · 1 param) | `include/symmath/core/expression.hpp:1049` | 1 | `/**` Testa se a expressão é um nó Derivative. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1452` | 1 | `/**` Testa igualdade estrutural entre duas expressões. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1459` | 1 | `/**` Testa igualdade estrutural entre um optional e uma expressão. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1466` | 1 | `/**` Testa igualdade estrutural entre uma expressão e um optional. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1473` | 1 | `/**` Testa igualdade estrutural entre dois optionais. |
| `symmath::is_evaluation` (bool · 1 param) | `include/symmath/core/expression.hpp:74` | 1 | `/**` True somente quando a família de `identity` é Evaluation. |
| `symmath::is_extended` (bool · 1 param) | `include/symmath/core/expression.hpp:897` | 1 | `/**` Testa se a expressão é um nó Extended. |
| `symmath::is_failure` (bool · 1 param) | `include/symmath/core/failure.hpp:57` | 1 | `/**` Testa se um FailureKind representa falha. |
| `symmath::is_functional` (bool · 1 param) | `include/symmath/core/expression.hpp:72` | 1 | `/**` True somente quando a família de `identity` é Functional. |
| `symmath::is_held` (bool · 1 param) | `include/symmath/core/expression.hpp:844` | 1 | `/**` Testa se a expressão é um nó Hold. |
| `symmath::is_inactive` (bool · 1 param) | `include/symmath/core/expression.hpp:948` | 1 | `/**` Testa se a expressão é um nó Inactive. |
| `symmath::is_kind` (bool · 2 param) | `include/symmath/core/expression.hpp:47` | 4 | `//` Predicado de identidade: o substituto de `type == NodeType::X` após a |
| `symmath::is_limit` (bool · 1 param) | `include/symmath/core/expression.hpp:1115` | 1 | `/**` Testa se a expressão é um nó Calculus::Limit. |
| `symmath::is_linear_algebra` (bool · 1 param) | `include/symmath/core/expression.hpp:80` | 3 | `/**` True somente quando a família de `identity` é LinearAlgebra. |
| `symmath::is_list` (bool · 1 param) | `include/symmath/core/expression.hpp:861` | 1 | `/**` Testa se a expressão é um nó List. |
| `symmath::is_logic` (bool · 1 param) | `include/symmath/core/expression.hpp:84` | 1 | `/**` True somente quando a família de `identity` é Logic. |
| `symmath::is_matrix_node` (bool · 1 param) | `include/symmath/core/expression.hpp:1137` | 1 | `/**` Testa se a expressão é um nó LinearAlgebra::Matrix. |
| `symmath::is_numeric` (bool · 1 param) | `include/symmath/core/expression.hpp:66` | 1 | `/**` Predicados por família (só a família, sem subtipo): para cadeias que |
| `symmath::is_piecewise` (bool · 1 param) | `include/symmath/core/expression.hpp:1034` | 1 | `/**` Testa se a expressão é um nó Piecewise. |
| `symmath::is_reserved_function_name` (bool · 1 param) | `include/symmath/core/expression.hpp:917` | 1 | `/**` Testa se um nome é reservado ou pertence ao catálogo nativo. |
| `symmath::is_reserved_identity` (bool · 1 param) | `include/symmath/core/node/node_identity.hpp:88` | 1 | `/**` Indica identidade reservada: conhecida e nomeada, mas sem construtor |
| `symmath::is_root_object` (bool · 1 param) | `include/symmath/core/expression.hpp:1019` | 1 | `/**` Testa se a expressão é um nó RootOf. |
| `symmath::is_structural` (bool · 1 param) | `include/symmath/core/expression.hpp:76` | 1 | `/**` True somente quando a família de `identity` é Structural. |
| `symmath::is_symbol` (bool · 1 param) | `include/symmath/core/symbol.hpp:18` | 1 | `/**` Testa se a expressão é um nó Symbol. |
| `symmath::is_valid` (bool · 1 param) | `include/symmath/core/node/node_identity.hpp:80` | 1 | `/**` Valida uma identidade completa: família válida e subtipo válido para |
| `symmath::is_valid_family` (bool · 1 param) | `include/symmath/core/node/node_identity.hpp:60` | 1 | `/**` Valida uma família: deve ser uma das dez famílias reais, nunca a |
| `symmath::is_valid_properties` (bool · 2 param) | `include/symmath/core/node/node_descriptor.hpp:49` | 1 | `/**` Verifica apenas invariantes UNIVERSAIS de propriedades (docs/nodes_passo2.md §5.5): |
| `symmath::is_valid_subtype` (bool · 2 param) | `include/symmath/core/node/node_identity.hpp:70` | 1 | `/**` Valida um subtipo dentro da sua família: deve ser um enumerador real |
| `symmath::join` (std::string · 2 param) | `include/symmath/core/format.hpp:68` | 2 | `/**` Concatena os dumps de várias expressões com um separador. |
| `symmath::lambda` (Expression · 2 param) | `include/symmath/core/expression.hpp:808` | 1 | `/**` Cria um termo lambda com parâmetros e corpo. |
| `symmath::leaf_count_cost` (ComplexityFunction · 0 param) | `include/symmath/core/complexity.hpp:27` | 1 | `/**` Retorna o critério de custo pela contagem de folhas. |
| `symmath::less` (Assumption · 2 param) | `include/symmath/core/assumptions.hpp:334` | 1 | `/**` Cria a hipótese de desigualdade estrita lhs < rhs. |
| `symmath::limit_term` (Expression · 2 param) | `include/symmath/core/expression.hpp:1109` | 1 | `/**` Cria um nó Calculus::Limit não avaliado (2 args: expressão, variável ligada). |
| `symmath::list` (Expression · 1 param) | `include/symmath/core/expression.hpp:850` | 1 | `/**` Cria um nó List a partir de uma lista de inicialização. |
| `symmath::list` (Expression · 1 param) | `include/symmath/core/expression.hpp:855` | 1 | `/**` Cria um nó List a partir de um vetor. |
| `symmath::log` (Expression · 1 param) | `include/symmath/core/expression.hpp:1306` | 1 | `/**` Constrói o nó Fn log sem avaliar. |
| `symmath::logic_op_of` (std::optional<RelationKind> · 1 param) | `include/symmath/core/expression.hpp:691` | 1 | `/**` Projeta um nó Logic::LogicalOp na sua espécie (And/Or/Not). |
| `symmath::machine_decimal_digits` (std::size_t · 0 param) | `include/symmath/core/machine_precision.hpp:74` | 1 | `/**` Retorna os dígitos decimais distinguíveis da configuração. |
| `symmath::machine_default_tolerance` (double · 0 param) | `include/symmath/core/machine_precision.hpp:84` | 1 | `/**` Retorna a tolerância default do mundo aproximado derivada da configuração. |
| `symmath::machine_eps` (double · 0 param) | `include/symmath/core/machine_precision.hpp:69` | 1 | `/**` Retorna o epsilon da máquina da configuração corrente. |
| `symmath::machine_power_of_ten` (double · 1 param) | `include/symmath/core/machine_precision.hpp:90` | 1 | `/**` Retorna potência de dez exata por tabela de literais. |
| `symmath::machine_precision` (const MachinePrecision& · 0 param) | `include/symmath/core/machine_precision.hpp:55` | 1 | `/**` Retorna a configuração global de precisão. |
| `symmath::machine_precision_from_ieee` (MachinePrecision · 2 param) | `include/symmath/core/machine_precision.hpp:49` | 1 | `/**` Declara uma precisão de formato IEEE. |
| `symmath::machine_precision_measure_binary64` (MachinePrecision · 0 param) | `include/symmath/core/machine_precision.hpp:41` | 1 | `/**` Mede a precisão do double do host real. |
| `symmath::machine_working_digits` (long long · 0 param) | `include/symmath/core/machine_precision.hpp:79` | 1 | `/**` Retorna os dígitos decimais garantidos pela mantissa. |
| `symmath::make_add` (Expression · 1 param) | `include/symmath/core/expression.hpp:784` | 1 | `/**` Cria um nó Add sobre os termos dados, sem simplificação. |
| `symmath::make_fn` (Expression · 2 param) | `include/symmath/core/expression.hpp:801` | 1 | `/**` Cria um nó Fn com enumerador e argumentos dados, sem validar aridade. |
| `symmath::make_mul` (Expression · 1 param) | `include/symmath/core/expression.hpp:789` | 1 | `/**` Cria um nó Mul sobre os fatores dados, sem simplificação. |
| `symmath::make_pow` (Expression · 2 param) | `include/symmath/core/expression.hpp:795` | 1 | `/**` Cria um nó Pow com exatamente dois operandos, sem validar domínio. |
| `symmath::make_product` (Expression · 4 param) | `include/symmath/core/expression.hpp:1085` | 2 | `/**` Cria um nó Calculus::Product não avaliado: Π termo, index de lower a upper. |
| `symmath::make_sum` (Expression · 4 param) | `include/symmath/core/expression.hpp:1076` | 2 | `/**` Cria um nó Calculus::Sum não avaliado: Σ termo, index de lower a upper. |
| `symmath::matrix_node` (Expression · 1 param) | `include/symmath/core/expression.hpp:1131` | 1 | `/**` Cria um nó LinearAlgebra::Matrix a partir de linhas (cada linha vira um List). |
| `symmath::mentions_symbol` (bool · 2 param) | `include/symmath/core/free_symbols.hpp:21` | 1 | `/**` Testa se `symbol` ocorre livremente em `expression`. |
| `symmath::mul` (Expression · 1 param) | `include/symmath/core/expression.hpp:1162` | 1 | `/**` Cria um nó Mul a partir de uma lista de inicialização. |
| `symmath::negative` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:266` | 1 | `/**` Cria a hipótese de que x é negativo (x < 0) [PRED-SIMPL]. |
| `symmath::negative_infinity` (Expression · 0 param) | `include/symmath/core/expression.hpp:882` | 1 | `/**` Cria um nó Extended de infinito negativo. |
| `symmath::node_category` (NodeCategory · 1 param) | `include/symmath/core/expression.hpp:110` | 1 | `/**` Classifica uma identidade na sua categoria de tratamento (segunda camada). |
| `symmath::node_category_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:117` | 1 | `/**` Retorna o nome diagnóstico de um NodeCategory. |
| `symmath::node_count_cost` (ComplexityFunction · 0 param) | `include/symmath/core/complexity.hpp:22` | 1 | `/**` Retorna o critério de custo pela contagem de nós. |
| `symmath::node_family_name` (const char* · 1 param) | `include/symmath/core/node/node_identity.hpp:38` | 1 | `/**` Retorna o nome diagnóstico de uma família. |
| `symmath::node_identity_count` (std::size_t · 1 param) | `include/symmath/core/node/node_identity.hpp:31` | 1 | `/**` Retorna a quantidade de enumeradores da família, incluindo a |
| `symmath::node_identity_name` (std::string · 1 param) | `include/symmath/core/node/node_identity.hpp:52` | 1 | `/**` Retorna o nome diagnóstico composto "familia.subtipo". |
| `symmath::node_invariants_hold` (bool · 1 param) | `include/symmath/core/node_invariants.hpp:20` | 1 | `/**` Testa se o nó respeita as aridades e identidades exigidas por sua espécie. |
| `symmath::node_subtype_name` (std::string_view · 1 param) | `include/symmath/core/node/node_identity.hpp:45` | 1 | `/**` Retorna o nome diagnóstico do subtipo de uma identidade. |
| `symmath::nonnegative` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:271` | 1 | `/**` Cria a hipótese de que x é não-negativo (x >= 0) [PRED-SIMPL]. |
| `symmath::nonzero` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:259` | 1 | `/**` Cria a hipótese de que x é não nulo. |
| `symmath::number` (Expression · 1 param) | `include/symmath/core/expression.hpp:759` | 1 | `/**` Cria um nó Rational inteiro a partir de um long long. |
| `symmath::number` (Expression · 1 param) | `include/symmath/core/expression.hpp:771` | 1 | `/**` Cria um nó Rational a partir de um Integer arbitrário. |
| `symmath::numeric_accepts` (NumericFacadeBoundary · 1 param) | `include/symmath/core/numeric_facade.hpp:166` | 1 | `/**` Testa se um racional exato cabe no contrato nativo da facade. |
| `symmath::numeric_add` (std::optional<NumericValue> · 2 param) | `include/symmath/core/numeric_facade.hpp:122` | 2 | `/**` Soma dois valores promovendo para o mundo aproximado quando necessário. |
| `symmath::numeric_div` (std::optional<NumericValue> · 2 param) | `include/symmath/core/numeric_facade.hpp:146` | 2 | `/**` Divide dois valores promovendo para o mundo aproximado quando necessário. |
| `symmath::numeric_from_expression` (NumericFromExpression · 1 param) | `include/symmath/core/numeric_core.hpp:42` | 1 | `/**` Converte uma expressão numérica para a facade, com recusa nomeada. |
| `symmath::numeric_kind_name` (const char* · 1 param) | `include/symmath/core/numeric_facade.hpp:30` | 1 | `/**` Retorna o nome diagnóstico de um NumericKind. |
| `symmath::numeric_mul` (std::optional<NumericValue> · 2 param) | `include/symmath/core/numeric_facade.hpp:138` | 2 | `/**` Multiplica dois valores promovendo para o mundo aproximado quando necessário. |
| `symmath::numeric_neg` (std::optional<NumericValue> · 1 param) | `include/symmath/core/numeric_facade.hpp:153` | 1 | `/**` Nega um valor. |
| `symmath::numeric_origin_name` (const char* · 1 param) | `include/symmath/core/numeric_facade.hpp:217` | 1 | `/**` Retorna o nome canônico de uma NumericOrigin. |
| `symmath::numeric_origin_of` (NumericOrigin · 1 param) | `include/symmath/core/numeric_facade.hpp:223` | 1 | `/**` Deriva a origem do domínio armazenado do valor. |
| `symmath::numeric_refusal_name` (const char* · 1 param) | `include/symmath/core/numeric_core.hpp:30` | 1 | `/**` Retorna o nome diagnóstico de uma NumericRefusal. |
| `symmath::numeric_sub` (std::optional<NumericValue> · 2 param) | `include/symmath/core/numeric_facade.hpp:130` | 2 | `/**` Subtrai dois valores promovendo para o mundo aproximado quando necessário. |
| `symmath::numeric_value_of` (Numeric · 1 param) | `include/symmath/core/expression.hpp:734` | 1 | `/**` Retorna o valor Numeric de uma expressão aproximada. |
| `symmath::odd` (Result<Assumption> · 1 param) | `include/symmath/core/assumptions.hpp:283` | 1 | `/**` Cria a hipótese de paridade ímpar para uma função abstrata. |
| `symmath::ok` ([[nodiscard]] inline bool · 1 param) | `include/symmath/core/error.hpp:43` | 4 | `/**` Testa se um Result contém o valor. |
| `symmath::ok` ([[nodiscard]] inline bool · 1 param) | `include/symmath/core/error.hpp:53` | 4 | `/**` Testa se um MaybeResult contém o canal de verificação. |
| `symmath::operator!=` (bool · 2 param) | `include/symmath/core/expression.hpp:416` | 4 | `/**` Testa diferença de handle por ponteiro armazenado. |
| `symmath::operator&` (NodeProperty · 2 param) | `include/symmath/core/node/node_properties.hpp:43` | 4 | `/**` Intersecção (AND) de dois conjuntos de propriedades de nó. |
| `symmath::operator&&` (Assumptions · 2 param) | `include/symmath/core/assumptions.hpp:228` | 1 | `/**` Concatena duas coleções em uma nova coleção. |
| `symmath::operator*` (Expression · 2 param) | `include/symmath/core/expression.hpp:1194` | 1 | `/**` Cria um nó Mul com dois operandos. |
| `symmath::operator*` (Expression · 2 param) | `include/symmath/core/expression.hpp:1262` | 1 | `/**` Cria produto entre uma expressão e um long long. |
| `symmath::operator+` (Expression · 1 param) | `include/symmath/core/expression.hpp:1170` | 1 | `/**` Retorna a própria expressão sem construir novo nó. |
| `symmath::operator+` (Expression · 2 param) | `include/symmath/core/expression.hpp:1182` | 1 | `/**` Cria um nó Add com dois operandos. |
| `symmath::operator+` (Expression · 2 param) | `include/symmath/core/expression.hpp:1250` | 1 | `/**` Cria soma entre uma expressão e um long long. |
| `symmath::operator-` (Expression · 1 param) | `include/symmath/core/expression.hpp:1176` | 1 | `/**` Cria o negativo de uma expressão como produto por -1. |
| `symmath::operator-` (Expression · 2 param) | `include/symmath/core/expression.hpp:1188` | 1 | `/**` Cria um nó Add de a e o negativo de b. |
| `symmath::operator-` (Expression · 2 param) | `include/symmath/core/expression.hpp:1256` | 1 | `/**` Cria subtração entre uma expressão e um long long. |
| `symmath::operator/` (Expression · 2 param) | `include/symmath/core/expression.hpp:1200` | 1 | `/**` Cria a razão de dois operandos como produto por potência inversa. |
| `symmath::operator/` (Expression · 2 param) | `include/symmath/core/expression.hpp:1268` | 1 | `/**` Cria razão entre uma expressão e um long long. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/expression.hpp:1489` | 1 | `/**` Imprime a expressão via o formatador único, em dump prefixado estável. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/format.hpp:81` | 1 | `/**` Imprime uma expressão via o formatador único. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/integer.hpp:448` | 1 | `/**` Imprime o inteiro decimal em um stream. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/rational_value.hpp:227` | 1 | `/**` Imprime o racional como inteiro ou fração. |
| `symmath::operator==` (bool · 2 param) | `include/symmath/core/expression.hpp:406` | 4 | `/**` Testa identidade de handle por ponteiro armazenado. |
| `symmath::operator==` (bool · 2 param) | `include/symmath/core/expression.hpp:425` | 2 | `/**` Testa se o handle não é nulo. |
| `symmath::operator^` (Expression · 2 param) | `include/symmath/core/expression.hpp:1206` | 1 | `/**` Cria um nó Pow com base e expoente dados. |
| `symmath::operator^` (Expression · 2 param) | `include/symmath/core/expression.hpp:1274` | 1 | `/**` Cria uma potência entre uma expressão e um long long. |
| `symmath::operator^` (Expression · 2 param) | `include/symmath/core/expression.hpp:1280` | 1 | `/**` Cria uma potência entre um long long e uma expressão. |
| `symmath::operator\|` (NodeProperty · 2 param) | `include/symmath/core/node/node_properties.hpp:37` | 4 | ↪ doc na declaração (header) |
| `symmath::order_result_name` (const char* · 1 param) | `include/symmath/core/equivalence.hpp:69` | 1 | `/**` Retorna o nome diagnóstico de um OrderResult. |
| `symmath::periodic` (Result<Assumption> · 2 param) | `include/symmath/core/assumptions.hpp:290` | 1 | `/**` Cria a hipótese de periodicidade para uma função abstrata. |
| `symmath::pi` (Expression · 0 param) | `include/symmath/core/constants.hpp:16` | 1 | `/**` Retorna o nó Constant "pi". |
| `symmath::piecewise` (Expression · 2 param) | `include/symmath/core/expression.hpp:1027` | 2 | `/**` Cria um nó Piecewise com pares condição/valor e valor padrão opcional. |
| `symmath::position` (Index · 1 param) | `include/symmath/core/index.hpp:54` | 4 | `/**` Cria um índice pela posição n-ésima, base 1. |
| `symmath::positive` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:254` | 1 | `/**` Cria a hipótese de que x é positivo. |
| `symmath::positive_infinity` (Expression · 0 param) | `include/symmath/core/expression.hpp:878` | 1 | `/**` Cria um nó Extended de infinito positivo. |
| `symmath::pow` (Expression · 2 param) | `include/symmath/core/expression.hpp:1213` | 1 | `/**` Cria um nó Pow com base e expoente dados. |
| `symmath::pow` (Expression · 2 param) | `include/symmath/core/expression.hpp:1219` | 1 | `/**` Cria um nó Pow com expoente inteiro pequeno. |
| `symmath::predicate_kind_name` (const char* · 1 param) | `include/symmath/core/assumptions.hpp:58` | 1 | `/**` Retorna o nome diagnóstico de um PredicateKind. |
| `symmath::proof_origin_name` (const char* · 1 param) | `include/symmath/core/proof_origin.hpp:48` | 1 | `/**` Retorna o literal canônico ASCII da origem de validação. |
| `symmath::property_name` (const char* · 1 param) | `include/symmath/core/assumptions.hpp:405` | 1 | `/**` * @details Nome diagnostico de uma Property; "?" fora do enum. |
| `symmath::prove` (TruthValue · 3 param) | `include/symmath/core/assumptions.hpp:402` | 2 | `/**` Prova (ou refuta) uma propriedade de `expr` sob `assumptions`. |
| `symmath::rational` (Expression · 2 param) | `include/symmath/core/expression.hpp:766` | 1 | `/**` Cria um nó Rational exato normalizado. |
| `symmath::rational` (Expression · 2 param) | `include/symmath/core/expression.hpp:778` | 1 | `/**` Cria um nó Rational exato a partir de numerador e denominador arbitrários. |
| `symmath::real` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:234` | 1 | `/**` Cria a hipótese de que x é real. |
| `symmath::rebuild` (Expression · 2 param) | `include/symmath/core/expression.hpp:873` | 1 | `/**` Constrói um nó novo a partir de head e argumentos. |
| `symmath::recognize_rational` (RationalRecognition · 3 param) | `include/symmath/core/numeric_facade.hpp:196` | 2 | `/**` Reconhece o melhor representante racional de um valor dentro de tolerância. |
| `symmath::reject` ([[noreturn]] void · 1 param) | `include/symmath/core/trap.hpp:26` | 1 | `/**` Reporta entrada inválida e encerra sem retornar. |
| `symmath::reject` ([[noreturn]] void · 1 param) | `include/symmath/core/trap.hpp:32` | 1 | `/**` Reporta entrada inválida e encerra sem retornar. |
| `symmath::reject_overflow` ([[noreturn]] void · 1 param) | `include/symmath/core/trap.hpp:39` | 1 | `/**` Reporta magnitude fora do intervalo e encerra sem retornar. |
| `symmath::relation_kind_of` (std::optional<RelationKind> · 1 param) | `include/symmath/core/expression.hpp:684` | 1 | `/**` Projeta um nó Logic::Relation na sua espécie. |
| `symmath::root_of` (Expression · 2 param) | `include/symmath/core/expression.hpp:1013` | 1 | `/**` Cria um nó RootOf para a k-ésima raiz de um polinômio. |
| `symmath::sec` (Expression · 1 param) | `include/symmath/core/expression.hpp:1411` | 1 | `/**` Constrói sec(x) como açúcar estrutural pow(cos(x), -1). |
| `symmath::sech` (Expression · 1 param) | `include/symmath/core/expression.hpp:1423` | 1 | `/**` Constrói sech(x) como açúcar estrutural pow(cosh(x), -1). |
| `symmath::serialize_expression` (std::string · 1 param) | `include/symmath/core/serialization.hpp:25` | 1 | `/**` Serializa uma expressão para o formato estrutural da biblioteca. |
| `symmath::series_term` (Expression · 4 param) | `include/symmath/core/expression.hpp:1124` | 2 | `/**` Cria um nó Calculus::Series não avaliado (4 args: expressão, variável, ponto, ordem). |
| `symmath::set_machine_precision` (void · 1 param) | `include/symmath/core/machine_precision.hpp:61` | 1 | `/**` Define a configuração global de precisão. |
| `symmath::si` (Expression · 1 param) | `include/symmath/core/expression.hpp:1334` | 1 | `/**` Constrói o nó Fn si sem avaliar. |
| `symmath::sign` (Expression · 1 param) | `include/symmath/core/expression.hpp:1404` | 1 | `/**` Constrói o nó Fn sign sem avaliar. |
| `symmath::simplify_conditions` (SimplifiedConditions · 1 param) | `include/symmath/core/assumptions.hpp:380` | 1 | `/**` Simplifica uma coleção de hipóteses de publicação preservando domínio. |
| `symmath::sin` (Expression · 1 param) | `include/symmath/core/expression.hpp:1286` | 1 | `/**` Constrói o nó Fn sin sem avaliar. |
| `symmath::sinh` (Expression · 1 param) | `include/symmath/core/expression.hpp:1354` | 1 | `/**` Constrói o nó Fn sinh sem avaliar. |
| `symmath::span` (Index · 2 param) | `include/symmath/core/index.hpp:79` | 3 | `/**` Cria um índice de intervalo inclusivo. |
| `symmath::sqrt` (Expression · 1 param) | `include/symmath/core/expression.hpp:1349` | 1 | `/**` Constrói sqrt(x) como pow(x, 1/2). |
| `symmath::structural_less` (bool · 2 param) | `include/symmath/core/equivalence.hpp:94` | 1 | `/**` Testa se left precede right na ordem estrutural total. |
| `symmath::structural_order` (int · 2 param) | `include/symmath/core/equivalence.hpp:86` | 1 | `/**` Compara duas árvores por ordem estrutural total determinística. |
| `symmath::symbol` (Expression · 1 param) | `include/symmath/core/expression.hpp:700` | 1 | `/**` Cria um nó Symbol a partir de texto. |
| `symmath::symbol` (Expression · 1 param) | `include/symmath/core/expression.hpp:705` | 1 | `/**` Cria um nó Symbol a partir de um token atômico. |
| `symmath::symbol_of` (Identifier · 1 param) | `include/symmath/core/symbol.hpp:27` | 1 | `/**` Retorna a identidade do símbolo. |
| `symmath::tan` (Expression · 1 param) | `include/symmath/core/expression.hpp:1296` | 1 | `/**` Constrói o nó Fn tan sem avaliar. |
| `symmath::tanh` (Expression · 1 param) | `include/symmath/core/expression.hpp:1364` | 1 | `/**` Constrói o nó Fn tanh sem avaliar. |
| `symmath::validate_formula` (ValidityResult · 2 param) | `include/symmath/core/logic.hpp:78` | 2 | `//` Valida uma fórmula proposicional por enumeração exaustiva de |
| `symmath::value_of` ([[nodiscard]] inline const T& · 1 param) | `include/symmath/core/error.hpp:90` | 5 | `/**` Extrai o valor de um Result de sucesso. |
| `symmath::with_penalty` (ComplexityFunction · 2 param) | `include/symmath/core/complexity.hpp:35` | 2 | `/**` Combina um critério base com uma penalidade aditiva. |

## Internal (534)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `Assumptions::Assumptions` (— · 1 param) | `src/core/assumptions.cpp:1125` | 1 | `//`  |
| `Assumptions::Assumptions` (— · 1 param) | `src/core/assumptions.cpp:1127` | 1 | ⚠️ **sem doc** |
| `Assumptions::has_complex` (bool · 1 param) | `src/core/assumptions.cpp:185` | 8 | `//` [C-F05] Reticulado sound: Integer ⇒ Real ⇒ Complex; Positive ⇒ Real; x<0 ⇒ Real. |
| `Assumptions::has_decreasing` (bool · 1 param) | `src/core/assumptions.cpp:164` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_equal` (bool · 2 param) | `src/core/assumptions.cpp:744` | 6 | ⚠️ **sem doc** |
| `Assumptions::has_even` (bool · 1 param) | `src/core/assumptions.cpp:142` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_function_of` (bool · 2 param) | `src/core/assumptions.cpp:172` | 9 | `//` [DIFF-OP] Canal de dependência DECLARADA ('y=function(x)' da ponte sessão→lib cai aqui via |
| `Assumptions::has_imaginary` (bool · 1 param) | `src/core/assumptions.cpp:194` | 10 | ⚠️ **sem doc** |
| `Assumptions::has_increasing` (bool · 1 param) | `src/core/assumptions.cpp:159` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_injective` (bool · 1 param) | `src/core/assumptions.cpp:154` | 4 | `//` [DEC-33 O1] Consultas no MESMO padrão de has_even/has_odd (matching por token fn_identity ou |
| `Assumptions::has_integer` (bool · 1 param) | `src/core/assumptions.cpp:61` | 5 | ⚠️ **sem doc** |
| `Assumptions::has_negative` (bool · 1 param) | `src/core/assumptions.cpp:80` | 15 | ⚠️ **sem doc** |
| `Assumptions::has_nonnegative` (bool · 1 param) | `src/core/assumptions.cpp:96` | 11 | ⚠️ **sem doc** |
| `Assumptions::has_nonzero` (bool · 1 param) | `src/core/assumptions.cpp:108` | 8 | ⚠️ **sem doc** |
| `Assumptions::has_odd` (bool · 1 param) | `src/core/assumptions.cpp:147` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_positive` (bool · 1 param) | `src/core/assumptions.cpp:70` | 9 | `//` COR-07: inferencia Sound e trivial embutida na consulta — greater(x, c) com c racional |
| `Assumptions::has_real` (bool · 1 param) | `src/core/assumptions.cpp:52` | 8 | ⚠️ **sem doc** |
| `Assumptions::implies_positive` (bool · 1 param) | `src/core/assumptions.cpp:206` | 1 | `//` Sem motor generalizado: apenas declaracao direta + a unica regra sound de COR-07. |
| `Assumptions::with` (Assumptions · 1 param) | `src/core/assumptions.cpp:46` | 5 | ⚠️ **sem doc** |
| `Expression::Expression` (— · 1 param) | `src/core/expression.cpp:738` | 1 | `//` [ROM-01 C] Construtor NodePtr fora de linha. |
| `Expression::Expression` (— · 1 param) | `src/core/expression.cpp:739` | 1 | ⚠️ **sem doc** |
| `Expression::Expression` (— · 1 param) | `src/core/expression.cpp:740` | 1 | ⚠️ **sem doc** |
| `Expression::args` (std::vector<Expression> · 0 param) | `src/core/expression.cpp:722` | 8 | ⚠️ **sem doc** |
| `Expression::fn_kind` (FnKind · 0 param) | `src/core/expression.cpp:691` | 4 | ⚠️ **sem doc** |
| `Expression::rational_value` (Rational · 0 param) | `src/core/expression.cpp:681` | 4 | `//` Acessores defensivos delegam aos try_* (portão por tipo único): Rational{} / Identifier{} / |
| `Expression::symbol_identity` (Identifier · 0 param) | `src/core/expression.cpp:686` | 4 | ⚠️ **sem doc** |
| `Expression::try_fn_kind` (std::optional<FnKind> · 0 param) | `src/core/expression.cpp:708` | 4 | ⚠️ **sem doc** |
| `Expression::try_numeric_payload` (std::optional<double> · 0 param) | `src/core/expression.cpp:715` | 6 | `//` [B2] Mesma disciplina dos tres irmaos defensivos: presenca == "o no é desse tipo". |
| `Expression::try_rational` (std::optional<Rational> · 0 param) | `src/core/expression.cpp:696` | 4 | ⚠️ **sem doc** |
| `Expression::try_symbol_identity` (std::optional<Identifier> · 0 param) | `src/core/expression.cpp:701` | 6 | ⚠️ **sem doc** |
| `Expression::~Expression` (— · 0 param) | `src/core/expression.cpp:736` | 1 | `//` [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho. |
| `GaussianValue::GaussianValue` (— · 1 param) | `src/core/gaussian_value.cpp:11` | 1 | ⚠️ **sem doc** |
| `GaussianValue::GaussianValue` (— · 1 param) | `src/core/gaussian_value.cpp:12` | 1 | ⚠️ **sem doc** |
| `GaussianValue::~GaussianValue` (— · 0 param) | `src/core/gaussian_value.cpp:10` | 1 | ⚠️ **sem doc** |
| `Head::functional` (Head · 1 param) | `src/core/head.cpp:23` | 6 | ⚠️ **sem doc** |
| `Head::functional_term` (Expression · 0 param) | `src/core/head.cpp:38` | 3 | ⚠️ **sem doc** |
| `Head::structural` (Head · 1 param) | `src/core/head.cpp:9` | 6 | ⚠️ **sem doc** |
| `Head::structural_type` (NodeIdentity · 0 param) | `src/core/head.cpp:30` | 3 | ⚠️ **sem doc** |
| `Head::symbolic` (Head · 1 param) | `src/core/head.cpp:16` | 6 | ⚠️ **sem doc** |
| `Head::symbolic_name` (Identifier · 0 param) | `src/core/head.cpp:34` | 3 | ⚠️ **sem doc** |
| `Identifier::Identifier` (— · 2 param) | `src/core/identifier.cpp:10` | 14 | ⚠️ **sem doc** |
| `Identifier::data` (const char* · 0 param) | `src/core/identifier.cpp:40` | 1 | ⚠️ **sem doc** |
| `Identifier::empty` (bool · 0 param) | `src/core/identifier.cpp:30` | 1 | ⚠️ **sem doc** |
| `Identifier::generated` (bool · 0 param) | `src/core/identifier.cpp:34` | 1 | ⚠️ **sem doc** |
| `Identifier::length` (std::uint16_t · 0 param) | `src/core/identifier.cpp:36` | 1 | ⚠️ **sem doc** |
| `Identifier::origin` (Identifier::Origin · 0 param) | `src/core/identifier.cpp:32` | 1 | ⚠️ **sem doc** |
| `Identifier::text` (std::string_view · 0 param) | `src/core/identifier.cpp:38` | 1 | ⚠️ **sem doc** |
| `IdentifierGenerator::advance` (IdentifierGenerator · 0 param) | `src/core/identifier_generator.cpp:31` | 3 | ⚠️ **sem doc** |
| `IdentifierGenerator::generate` (Identifier · 0 param) | `src/core/identifier_generator.cpp:13` | 17 | ⚠️ **sem doc** |
| `Integer::Integer` (— · 1 param) | `src/core/integer.cpp:299` | 1 | ⚠️ **sem doc** |
| `Integer::Integer` (— · 1 param) | `src/core/integer.cpp:300` | 1 | ⚠️ **sem doc** |
| `Integer::Integer` (— · 1 param) | `src/core/integer.cpp:304` | 12 | ⚠️ **sem doc** |
| `Integer::Integer` (— · 2 param) | `src/core/integer.cpp:317` | 4 | ⚠️ **sem doc** |
| `Integer::bit_length` (int · 0 param) | `src/core/integer.cpp:346` | 10 | ⚠️ **sem doc** |
| `Integer::compare` (int · 1 param) | `src/core/integer.cpp:382` | 6 | ⚠️ **sem doc** |
| `Integer::divmod` (IntegerDivision · 1 param) | `src/core/integer.cpp:508` | 121 | ⚠️ **sem doc** |
| `Integer::fits_long_long` (bool · 0 param) | `src/core/integer.cpp:357` | 11 | ⚠️ **sem doc** |
| `Integer::from_decimal` (Integer · 1 param) | `src/core/integer.cpp:322` | 21 | ⚠️ **sem doc** |
| `Integer::is_negative` (bool · 0 param) | `src/core/integer.cpp:755` | 1 | ⚠️ **sem doc** |
| `Integer::is_zero` (bool · 0 param) | `src/core/integer.cpp:753` | 1 | ⚠️ **sem doc** |
| `Integer::limbs` (std::size_t · 0 param) | `src/core/integer.cpp:757` | 1 | ⚠️ **sem doc** |
| `Integer::pow` (Integer · 1 param) | `src/core/integer.cpp:634` | 11 | ⚠️ **sem doc** |
| `Integer::sign` (int · 0 param) | `src/core/integer.cpp:344` | 1 | ⚠️ **sem doc** |
| `Integer::to_decimal` (std::string · 0 param) | `src/core/integer.cpp:655` | 53 | ⚠️ **sem doc** |
| `Integer::to_long_long` (long long · 0 param) | `src/core/integer.cpp:369` | 12 | ⚠️ **sem doc** |
| `Integer::~Integer` (— · 0 param) | `src/core/integer.cpp:298` | 1 | `//` [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho. |
| `Limbs::Limbs` (— · 2 param) | `src/core/integer.cpp:18` | 1 | `//` Contratos idênticos ao vector anterior: at() LANÇA std::out_of_range fora do bound; resize só |
| `Limbs::Limbs` (— · 1 param) | `src/core/integer.cpp:48` | 19 | ⚠️ **sem doc** |
| `Limbs::Limbs` (— · 1 param) | `src/core/integer.cpp:68` | 12 | ⚠️ **sem doc** |
| `Limbs::at` (std::uint32_t& · 1 param) | `src/core/integer.cpp:141` | 6 | ⚠️ **sem doc** |
| `Limbs::at` (const std::uint32_t& · 1 param) | `src/core/integer.cpp:148` | 4 | ⚠️ **sem doc** |
| `Limbs::back` (std::uint32_t · 0 param) | `src/core/integer.cpp:153` | 1 | ⚠️ **sem doc** |
| `Limbs::begin` (const std::uint32_t* · 0 param) | `src/core/integer.cpp:741` | 1 | ⚠️ **sem doc** |
| `Limbs::begin` (std::uint32_t* · 0 param) | `src/core/integer.cpp:743` | 1 | ⚠️ **sem doc** |
| `Limbs::clear_sign` (void · 0 param) | `src/core/integer.cpp:739` | 1 | ⚠️ **sem doc** |
| `Limbs::data` (std::uint32_t* · 0 param) | `src/core/integer.cpp:749` | 1 | ⚠️ **sem doc** |
| `Limbs::data` (const std::uint32_t* · 0 param) | `src/core/integer.cpp:751` | 1 | ⚠️ **sem doc** |
| `Limbs::discard_heap` (void · 0 param) | `src/core/integer.cpp:22` | 5 | ⚠️ **sem doc** |
| `Limbs::empty` (bool · 0 param) | `src/core/integer.cpp:727` | 1 | ⚠️ **sem doc** |
| `Limbs::end` (const std::uint32_t* · 0 param) | `src/core/integer.cpp:745` | 1 | ⚠️ **sem doc** |
| `Limbs::end` (std::uint32_t* · 0 param) | `src/core/integer.cpp:747` | 1 | ⚠️ **sem doc** |
| `Limbs::grow_to` (void · 1 param) | `src/core/integer.cpp:28` | 19 | ⚠️ **sem doc** |
| `Limbs::pop_back` (void · 0 param) | `src/core/integer.cpp:155` | 4 | ⚠️ **sem doc** |
| `Limbs::push_back` (void · 1 param) | `src/core/integer.cpp:160` | 5 | ⚠️ **sem doc** |
| `Limbs::resize` (void · 2 param) | `src/core/integer.cpp:166` | 6 | ⚠️ **sem doc** |
| `Limbs::set_negative` (void · 1 param) | `src/core/integer.cpp:737` | 1 | ⚠️ **sem doc** |
| `Limbs::size` (std::size_t · 0 param) | `src/core/integer.cpp:729` | 1 | ⚠️ **sem doc** |
| `Limbs::~Limbs` (— · 0 param) | `src/core/integer.cpp:20` | 1 | ⚠️ **sem doc** |
| `Node::Node` (— · 1 param) | `src/core/expression.cpp:471` | 3 | ⚠️ **sem doc** |
| `Node::Node` (— · 1 param) | `src/core/expression.cpp:475` | 88 | ⚠️ **sem doc** |
| `Node::Node` (— · 1 param) | `src/core/expression.cpp:564` | 88 | ⚠️ **sem doc** |
| `Node::boolean_value_ref` (bool& · 0 param) | `src/core/expression.cpp:462` | 4 | ⚠️ **sem doc** |
| `Node::boolean_value_ref` (bool · 0 param) | `src/core/expression.cpp:466` | 4 | ⚠️ **sem doc** |
| `Node::extended_ref` (ExtendedKind& · 0 param) | `src/core/expression.cpp:444` | 4 | ⚠️ **sem doc** |
| `Node::extended_ref` (ExtendedKind · 0 param) | `src/core/expression.cpp:448` | 4 | ⚠️ **sem doc** |
| `Node::fn_payload_ref` (const FnPayload& · 0 param) | `src/core/expression.cpp:436` | 4 | ⚠️ **sem doc** |
| `Node::fn_payload_ref` (FnPayload& · 0 param) | `src/core/expression.cpp:440` | 4 | ⚠️ **sem doc** |
| `Node::numeric_value_ref` (const NumericValue& · 0 param) | `src/core/expression.cpp:416` | 5 | ⚠️ **sem doc** |
| `Node::numeric_value_ref` (NumericValue& · 0 param) | `src/core/expression.cpp:421` | 5 | ⚠️ **sem doc** |
| `Node::relation_ref` (RelationKind& · 0 param) | `src/core/expression.cpp:452` | 5 | ⚠️ **sem doc** |
| `Node::relation_ref` (RelationKind · 0 param) | `src/core/expression.cpp:457` | 5 | ⚠️ **sem doc** |
| `Node::symbol_id_ref` (const Identifier& · 0 param) | `src/core/expression.cpp:426` | 5 | ⚠️ **sem doc** |
| `Node::symbol_id_ref` (Identifier& · 0 param) | `src/core/expression.cpp:431` | 5 | ⚠️ **sem doc** |
| `Node::~Node` (— · 0 param) | `src/core/expression.cpp:653` | 23 | ⚠️ **sem doc** |
| `Numeric::to_string` (std::string · 1 param) | `src/core/numeric_value.cpp:11` | 5 | ⚠️ **sem doc** |
| `NumericValue::NumericValue` (— · 1 param) | `src/core/numeric_core.cpp:42` | 1 | `//` [C++23] Armazenamento por std::variant<Rational,double>: os construtores IMPLÍCITOS cobrem as |
| `NumericValue::NumericValue` (— · 1 param) | `src/core/numeric_core.cpp:44` | 1 | ⚠️ **sem doc** |
| `NumericValue::NumericValue` (— · 1 param) | `src/core/numeric_core.cpp:46` | 1 | ⚠️ **sem doc** |
| `NumericValue::NumericValue` (— · 1 param) | `src/core/numeric_core.cpp:48` | 1 | ⚠️ **sem doc** |
| `NumericValue::integer` (NumericValue · 1 param) | `src/core/numeric_core.cpp:50` | 1 | ⚠️ **sem doc** |
| `NumericValue::kind` (NumericKind · 0 param) | `src/core/numeric_core.cpp:69` | 1 | ⚠️ **sem doc** |
| `NumericValue::machine` (NumericValue · 1 param) | `src/core/numeric_core.cpp:54` | 1 | ⚠️ **sem doc** |
| `NumericValue::rational` (NumericValue · 1 param) | `src/core/numeric_core.cpp:52` | 1 | ⚠️ **sem doc** |
| `NumericValue::to_double` (std::optional<double> · 0 param) | `src/core/numeric_core.cpp:81` | 4 | `//` Rational→double: dono ÚNICO é num_detail::rational_to_double (num_detail.cpp) — |
| `NumericValue::to_rational` (std::optional<Rational> · 0 param) | `src/core/numeric_core.cpp:71` | 5 | ⚠️ **sem doc** |
| `Rational::Rational` (— · 1 param) | `src/core/rational_value.cpp:14` | 1 | ⚠️ **sem doc** |
| `Rational::Rational` (— · 1 param) | `src/core/rational_value.cpp:15` | 1 | ⚠️ **sem doc** |
| `Rational::Rational` (— · 2 param) | `src/core/rational_value.cpp:43` | 17 | ⚠️ **sem doc** |
| `Rational::denominator` (const Integer& · 0 param) | `src/core/rational_value.cpp:115` | 1 | ⚠️ **sem doc** |
| `Rational::is_integer` (bool · 0 param) | `src/core/rational_value.cpp:28` | 1 | ⚠️ **sem doc** |
| `Rational::is_negative` (bool · 0 param) | `src/core/rational_value.cpp:27` | 1 | ⚠️ **sem doc** |
| `Rational::is_one` (bool · 0 param) | `src/core/rational_value.cpp:24` | 3 | ⚠️ **sem doc** |
| `Rational::is_zero` (bool · 0 param) | `src/core/rational_value.cpp:23` | 1 | ⚠️ **sem doc** |
| `Rational::numerator` (const Integer& · 0 param) | `src/core/rational_value.cpp:113` | 1 | ⚠️ **sem doc** |
| `Rational::sign` (int · 0 param) | `src/core/rational_value.cpp:29` | 1 | ⚠️ **sem doc** |
| `Rational::~Rational` (— · 0 param) | `src/core/rational_value.cpp:13` | 1 | `//` [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho. |
| `RationalInterval::add` (RationalInterval · 1 param) | `src/core/interval.cpp:49` | 8 | ⚠️ **sem doc** |
| `RationalInterval::build` (std::optional<RationalInterval> · 2 param) | `src/core/interval.cpp:39` | 7 | ⚠️ **sem doc** |
| `RationalInterval::contains` (bool · 1 param) | `src/core/interval.cpp:150` | 3 | ⚠️ **sem doc** |
| `RationalInterval::disjoint` (bool · 1 param) | `src/core/interval.cpp:135` | 4 | ⚠️ **sem doc** |
| `RationalInterval::div` (std::optional<RationalInterval> · 1 param) | `src/core/interval.cpp:113` | 11 | ⚠️ **sem doc** |
| `RationalInterval::intersection` (std::optional<RationalInterval> · 1 param) | `src/core/interval.cpp:142` | 7 | ⚠️ **sem doc** |
| `RationalInterval::mul` (RationalInterval · 1 param) | `src/core/interval.cpp:69` | 15 | ⚠️ **sem doc** |
| `RationalInterval::neg` (RationalInterval · 0 param) | `src/core/interval.cpp:58` | 6 | ⚠️ **sem doc** |
| `RationalInterval::overlaps` (bool · 1 param) | `src/core/interval.cpp:140` | 1 | ⚠️ **sem doc** |
| `RationalInterval::pow` (std::optional<RationalInterval> · 1 param) | `src/core/interval.cpp:98` | 14 | ⚠️ **sem doc** |
| `RationalInterval::scale` (RationalInterval · 1 param) | `src/core/interval.cpp:85` | 6 | ⚠️ **sem doc** |
| `RationalInterval::sqrt` (std::optional<RationalInterval> · 0 param) | `src/core/interval.cpp:125` | 9 | ⚠️ **sem doc** |
| `RationalInterval::sub` (RationalInterval · 1 param) | `src/core/interval.cpp:65` | 3 | ⚠️ **sem doc** |
| `SymbolAttributes::has` (bool · 1 param) | `src/core/attributes.cpp:24` | 3 | ⚠️ **sem doc** |
| `SymbolAttributes::with` (SymbolAttributes · 1 param) | `src/core/attributes.cpp:28` | 6 | ⚠️ **sem doc** |
| `SymbolAttributes::without` (SymbolAttributes · 1 param) | `src/core/attributes.cpp:35` | 7 | ⚠️ **sem doc** |
| `std::denominator` ((std::hash<symmath::Integer>{}(value. · 0 param) | `src/core/rational_value.cpp:127` | 1 | ⚠️ **sem doc** |
| `std::origin` (static_cast<std::size_t>(static_cast<int>(id. · 0 param) | `src/core/identifier.cpp:60` | 1 | ⚠️ **sem doc** |
| `symmath::DescriptorStore::DescriptorStore` (— · 0 param) | `src/core/node/node_descriptor.cpp:24` | 14 | ⚠️ **sem doc** |
| `symmath::Parser::consume` (bool · 1 param) | `src/core/serialization.cpp:185` | 8 | ⚠️ **sem doc** |
| `symmath::Parser::read_token` (std::string_view · 0 param) | `src/core/serialization.cpp:193` | 8 | ⚠️ **sem doc** |
| `symmath::Parser::skip_ws` (void · 0 param) | `src/core/serialization.cpp:182` | 3 | ⚠️ **sem doc** |
| `symmath::abstract_function` (Expression · 1 param) | `src/core/nodes.cpp:167` | 1 | `//` Fábrica aditiva da Fase 1 "funções abstratas": o assento é o MESMO nó Fn + fn_identity, |
| `symmath::add` (Expression · 1 param) | `src/core/expression.cpp:959` | 3 | ↪ doc na declaração (header) |
| `symmath::add_magnitude` (Limbs · 2 param) | `src/core/integer.cpp:208` | 12 | `/**` Soma duas magnitudes sem sinal. |
| `symmath::affine_add_root` (std::optional<std::pair<Expression, Rational>> · 1 param) | `src/core/format.cpp:708` | 49 | `/**` Extrai símbolo e raiz de um Add afim a*s + b. |
| `symmath::algebraic_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:41` | 19 | ⚠️ **sem doc** |
| `symmath::all_node_descriptors` (std::vector<const NodeDescriptor*> · 0 param) | `src/core/node/node_descriptor.cpp:54` | 6 | ↪ doc na declaração (header) |
| `symmath::alpha_equivalent` (bool · 2 param) | `src/core/equivalence.cpp:904` | 3 | ↪ doc na declaração (header) |
| `symmath::alpha_impl` (bool · 3 param) | `src/core/equivalence.cpp:738` | 164 | ⚠️ **sem doc** |
| `symmath::angle_residue_mod2` (Rational · 1 param) | `src/core/equivalence.cpp:64` | 7 | `/**` Reduz um coeficiente racional módulo 2 por aritmética exata. |
| `symmath::append` (void · 3 param) | `src/core/failure_matrix.cpp:23` | 8 | `/**` Anexa texto a um cursor sem ultrapassar o fim do buffer. |
| `symmath::append_node` (void · 2 param) | `src/core/serialization.cpp:164` | 14 | ⚠️ **sem doc** |
| `symmath::append_payload` (void · 2 param) | `src/core/serialization.cpp:47` | 116 | ⚠️ **sem doc** |
| `symmath::apply_function` (Expression · 2 param) | `src/core/expression.cpp:946` | 7 | ↪ doc na declaração (header) |
| `symmath::apply_to_args` (Expression · 2 param) | `src/core/nodes.cpp:198` | 5 | ↪ doc na declaração (header) |
| `symmath::approximate` (Expression · 1 param) | `src/core/expression.cpp:852` | 7 | ↪ doc na declaração (header) |
| `symmath::assumptions` (Assumptions · 1 param) | `src/core/assumptions.cpp:911` | 1 | ↪ doc na declaração (header) |
| `symmath::atomic_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:29` | 11 | ⚠️ **sem doc** |
| `symmath::attribute_name` (const char* · 1 param) | `src/core/attributes.cpp:8` | 15 | ↪ doc na declaração (header) |
| `symmath::attributes` (SymbolAttributes · 1 param) | `src/core/attributes.cpp:43` | 3 | ↪ doc na declaração (header) |
| `symmath::attributes_` (: · 1 param) | `src/core/attributes.cpp:49` | 1 | ⚠️ **sem doc** |
| `symmath::attributes_` (: · 1 param) | `src/core/attributes.cpp:52` | 1 | ⚠️ **sem doc** |
| `symmath::base_` (: · 1 param) | `src/core/identifier_generator.cpp:11` | 1 | `//` Cópia direta: Identifier é trivialmente copiável, então std::move aqui seria teatro. |
| `symmath::bessel_j` (Expression · 2 param) | `src/core/expression.cpp:1016` | 3 | ↪ doc na declaração (header) |
| `symmath::bessel_y` (Expression · 2 param) | `src/core/expression.cpp:1020` | 3 | ↪ doc na declaração (header) |
| `symmath::beta` (Expression · 2 param) | `src/core/expression.cpp:1014` | 1 | ↪ doc na declaração (header) |
| `symmath::bool_value_of` (bool · 1 param) | `src/core/nodes.cpp:293` | 3 | ↪ doc na declaração (header) |
| `symmath::boolean_literal` (Expression · 1 param) | `src/core/nodes.cpp:283` | 5 | ↪ doc na declaração (header) |
| `symmath::build_add` (Expression · 1 param) | `src/core/expression.cpp:768` | 3 | `/**` Constrói um nó Add a partir de um vetor de termos. |
| `symmath::build_mul` (Expression · 1 param) | `src/core/expression.cpp:777` | 3 | `/**` Constrói um nó Mul a partir de um vetor de fatores. |
| `symmath::build_nary` (Expression · 5 param) | `src/core/expression.cpp:755` | 7 | `/**` Constrói um nó n-ário a partir de operandos, sem reter ponteiros do chamador. |
| `symmath::calculus_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:104` | 18 | ⚠️ **sem doc** |
| `symmath::catalog_fn_names` (std::vector<std::string_view> · 0 param) | `src/core/expression.cpp:178` | 8 | ↪ doc na declaração (header) |
| `symmath::collect_logic_atoms` (bool · 2 param) | `src/core/nodes.cpp:307` | 28 | `//` Coleta os átomos Relation distintos em ordem de primeira aparição. |
| `symmath::collect_nonzero_roots` (std::optional<std::pair<Expression, std::vector<Rational>>> · 2 param) | `src/core/format.cpp:766` | 113 | `/**` Coleta raízes não nulas de um sujeito afim no mesmo símbolo, fatorando quando permitido. |
| `symmath::compare_double` (int · 2 param) | `src/core/equivalence.cpp:315` | 17 | `/**` Compara doubles de forma total, com NaN depois dos finitos. |
| `symmath::compare_identifier` (int · 2 param) | `src/core/equivalence.cpp:339` | 9 | `/**` Compara identificadores por texto e, em empate, por procedência. |
| `symmath::compare_magnitude` (int · 2 param) | `src/core/integer.cpp:194` | 7 | `/**` Compara duas magnitudes sem sinal. |
| `symmath::compare_padded` (int · 4 param) | `src/core/integer.cpp:420` | 10 | `/**` Compara dois arranjos de palavras com zeros implícitos além do fim. |
| `symmath::compare_payload` (int · 2 param) | `src/core/equivalence.cpp:355` | 105 | `/**` Compara o payload discriminante de dois nós do mesmo tipo. |
| `symmath::compare_rational` (int · 2 param) | `src/core/equivalence.cpp:30` | 5 | `/**` Compara dois racionais exatamente. |
| `symmath::compare_values` (OrderResult · 2 param) | `src/core/equivalence.cpp:277` | 19 | ↪ doc na declaração (header) |
| `symmath::complex_imaginary_part` (std::optional<Expression> · 1 param) | `src/core/expression.cpp:884` | 4 | ↪ doc na declaração (header) |
| `symmath::complex_infinity` (Expression · 0 param) | `src/core/nodes.cpp:105` | 1 | ↪ doc na declaração (header) |
| `symmath::complex_number` (Expression · 2 param) | `src/core/expression.cpp:869` | 5 | ↪ doc na declaração (header) |
| `symmath::complex_real_part` (std::optional<Expression> · 1 param) | `src/core/expression.cpp:879` | 4 | ↪ doc na declaração (header) |
| `symmath::cond_and` (Expression · 1 param) | `src/core/nodes.cpp:254` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_equal` (Expression · 2 param) | `src/core/nodes.cpp:229` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_geq` (Expression · 2 param) | `src/core/nodes.cpp:246` | 3 | `//` [DESIG-FASE1/spec §1] Relacionais NÃO-ESTRITOS: '>=' e '<=' como portadores em AST. |
| `symmath::cond_greater` (Expression · 2 param) | `src/core/nodes.cpp:241` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_implies` (Expression · 2 param) | `src/core/nodes.cpp:297` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_leq` (Expression · 2 param) | `src/core/nodes.cpp:250` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_less` (Expression · 2 param) | `src/core/nodes.cpp:237` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_not` (Expression · 1 param) | `src/core/nodes.cpp:262` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_not_equal` (Expression · 2 param) | `src/core/nodes.cpp:233` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_or` (Expression · 1 param) | `src/core/nodes.cpp:258` | 3 | ↪ doc na declaração (header) |
| `symmath::condition_policy_name` (const char* · 1 param) | `src/core/assumptions.cpp:913` | 9 | ↪ doc na declaração (header) |
| `symmath::conjunction` (Assumptions · 2 param) | `src/core/assumptions.cpp:751` | 5 | ↪ doc na declaração (header) |
| `symmath::constant` (Expression · 1 param) | `src/core/expression.cpp:846` | 5 | ↪ doc na declaração (header) |
| `symmath::contains_zero_pow_zero` (bool · 1 param) | `src/core/equivalence.cpp:239` | 10 | ⚠️ **sem doc** |
| `symmath::copy_if_fits` (std::size_t · 3 param) | `src/core/format.cpp:917` | 8 | `/**` Copia texto para um buffer somente quando cabe inteiro, com terminador. |
| `symmath::coth` (Expression · 1 param) | `src/core/expression.cpp:1033` | 3 | ↪ doc na declaração (header) |
| `symmath::count_nodes` (std::size_t · 1 param) | `src/core/expression.cpp:1160` | 6 | ↪ doc na declaração (header) |
| `symmath::csc` (Expression · 1 param) | `src/core/expression.cpp:1030` | 1 | ↪ doc na declaração (header) |
| `symmath::csch` (Expression · 1 param) | `src/core/expression.cpp:1032` | 1 | ↪ doc na declaração (header) |
| `symmath::custom_function` (Expression · 2 param) | `src/core/nodes.cpp:151` | 7 | `//` Portão de '#' (F11): quem chega aqui já passou pela validação do Identifier — texto User |
| `symmath::custom_function_name` (Identifier · 1 param) | `src/core/nodes.cpp:169` | 4 | ↪ doc na declaração (header) |
| `symmath::decreasing_on` (Result<Assumption> · 3 param) | `src/core/assumptions.cpp:849` | 3 | ↪ doc na declaração (header) |
| `symmath::derivative_term` (Expression · 2 param) | `src/core/nodes.cpp:73` | 15 | ↪ doc na declaração (header) |
| `symmath::derive_decimal_digits` (std::size_t · 1 param) | `src/core/machine_precision.cpp:44` | 4 | `/**` Deriva os dígitos decimais distinguíveis a partir da mantissa. |
| `symmath::derived_kind` (NumericKind · 1 param) | `src/core/numeric_core.cpp:62` | 5 | `/**` Deriva a espécie a partir do armazenamento variant. |
| `symmath::describe` (const NodeDescriptor* · 1 param) | `src/core/node/node_descriptor.cpp:47` | 6 | ↪ doc na declaração (header) |
| `symmath::deserialize_expression` (std::optional<Expression> · 1 param) | `src/core/serialization.cpp:477` | 8 | ↪ doc na declaração (header) |
| `symmath::dump` (void · 2 param) | `src/core/format.cpp:35` | 1 | ⚠️ **sem doc** |
| `symmath::dump` (void · 2 param) | `src/core/format.cpp:344` | 221 | `/**` Imprime uma expressão como dump prefixado estável. |
| `symmath::dump_arguments` (void · 2 param) | `src/core/format.cpp:34` | 1 | ⚠️ **sem doc** |
| `symmath::dump_arguments` (void · 2 param) | `src/core/format.cpp:571` | 7 | `/**` Imprime somente os operandos e o fechamento, assumindo rótulo já escrito. |
| `symmath::dump_assumption_args` (void · 2 param) | `src/core/format.cpp:633` | 34 | `/**` Imprime os argumentos de uma hipótese conforme sua espécie. |
| `symmath::dump_complex_node` (void · 2 param) | `src/core/format.cpp:155` | 182 | `/**` Imprime um nó Complex em notação matemática legível. |
| `symmath::dump_name` (void · 2 param) | `src/core/format.cpp:70` | 26 | ⚠️ **sem doc** |
| `symmath::dump_parenthesized_mul` (void · 2 param) | `src/core/format.cpp:139` | 9 | `/**` Imprime um Mul parentizado para leitura textual. |
| `symmath::dump_scoped_fn_predicate` (void · 2 param) | `src/core/format.cpp:618` | 9 | `/**` Imprime o sujeito e o escopo de um predicado de função. |
| `symmath::dump_two_operand_call` (void · 2 param) | `src/core/format.cpp:111` | 15 | `/**` Imprime chamadas de dois operandos como rótulo(a, b). |
| `symmath::equal` (Assumption · 2 param) | `src/core/assumptions.cpp:903` | 7 | ↪ doc na declaração (header) |
| `symmath::equivalent` (bool · 2 param) | `src/core/equivalence.cpp:229` | 3 | ↪ doc na declaração (header) |
| `symmath::equivalent` (bool · 3 param) | `src/core/equivalence.cpp:233` | 3 | ↪ doc na declaração (header) |
| `symmath::equivalent` (bool · 3 param) | `src/core/equivalence.cpp:251` | 25 | ↪ doc na declaração (header) |
| `symmath::estimate_footprint` (std::size_t · 1 param) | `src/core/complexity.cpp:74` | 98 | ↪ doc na declaração (header) |
| `symmath::eval_logic_formula` (bool · 3 param) | `src/core/nodes.cpp:336` | 23 | ⚠️ **sem doc** |
| `symmath::evaluate_cost` (long long · 2 param) | `src/core/complexity.cpp:34` | 3 | ↪ doc na declaração (header) |
| `symmath::evaluation_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:76` | 13 | ⚠️ **sem doc** |
| `symmath::even` (Result<Assumption> · 1 param) | `src/core/assumptions.cpp:798` | 1 | ↪ doc na declaração (header) |
| `symmath::exact_sqrt_refusal_name` (const char* · 1 param) | `src/core/rational_value.cpp:70` | 8 | `//` [L-EXACT-SQRT] Face pública: delega à implementação única interna. A classificação |
| `symmath::exact_sqrt_report` (ExactSqrtResult · 1 param) | `src/core/rational_value.cpp:79` | 15 | ↪ doc na declaração (header) |
| `symmath::exact_sqrt_report` (ExactSqrtResult · 1 param) | `src/core/rational_value.cpp:95` | 1 | ↪ doc na declaração (header) |
| `symmath::expand_item` (ItemRewrite · 1 param) | `src/core/assumptions.cpp:960` | 81 | `//` Reescreve UM item; recursão apenas sobre sujeitos estritamente menores |
| `symmath::expr_equal` (bool · 2 param) | `src/core/expression.cpp:1056` | 103 | ↪ doc na declaração (header) |
| `symmath::expression_from_numeric` (std::optional<Expression> · 1 param) | `src/core/numeric_core.cpp:294` | 13 | ↪ doc na declaração (header) |
| `symmath::expression_hash` (std::size_t · 1 param) | `src/core/equivalence.cpp:626` | 1 | ↪ doc na declaração (header) |
| `symmath::expression_head` (NodeIdentity · 1 param) | `src/core/expression.cpp:954` | 4 | ↪ doc na declaração (header) |
| `symmath::extended_kind_name` (const char* · 1 param) | `src/core/expression.cpp:129` | 9 | ↪ doc na declaração (header) |
| `symmath::extended_kind_of` (ExtendedKind · 1 param) | `src/core/nodes.cpp:112` | 4 | ↪ doc na declaração (header) |
| `symmath::failure_family_name` (const char* · 1 param) | `src/core/failure_matrix.cpp:54` | 5 | ↪ doc na declaração (header) |
| `symmath::failure_kind_name` (const char* · 1 param) | `src/core/failure.cpp:6` | 9 | ↪ doc na declaração (header) |
| `symmath::failure_matrix_as_text` (std::string · 0 param) | `src/core/failure_matrix.cpp:67` | 8 | ↪ doc na declaração (header) |
| `symmath::failure_matrix_lookup` (const FailureMatrixEntry* · 1 param) | `src/core/failure_matrix.cpp:60` | 6 | ↪ doc na declaração (header) |
| `symmath::family_is_valid` (bool · 1 param) | `src/core/node/node_identity.cpp:36` | 4 | ⚠️ **sem doc** |
| `symmath::family_of` (NodeFamily · 1 param) | `src/core/node/node_identity.cpp:51` | 3 | ↪ doc na declaração (header) |
| `symmath::family_subtype_count` (std::size_t · 1 param) | `src/core/node/node_identity.cpp:14` | 16 | ⚠️ **sem doc** |
| `symmath::flat_mul_factors` (void · 2 param) | `src/core/format.cpp:693` | 7 | `/**` Achatta fatores de um Mul em um vetor de saída. |
| `symmath::fn_kind_from_index` (std::optional<FnKind> · 1 param) | `src/core/serialization.cpp:35` | 11 | ⚠️ **sem doc** |
| `symmath::fn_kind_index` (std::size_t · 1 param) | `src/core/serialization.cpp:21` | 13 | ⚠️ **sem doc** |
| `symmath::fn_kind_name` (std::string_view · 1 param) | `src/core/expression.cpp:139` | 38 | ↪ doc na declaração (header) |
| `symmath::fn_kind_of` (FnKind · 1 param) | `src/core/expression.cpp:187` | 13 | ↪ doc na declaração (header) |
| `symmath::fname` (Assumption · 1 param) | `src/core/assumptions.cpp:762` | 6 | ⚠️ **sem doc** |
| `symmath::fname` (Expression · 1 param) | `src/core/expression.cpp:989` | 1 | ⚠️ **sem doc** |
| `symmath::fold_principal_powers` (Expression · 1 param) | `src/core/equivalence.cpp:106` | 89 | `/**` Dobra potências literais exatas e exp(I·c·π) na grade múltipla de π/2. |
| `symmath::format` (std::string · 1 param) | `src/core/format.cpp:670` | 5 | ↪ doc na declaração (header) |
| `symmath::format` (std::string · 1 param) | `src/core/format.cpp:936` | 9 | ↪ doc na declaração (header) |
| `symmath::format` (std::string · 1 param) | `src/core/format.cpp:946` | 30 | ↪ doc na declaração (header) |
| `symmath::format_into` (std::size_t · 3 param) | `src/core/format.cpp:928` | 7 | ↪ doc na declaração (header) |
| `symmath::format_into` (std::size_t · 3 param) | `src/core/format.cpp:977` | 4 | ↪ doc na declaração (header) |
| `symmath::free_symbols_of` (std::vector<Identifier> · 1 param) | `src/core/free_symbols.cpp:10` | 3 | `//` mentions_symbol/has_free_symbol já são definidos em src/internal/ast_args.cpp |
| `symmath::from_pair` (GaussianValue · 1 param) | `src/core/gaussian_value.cpp:41` | 3 | `/**` Constrói um GaussianValue a partir de um par interno. |
| `symmath::function_of` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:856` | 11 | `//` [DIFF-OP] Fábrica da dependência declarada: escopo OBRIGATÓRIO validado na fábrica (mesma |
| `symmath::function_token_of` (Identifier · 1 param) | `src/core/assumptions.cpp:123` | 4 | `/**` Retorna o token de identidade de uma função custom, ou Identifier() vazio. |
| `symmath::functional_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:61` | 14 | ⚠️ **sem doc** |
| `symmath::gaussian_add` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:52` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_collapsed_rational` (std::optional<Rational> · 1 param) | `src/core/gaussian_value.cpp:87` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_div` (std::optional<GaussianValue> · 2 param) | `src/core/gaussian_value.cpp:64` | 6 | ↪ doc na declaração (header) |
| `symmath::gaussian_mul` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:60` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_neg` (GaussianValue · 1 param) | `src/core/gaussian_value.cpp:48` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_pow` (std::optional<GaussianValue> · 2 param) | `src/core/gaussian_value.cpp:71` | 5 | ↪ doc na declaração (header) |
| `symmath::gaussian_pow_signed` (std::optional<GaussianValue> · 2 param) | `src/core/gaussian_value.cpp:77` | 9 | ↪ doc na declaração (header) |
| `symmath::gaussian_sub` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:56` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_to_double` (std::optional<double> · 1 param) | `src/core/gaussian_value.cpp:91` | 7 | ↪ doc na declaração (header) |
| `symmath::gaussian_value` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:23` | 3 | ↪ doc na declaração (header) |
| `symmath::gcd` (Integer · 2 param) | `src/core/integer.cpp:646` | 8 | ⚠️ **sem doc** |
| `symmath::getNodeProperties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:149` | 31 | ↪ doc na declaração (header) |
| `symmath::greater` (Assumption · 2 param) | `src/core/assumptions.cpp:887` | 7 | ↪ doc na declaração (header) |
| `symmath::half_pi_cos_sin` (std::optional<std::pair<Rational, Rational>> · 1 param) | `src/core/equivalence.cpp:77` | 8 | `/**` Retorna (cos, sin) de um ângulo múltiplo de π/2. |
| `symmath::hasProperty` (bool · 2 param) | `src/core/node/node_properties.cpp:181` | 4 | ↪ doc na declaração (header) |
| `symmath::hash_expression_impl` (std::size_t · 1 param) | `src/core/equivalence.cpp:512` | 112 | ⚠️ **sem doc** |
| `symmath::hash_identifier` (void · 2 param) | `src/core/equivalence.cpp:508` | 4 | ⚠️ **sem doc** |
| `symmath::hash_integer` (std::size_t · 1 param) | `src/core/integer.cpp:709` | 6 | ↪ doc na declaração (header) |
| `symmath::head` (Head · 1 param) | `src/core/head.cpp:61` | 95 | ↪ doc na declaração (header) |
| `symmath::head_kind_name` (std::string_view · 1 param) | `src/core/head.cpp:52` | 8 | ↪ doc na declaração (header) |
| `symmath::hold` (Expression · 2 param) | `src/core/nodes.cpp:27` | 9 | ↪ doc na declaração (header) |
| `symmath::hold_kind_name` (const char* · 1 param) | `src/core/nodes.cpp:18` | 9 | ↪ doc na declaração (header) |
| `symmath::hold_kind_of` (HoldKind · 1 param) | `src/core/nodes.cpp:37` | 12 | ↪ doc na declaração (header) |
| `symmath::hold_mode_is_rational_typed` (bool · 1 param) | `src/core/node_invariants.cpp:20` | 12 | ⚠️ **sem doc** |
| `symmath::identifier_bytes` (std::size_t · 1 param) | `src/core/complexity.cpp:57` | 4 | `/**` Estima os bytes de um identificador na ocupação. |
| `symmath::identifier_text` (std::string_view · 1 param) | `src/core/identifier.cpp:25` | 1 | ↪ doc na declaração (header) |
| `symmath::identity_in_range` (bool · 1 param) | `src/core/node/node_identity.cpp:31` | 4 | ⚠️ **sem doc** |
| `symmath::igcd` (Integer · 2 param) | `src/core/rational_value.cpp:66` | 1 | ↪ doc na declaração (header) |
| `symmath::inactive` (Expression · 1 param) | `src/core/nodes.cpp:174` | 5 | ↪ doc na declaração (header) |
| `symmath::increasing_on` (Result<Assumption> · 3 param) | `src/core/assumptions.cpp:846` | 3 | ↪ doc na declaração (header) |
| `symmath::indeterminate` (Expression · 0 param) | `src/core/nodes.cpp:106` | 1 | ↪ doc na declaração (header) |
| `symmath::index_equal` (bool · 2 param) | `src/core/index.cpp:16` | 3 | ↪ doc na declaração (header) |
| `symmath::index_kind_name` (const char* · 1 param) | `src/core/index.cpp:6` | 9 | ↪ doc na declaração (header) |
| `symmath::injective` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:806` | 11 | `//` [DEC-33 O1] Escopo OBRIGATÓRIO validado na fábrica: sujeito e escopo nulos => reject() nomeado |
| `symmath::integer_overflow_bytes` (std::size_t · 1 param) | `src/core/complexity.cpp:67` | 4 | `/**` Estima os bytes excedentes de um Integer além da primeira palavra. |
| `symmath::integral_term` (Expression · 2 param) | `src/core/nodes.cpp:430` | 6 | ↪ doc na declaração (header) |
| `symmath::integral_term` (Expression · 4 param) | `src/core/nodes.cpp:448` | 9 | ↪ doc na declaração (header) |
| `symmath::interval_above_zero` (bool · 1 param) | `src/core/assumptions.cpp:241` | 3 | ⚠️ **sem doc** |
| `symmath::interval_below_zero` (bool · 1 param) | `src/core/assumptions.cpp:244` | 3 | ⚠️ **sem doc** |
| `symmath::interval_includes_zero` (bool · 1 param) | `src/core/assumptions.cpp:237` | 4 | ⚠️ **sem doc** |
| `symmath::interval_of` (Interval · 2 param) | `src/core/assumptions.cpp:315` | 1 | ⚠️ **sem doc** |
| `symmath::interval_of` (Interval · 2 param) | `src/core/assumptions.cpp:317` | 164 | ⚠️ **sem doc** |
| `symmath::interval_order_valid` (bool · 2 param) | `src/core/interval.cpp:47` | 1 | ↪ doc na declaração (header) |
| `symmath::interval_refusal_name` (const char* · 1 param) | `src/core/interval.cpp:29` | 9 | ↪ doc na declaração (header) |
| `symmath::invariant_violation` (const char* · 1 param) | `src/core/node_invariants.cpp:191` | 4 | ↪ doc na declaração (header) |
| `symmath::invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:33` | 150 | ⚠️ **sem doc** |
| `symmath::is_approximate` (bool · 1 param) | `src/core/expression.cpp:860` | 3 | ↪ doc na declaração (header) |
| `symmath::is_boolean` (bool · 1 param) | `src/core/nodes.cpp:289` | 3 | ↪ doc na declaração (header) |
| `symmath::is_complex_number` (bool · 1 param) | `src/core/expression.cpp:875` | 3 | ↪ doc na declaração (header) |
| `symmath::is_conditional` (bool · 1 param) | `src/core/nodes.cpp:266` | 4 | ↪ doc na declaração (header) |
| `symmath::is_constant_named` (bool · 2 param) | `src/core/constants.cpp:6` | 4 | ↪ doc na declaração (header) |
| `symmath::is_constructible_identity` (bool · 1 param) | `src/core/node/node_identity.cpp:201` | 3 | ↪ doc na declaração (header) |
| `symmath::is_custom_function` (bool · 1 param) | `src/core/nodes.cpp:159` | 4 | ↪ doc na declaração (header) |
| `symmath::is_derivative` (bool · 1 param) | `src/core/nodes.cpp:89` | 3 | ↪ doc na declaração (header) |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:1042` | 1 | `//` Igualdade estrutural COMPLETA: além de tipo e operandos, le os payloads discriminantes que |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:1044` | 3 | ↪ doc na declaração (header) |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:1048` | 3 | ↪ doc na declaração (header) |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:1052` | 3 | ↪ doc na declaração (header) |
| `symmath::is_extended` (bool · 1 param) | `src/core/nodes.cpp:108` | 3 | ↪ doc na declaração (header) |
| `symmath::is_failure` (bool · 1 param) | `src/core/failure.cpp:16` | 1 | ↪ doc na declaração (header) |
| `symmath::is_fn_of` (bool · 3 param) | `src/core/assumptions.cpp:930` | 4 | ⚠️ **sem doc** |
| `symmath::is_grammar_safe_name` (bool · 1 param) | `src/core/format.cpp:56` | 14 | ⚠️ **sem doc** |
| `symmath::is_held` (bool · 1 param) | `src/core/nodes.cpp:50` | 3 | ↪ doc na declaração (header) |
| `symmath::is_inactive` (bool · 1 param) | `src/core/nodes.cpp:180` | 3 | ↪ doc na declaração (header) |
| `symmath::is_limit` (bool · 1 param) | `src/core/nodes.cpp:444` | 3 | ↪ doc na declaração (header) |
| `symmath::is_list` (bool · 1 param) | `src/core/nodes.cpp:63` | 3 | ↪ doc na declaração (header) |
| `symmath::is_list_of` (bool · 2 param) | `src/core/node_invariants.cpp:16` | 3 | ⚠️ **sem doc** |
| `symmath::is_matrix_node` (bool · 1 param) | `src/core/nodes.cpp:474` | 3 | ↪ doc na declaração (header) |
| `symmath::is_name_base_char` (bool · 2 param) | `src/core/format.cpp:51` | 5 | `//` Imprime uma recusa nomeada de aridade excedente para ramos de aridade fixa. |
| `symmath::is_negative_like` (bool · 2 param) | `src/core/assumptions.cpp:1049` | 7 | ⚠️ **sem doc** |
| `symmath::is_piecewise` (bool · 1 param) | `src/core/nodes.cpp:194` | 3 | ↪ doc na declaração (header) |
| `symmath::is_positive_even_integer` (bool · 1 param) | `src/core/assumptions.cpp:942` | 5 | ⚠️ **sem doc** |
| `symmath::is_positive_like` (bool · 2 param) | `src/core/assumptions.cpp:1042` | 7 | ⚠️ **sem doc** |
| `symmath::is_pow_of` (bool · 3 param) | `src/core/assumptions.cpp:934` | 8 | ⚠️ **sem doc** |
| `symmath::is_reserved_function_name` (bool · 1 param) | `src/core/nodes.cpp:120` | 13 | `//` Colisões de nome são recusadas: `custom_function("sin", {x})` impressa é indistinguível |
| `symmath::is_reserved_identity` (bool · 1 param) | `src/core/node/node_identity.cpp:183` | 17 | ↪ doc na declaração (header) |
| `symmath::is_root_object` (bool · 1 param) | `src/core/nodes.cpp:485` | 3 | ↪ doc na declaração (header) |
| `symmath::is_square_of` (bool · 3 param) | `src/core/assumptions.cpp:305` | 9 | ⚠️ **sem doc** |
| `symmath::is_symbol` (bool · 1 param) | `src/core/symbol.cpp:6` | 3 | ↪ doc na declaração (header) |
| `symmath::is_valid` (bool · 1 param) | `src/core/node/node_identity.cpp:179` | 3 | ↪ doc na declaração (header) |
| `symmath::is_valid_family` (bool · 1 param) | `src/core/node/node_identity.cpp:173` | 1 | ↪ doc na declaração (header) |
| `symmath::is_valid_properties` (bool · 2 param) | `src/core/node/node_descriptor.cpp:61` | 33 | ↪ doc na declaração (header) |
| `symmath::is_valid_subtype` (bool · 2 param) | `src/core/node/node_identity.cpp:175` | 3 | ↪ doc na declaração (header) |
| `symmath::is_zero_proved` (bool · 2 param) | `src/core/assumptions.cpp:482` | 5 | ⚠️ **sem doc** |
| `symmath::join` (std::string · 2 param) | `src/core/format.cpp:982` | 10 | ↪ doc na declaração (header) |
| `symmath::lambda` (Expression · 2 param) | `src/core/expression.cpp:934` | 11 | ↪ doc na declaração (header) |
| `symmath::leaf_count_cost` (ComplexityFunction · 0 param) | `src/core/complexity.cpp:20` | 4 | ↪ doc na declaração (header) |
| `symmath::less` (Assumption · 2 param) | `src/core/assumptions.cpp:895` | 7 | ↪ doc na declaração (header) |
| `symmath::limit_term` (Expression · 2 param) | `src/core/nodes.cpp:437` | 6 | ↪ doc na declaração (header) |
| `symmath::line_of` (std::string · 1 param) | `src/core/failure_matrix.cpp:37` | 14 | `/**` Formata uma entrada da matriz como uma linha de texto. |
| `symmath::linear_algebra_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:123` | 10 | ⚠️ **sem doc** |
| `symmath::list` (Expression · 1 param) | `src/core/nodes.cpp:53` | 3 | ↪ doc na declaração (header) |
| `symmath::list` (Expression · 1 param) | `src/core/nodes.cpp:57` | 5 | ↪ doc na declaração (header) |
| `symmath::logic_op_of` (std::optional<RelationKind> · 1 param) | `src/core/nodes.cpp:277` | 5 | ↪ doc na declaração (header) |
| `symmath::logic_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:134` | 12 | ⚠️ **sem doc** |
| `symmath::machine_decimal_digits` (std::size_t · 0 param) | `src/core/machine_precision.cpp:88` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_default_tolerance` (double · 0 param) | `src/core/machine_precision.cpp:96` | 6 | ↪ doc na declaração (header) |
| `symmath::machine_eps` (double · 0 param) | `src/core/machine_precision.cpp:86` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_power_of_ten` (double · 1 param) | `src/core/machine_precision.cpp:103` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_precision` (const MachinePrecision& · 0 param) | `src/core/machine_precision.cpp:78` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_precision_from_ieee` (MachinePrecision · 2 param) | `src/core/machine_precision.cpp:66` | 11 | ↪ doc na declaração (header) |
| `symmath::machine_precision_measure_binary64` (MachinePrecision · 0 param) | `src/core/machine_precision.cpp:53` | 12 | ↪ doc na declaração (header) |
| `symmath::machine_working_digits` (long long · 0 param) | `src/core/machine_precision.cpp:90` | 5 | ↪ doc na declaração (header) |
| `symmath::make_add` (Expression · 1 param) | `src/core/expression.cpp:921` | 1 | ↪ doc na declaração (header) |
| `symmath::make_extended` (Expression · 1 param) | `src/core/nodes.cpp:97` | 5 | `/**` Cria um nó Extended da espécie indicada. |
| `symmath::make_fn` (Expression · 2 param) | `src/core/expression.cpp:930` | 3 | ↪ doc na declaração (header) |
| `symmath::make_function_parity` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:783` | 14 | `/**` Fabrica uma hipótese de paridade para uma função abstrata. |
| `symmath::make_logical_op` (Expression · 2 param) | `src/core/nodes.cpp:222` | 6 | `/**` Constrói um nó Logic::LogicalOp (operandos variádicos). |
| `symmath::make_monotone` (Result<Assumption> · 5 param) | `src/core/assumptions.cpp:827` | 18 | `/**` Fabrica uma hipótese de monotonicidade exigindo os dois limites. |
| `symmath::make_mul` (Expression · 1 param) | `src/core/expression.cpp:923` | 1 | ↪ doc na declaração (header) |
| `symmath::make_number_node` (Expression · 1 param) | `src/core/expression.cpp:806` | 5 | `/**` Constrói um nó Rational a partir de um long long. |
| `symmath::make_pow` (Expression · 2 param) | `src/core/expression.cpp:925` | 4 | ↪ doc na declaração (header) |
| `symmath::make_product` (Expression · 4 param) | `src/core/nodes.cpp:422` | 7 | ↪ doc na declaração (header) |
| `symmath::make_relation` (Expression · 3 param) | `src/core/nodes.cpp:209` | 7 | `/**` Constrói um nó Logic::Relation (2 operandos: esquerda, direita). |
| `symmath::make_sum` (Expression · 4 param) | `src/core/nodes.cpp:414` | 7 | ↪ doc na declaração (header) |
| `symmath::make_symbol_node` (Expression · 1 param) | `src/core/expression.cpp:817` | 5 | `/**` Constrói um nó Symbol a partir de texto. |
| `symmath::matrix_node` (Expression · 1 param) | `src/core/nodes.cpp:468` | 5 | ↪ doc na declaração (header) |
| `symmath::max_of` (Rational · 2 param) | `src/core/interval.cpp:25` | 1 | `/**` Retorna o maior de dois racionais. |
| `symmath::min_of` (Rational · 2 param) | `src/core/interval.cpp:18` | 1 | `/**` Retorna o menor de dois racionais. |
| `symmath::mix_hash` (std::size_t · 2 param) | `src/core/equivalence.cpp:501` | 3 | ⚠️ **sem doc** |
| `symmath::mix_text` (void · 2 param) | `src/core/equivalence.cpp:504` | 4 | ⚠️ **sem doc** |
| `symmath::mul` (Expression · 1 param) | `src/core/expression.cpp:963` | 3 | ↪ doc na declaração (header) |
| `symmath::mul_magnitude` (Limbs · 2 param) | `src/core/integer.cpp:251` | 43 | `/**` Multiplica duas magnitudes sem sinal. |
| `symmath::negative_infinity` (Expression · 0 param) | `src/core/nodes.cpp:104` | 1 | ↪ doc na declaração (header) |
| `symmath::node_category` (NodeCategory · 1 param) | `src/core/expression.cpp:33` | 84 | ↪ doc na declaração (header) |
| `symmath::node_category_name` (const char* · 1 param) | `src/core/expression.cpp:118` | 10 | ↪ doc na declaração (header) |
| `symmath::node_construct_payload` (void · 2 param) | `src/core/expression.cpp:233` | 88 | `/**` Constrói somente o membro ativo do payload conforme o tipo do nó. |
| `symmath::node_count_cost` (ComplexityFunction · 0 param) | `src/core/complexity.cpp:14` | 5 | ↪ doc na declaração (header) |
| `symmath::node_destroy_payload` (void · 1 param) | `src/core/expression.cpp:322` | 82 | ⚠️ **sem doc** |
| `symmath::node_family_name` (const char* · 1 param) | `src/core/node/node_identity.cpp:59` | 16 | ↪ doc na declaração (header) |
| `symmath::node_identity_count` (std::size_t · 1 param) | `src/core/node/node_identity.cpp:55` | 3 | ↪ doc na declaração (header) |
| `symmath::node_identity_name` (std::string · 1 param) | `src/core/node/node_identity.cpp:167` | 5 | ↪ doc na declaração (header) |
| `symmath::node_invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:186` | 4 | ↪ doc na declaração (header) |
| `symmath::node_subtype_name` (std::string_view · 1 param) | `src/core/node/node_identity.cpp:76` | 90 | ↪ doc na declaração (header) |
| `symmath::normalized_complex_value` (Expression · 2 param) | `src/core/equivalence.cpp:92` | 8 | `/**` Monta um valor complexo canônico a partir de partes racionais. |
| `symmath::number` (Expression · 1 param) | `src/core/expression.cpp:889` | 11 | ↪ doc na declaração (header) |
| `symmath::number` (Expression · 1 param) | `src/core/expression.cpp:909` | 5 | `//` Coeficientes arbitrários (D7): mesma construção, corpo vindo de Integer. |
| `symmath::numeric_accepts` (NumericFacadeBoundary · 1 param) | `src/core/numeric_core.cpp:164` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_add` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:108` | 8 | `//` [C++23] Dispatch por API pública já pinada (to_rational/to_double): sem amizade, sem campos |
| `symmath::numeric_div` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:135` | 19 | ↪ doc na declaração (header) |
| `symmath::numeric_from_expression` (NumericFromExpression · 1 param) | `src/core/numeric_core.cpp:185` | 108 | ↪ doc na declaração (header) |
| `symmath::numeric_kind_name` (const char* · 1 param) | `src/core/numeric_core.cpp:15` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_mul` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:126` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_neg` (std::optional<NumericValue> · 1 param) | `src/core/numeric_core.cpp:155` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_origin_name` (const char* · 1 param) | `src/core/numeric_core.cpp:26` | 8 | `//` [TRANSCENDENTES] Nomes canônicos + derivação única do rótulo de origem (append-only: |
| `symmath::numeric_origin_of` (NumericOrigin · 1 param) | `src/core/numeric_core.cpp:35` | 3 | ↪ doc na declaração (header) |
| `symmath::numeric_payload_bits` (std::uint64_t · 1 param) | `src/core/expression.cpp:25` | 5 | `/**` Extrai os bits de um double para comparação bit-exata. |
| `symmath::numeric_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:11` | 17 | ⚠️ **sem doc** |
| `symmath::numeric_refusal_name` (const char* · 1 param) | `src/core/numeric_core.cpp:175` | 9 | ↪ doc na declaração (header) |
| `symmath::numeric_sub` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:117` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_value_of` (Numeric · 1 param) | `src/core/expression.cpp:864` | 4 | ↪ doc na declaração (header) |
| `symmath::odd` (Result<Assumption> · 1 param) | `src/core/assumptions.cpp:799` | 1 | ↪ doc na declaração (header) |
| `symmath::operator!=` (bool · 2 param) | `src/core/identifier.cpp:47` | 1 | ↪ doc na declaração (header) |
| `symmath::operator!=` (bool · 2 param) | `src/core/integer.cpp:765` | 1 | ↪ doc na declaração (header) |
| `symmath::operator!=` (bool · 2 param) | `src/core/rational_value.cpp:34` | 1 | ↪ doc na declaração (header) |
| `symmath::operator&&` (Assumptions · 2 param) | `src/core/assumptions.cpp:757` | 3 | ↪ doc na declaração (header) |
| `symmath::operator*` (Expression · 2 param) | `src/core/expression.cpp:974` | 1 | ↪ doc na declaração (header) |
| `symmath::operator*` (Integer Integer:: · 1 param) | `src/core/integer.cpp:500` | 7 | ⚠️ **sem doc** |
| `symmath::operator+` (Expression · 1 param) | `src/core/expression.cpp:969` | 1 | ↪ doc na declaração (header) |
| `symmath::operator+` (Expression · 2 param) | `src/core/expression.cpp:972` | 1 | ↪ doc na declaração (header) |
| `symmath::operator+` (Integer Integer:: · 1 param) | `src/core/integer.cpp:477` | 22 | ↪ doc na declaração (header) |
| `symmath::operator-` (Expression · 1 param) | `src/core/expression.cpp:970` | 1 | ↪ doc na declaração (header) |
| `symmath::operator-` (Expression · 2 param) | `src/core/expression.cpp:973` | 1 | ↪ doc na declaração (header) |
| `symmath::operator-` (Integer Integer:: · 0 param) | `src/core/integer.cpp:471` | 5 | ⚠️ **sem doc** |
| `symmath::operator-` (Integer Integer:: · 1 param) | `src/core/integer.cpp:759` | 1 | ↪ doc na declaração (header) |
| `symmath::operator/` (Expression · 2 param) | `src/core/expression.cpp:975` | 3 | ↪ doc na declaração (header) |
| `symmath::operator<` (bool · 2 param) | `src/core/identifier.cpp:49` | 6 | ↪ doc na declaração (header) |
| `symmath::operator<` (bool · 2 param) | `src/core/rational_value.cpp:37` | 3 | `//` Comparacao cruzada exata: a/b < c/d <=> a*d < c*b com b,d > 0. Sem truncamento e sem |
| `symmath::operator<<` (std::ostream& · 2 param) | `src/core/format.cpp:994` | 6 | ↪ doc na declaração (header) |
| `symmath::operator<<` (std::ostream& · 2 param) | `src/core/integer.cpp:717` | 3 | ↪ doc na declaração (header) |
| `symmath::operator<<` (std::ostream& · 2 param) | `src/core/rational_value.cpp:102` | 4 | ↪ doc na declaração (header) |
| `symmath::operator<=` (bool · 2 param) | `src/core/rational_value.cpp:117` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Expression& Expression:: · 1 param) | `src/core/expression.cpp:741` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Expression& Expression:: · 1 param) | `src/core/expression.cpp:742` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (GaussianValue& GaussianValue:: · 1 param) | `src/core/gaussian_value.cpp:13` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (GaussianValue& GaussianValue:: · 1 param) | `src/core/gaussian_value.cpp:14` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Limbs& Limbs:: · 1 param) | `src/core/integer.cpp:81` | 28 | ⚠️ **sem doc** |
| `symmath::operator=` (Limbs& Limbs:: · 1 param) | `src/core/integer.cpp:110` | 30 | ⚠️ **sem doc** |
| `symmath::operator=` (Integer& Integer:: · 1 param) | `src/core/integer.cpp:301` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Integer& Integer:: · 1 param) | `src/core/integer.cpp:302` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Rational& Rational:: · 1 param) | `src/core/rational_value.cpp:16` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Rational& Rational:: · 1 param) | `src/core/rational_value.cpp:17` | 1 | ⚠️ **sem doc** |
| `symmath::operator==` (bool Expression:: · 1 param) | `src/core/expression.cpp:731` | 3 | ⚠️ **sem doc** |
| `symmath::operator==` (bool · 2 param) | `src/core/gaussian_value.cpp:16` | 3 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool Head:: · 1 param) | `src/core/head.cpp:42` | 9 | ⚠️ **sem doc** |
| `symmath::operator==` (bool · 2 param) | `src/core/identifier.cpp:42` | 4 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool · 2 param) | `src/core/integer.cpp:763` | 1 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool · 2 param) | `src/core/rational_value.cpp:31` | 3 | ↪ doc na declaração (header) |
| `symmath::operator>` (bool · 2 param) | `src/core/integer.cpp:771` | 1 | ↪ doc na declaração (header) |
| `symmath::operator>` (bool · 2 param) | `src/core/rational_value.cpp:119` | 1 | ↪ doc na declaração (header) |
| `symmath::operator>=` (bool · 2 param) | `src/core/integer.cpp:773` | 1 | ⚠️ **sem doc** |
| `symmath::operator>=` (bool · 2 param) | `src/core/rational_value.cpp:121` | 1 | ⚠️ **sem doc** |
| `symmath::operator[]` (std::uint32_t& Limbs:: · 1 param) | `src/core/integer.cpp:731` | 1 | ⚠️ **sem doc** |
| `symmath::operator[]` (const std::uint32_t& Limbs:: · 1 param) | `src/core/integer.cpp:733` | 1 | ⚠️ **sem doc** |
| `symmath::operator^` (Expression · 2 param) | `src/core/expression.cpp:978` | 1 | ↪ doc na declaração (header) |
| `symmath::order_result_name` (const char* · 1 param) | `src/core/equivalence.cpp:297` | 9 | ↪ doc na declaração (header) |
| `symmath::parity_item_matches` (bool · 3 param) | `src/core/assumptions.cpp:135` | 6 | `/**` Testa se um item casa com a espécie de paridade procurada por token ou igualdade estrutural. |
| `symmath::parse_decimal_integer` (bool · 2 param) | `src/core/serialization.cpp:203` | 9 | ⚠️ **sem doc** |
| `symmath::parse_identifier_payload` (bool · 2 param) | `src/core/serialization.cpp:224` | 11 | ⚠️ **sem doc** |
| `symmath::parse_index` (bool · 2 param) | `src/core/serialization.cpp:213` | 10 | ⚠️ **sem doc** |
| `symmath::parse_node` (std::optional<Expression> · 2 param) | `src/core/serialization.cpp:236` | 232 | ⚠️ **sem doc** |
| `symmath::payload_alpha_equal` (bool · 2 param) | `src/core/equivalence.cpp:637` | 101 | ⚠️ **sem doc** |
| `symmath::periodic` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:873` | 13 | `//` [ABSTRACT] QV2-8: período no campo lhs existente — zero mudança na struct pública. |
| `symmath::piecewise` (Expression · 2 param) | `src/core/nodes.cpp:184` | 9 | ↪ doc na declaração (header) |
| `symmath::polynomial_equivalence` (bool · 3 param) | `src/core/equivalence.cpp:203` | 9 | `/**` Prova equivalência pela canonicização polinomial da diferença. |
| `symmath::positive_infinity` (Expression · 0 param) | `src/core/nodes.cpp:103` | 1 | ↪ doc na declaração (header) |
| `symmath::pow` (Expression · 2 param) | `src/core/expression.cpp:980` | 3 | ↪ doc na declaração (header) |
| `symmath::pow` (Expression · 2 param) | `src/core/expression.cpp:984` | 3 | ↪ doc na declaração (header) |
| `symmath::power_table_lookup` (double · 1 param) | `src/core/machine_precision.cpp:33` | 5 | `/**` Consulta a tabela exata de potências de dez, saturando as extremidades. |
| `symmath::predicate_kind_name` (const char* · 1 param) | `src/core/assumptions.cpp:18` | 27 | ↪ doc na declaração (header) |
| `symmath::predicate_label` (const char* · 1 param) | `src/core/format.cpp:584` | 27 | `/**` Retorna o rótulo textual de uma espécie de predicado. |
| `symmath::promote_mixed` (std::optional<NumericValue> · 3 param) | `src/core/numeric_core.cpp:95` | 7 | `/**` Aplica uma operação double após converter ambos os operandos. |
| `symmath::proof_origin_name` (const char* · 1 param) | `src/core/proof_origin.cpp:8` | 12 | ↪ doc na declaração (header) |
| `symmath::property_name` (const char* · 1 param) | `src/core/assumptions.cpp:730` | 13 | ↪ doc na declaração (header) |
| `symmath::provably_positive` (bool · 1 param) | `src/core/format.cpp:132` | 1 | `/**` Testa se uma expressão é provadamente positiva por leitura estrutural. |
| `symmath::prove` (TruthValue · 3 param) | `src/core/assumptions.cpp:490` | 239 | ⚠️ **sem doc** |
| `symmath::quadratic_coeffs` (std::optional<std::array<Rational, 3>> · 1 param) | `src/core/assumptions.cpp:251` | 53 | `//` Coeficientes [C, B, A] de um polinomio de grau <= 2 num unico simbolo (formas |
| `symmath::rat_pow_int` (std::optional<Rational> · 2 param) | `src/core/assumptions.cpp:221` | 15 | ⚠️ **sem doc** |
| `symmath::rational` (Expression · 2 param) | `src/core/expression.cpp:901` | 6 | ↪ doc na declaração (header) |
| `symmath::rational` (Expression · 2 param) | `src/core/expression.cpp:915` | 5 | ↪ doc na declaração (header) |
| `symmath::real_` (: · 1 param) | `src/core/gaussian_value.cpp:21` | 1 | ⚠️ **sem doc** |
| `symmath::rebuild` (Expression · 2 param) | `src/core/nodes.cpp:67` | 5 | ↪ doc na declaração (header) |
| `symmath::recognize_rational` (RationalRecognition · 3 param) | `src/core/numeric_core.cpp:310` | 83 | ↪ doc na declaração (header) |
| `symmath::reject` (void · 1 param) | `src/core/trap.cpp:34` | 1 | ↪ doc na declaração (header) |
| `symmath::reject` (void · 1 param) | `src/core/trap.cpp:36` | 4 | ↪ doc na declaração (header) |
| `symmath::reject_overflow` (void · 1 param) | `src/core/trap.cpp:41` | 1 | ↪ doc na declaração (header) |
| `symmath::reject_reserved_name` (void · 1 param) | `src/core/nodes.cpp:141` | 4 | `/**` Recusa um nome reservado ou do catálogo. |
| `symmath::reject_wrong_payload` ([[noreturn]] void · 2 param) | `src/core/expression.cpp:409` | 4 | ⚠️ **sem doc** |
| `symmath::relation_kind_of` (std::optional<RelationKind> · 1 param) | `src/core/nodes.cpp:271` | 5 | ↪ doc na declaração (header) |
| `symmath::root_of` (Expression · 2 param) | `src/core/nodes.cpp:478` | 6 | ↪ doc na declaração (header) |
| `symmath::same_assumption` (bool · 2 param) | `src/core/assumptions.cpp:947` | 4 | ⚠️ **sem doc** |
| `symmath::sec` (Expression · 1 param) | `src/core/expression.cpp:1029` | 1 | `//` Açúcar estructural DEC-06=B: los cuatro recíprocos son POW con expoente −1 sobre la función |
| `symmath::sech` (Expression · 1 param) | `src/core/expression.cpp:1031` | 1 | ↪ doc na declaração (header) |
| `symmath::serialize_expression` (std::string · 1 param) | `src/core/serialization.cpp:471` | 5 | ↪ doc na declaração (header) |
| `symmath::series_term` (Expression · 4 param) | `src/core/nodes.cpp:458` | 9 | ↪ doc na declaração (header) |
| `symmath::set_machine_precision` (void · 1 param) | `src/core/machine_precision.cpp:80` | 5 | ↪ doc na declaração (header) |
| `symmath::shift_left_one` (void · 2 param) | `src/core/integer.cpp:437` | 8 | `/**` Desloca um arranjo de palavras uma posição para a esquerda. |
| `symmath::simplify_conditions` (SimplifiedConditions · 1 param) | `src/core/assumptions.cpp:1058` | 65 | ↪ doc na declaração (header) |
| `symmath::span_bit_length` (std::size_t · 2 param) | `src/core/integer.cpp:401` | 10 | `/**` Conta os bits significativos de um arranjo de palavras. |
| `symmath::sqrt` (Expression · 1 param) | `src/core/expression.cpp:1024` | 1 | ↪ doc na declaração (header) |
| `symmath::store` (const DescriptorStore& · 0 param) | `src/core/node/node_descriptor.cpp:40` | 4 | ⚠️ **sem doc** |
| `symmath::structural_less` (bool · 2 param) | `src/core/equivalence.cpp:496` | 3 | ↪ doc na declaração (header) |
| `symmath::structural_order` (int · 2 param) | `src/core/equivalence.cpp:463` | 32 | ↪ doc na declaração (header) |
| `symmath::structural_properties` (NodeProperty · 1 param) | `src/core/node/node_properties.cpp:90` | 13 | ⚠️ **sem doc** |
| `symmath::sub_magnitude` (Limbs · 2 param) | `src/core/integer.cpp:227` | 17 | `/**` Subtrai duas magnitudes sem sinal. |
| `symmath::sub_padded` (void · 4 param) | `src/core/integer.cpp:453` | 15 | `/**` Subtrai um arranjo de outro in place com empréstimo encadeado. |
| `symmath::subtype_in_range` (bool · 2 param) | `src/core/node/node_identity.cpp:41` | 7 | ⚠️ **sem doc** |
| `symmath::symbol` (Expression · 1 param) | `src/core/expression.cpp:824` | 15 | ↪ doc na declaração (header) |
| `symmath::symbol` (Expression · 1 param) | `src/core/expression.cpp:840` | 5 | ↪ doc na declaração (header) |
| `symmath::symbol_alpha_equal` (bool · 3 param) | `src/core/equivalence.cpp:630` | 7 | ⚠️ **sem doc** |
| `symmath::symbol_of` (Identifier · 1 param) | `src/core/symbol.cpp:10` | 3 | ↪ doc na declaração (header) |
| `symmath::to_pair` (detail::Gauss · 1 param) | `src/core/gaussian_value.cpp:33` | 3 | `/**` Converte um GaussianValue no par interno do detalhe. |
| `symmath::transcendental_equivalence` (bool · 3 param) | `src/core/equivalence.cpp:220` | 6 | `/**` Prova equivalência por identidades transcendentais do catálogo. |
| `symmath::trap` ([[noreturn]] void · 2 param) | `src/core/trap.cpp:17` | 14 | `/**` Encerra o processo pelo gancho de plataforma, distinguindo parâmetro malformado de overflow. |
| `symmath::trim` (void · 1 param) | `src/core/integer.cpp:184` | 3 | `/**` Remove palavras zero do topo da magnitude. |
| `symmath::try_format_nonzero_inequality` (bool · 2 param) | `src/core/format.cpp:887` | 22 | `/**` Tenta formatar uma hipótese nonzero como desigualdades de raízes. |
| `symmath::validate_formula` (ValidityResult · 2 param) | `src/core/nodes.cpp:362` | 51 | ⚠️ **sem doc** |
| `symmath::view_arity_rejection` (void · 3 param) | `src/core/format.cpp:97` | 7 | ⚠️ **sem doc** |
| `symmath::with_penalty` (ComplexityFunction · 2 param) | `src/core/complexity.cpp:25` | 8 | ↪ doc na declaração (header) |
| `symmath::within_work_budget` (bool · 3 param) | `src/core/equivalence.cpp:43` | 3 | `/**` Testa se as árvores cabem no orçamento de trabalho. |
