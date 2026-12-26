# Modulo: core — documentacao automatica (gerada)

> Gerado por `tools/function_census.py` — **nao editar a mao**.
> A coluna *Doc* e o comentario (`///` ou `//`) imediatamente acima da assinatura no codigo-fonte; `⚠️ sem doc` = nenhum comentario adjacente.
> 893 funcoes · 470 definicoes · 538 com `///` · 327 sem doc.

## Public (470)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `symmath::Assumptions::Assumptions` (— · 0 param) | `include/symmath/core/assumptions.hpp:62` | 1 | `/**` Cria uma coleção de hipóteses vazia. |
| `symmath::Assumptions::Assumptions` (— · 1 param) | `include/symmath/core/assumptions.hpp:67` | 1 | `/**` Cria uma coleção a partir de uma lista de hipóteses. |
| `symmath::Assumptions::Assumptions` (— · 1 param) | `include/symmath/core/assumptions.hpp:72` | 1 | `/**` Cria uma coleção a partir de uma lista de inicialização. |
| `symmath::Assumptions::empty` (bool · 0 param) | `include/symmath/core/assumptions.hpp:85` | 1 | `/**` Testa se a coleção está vazia. |
| `symmath::Assumptions::has_decreasing` (bool · 1 param) | `include/symmath/core/assumptions.hpp:156` | 1 | `/**` Testa se f foi declarado decrescente. |
| `symmath::Assumptions::has_equal` (bool · 2 param) | `include/symmath/core/assumptions.hpp:170` | 1 | `/**` Testa se foi declarada a igualdade entre lhs e rhs. |
| `symmath::Assumptions::has_even` (bool · 1 param) | `include/symmath/core/assumptions.hpp:132` | 1 | `/**` Testa se f foi declarado par por identidade de função abstrata. |
| `symmath::Assumptions::has_function_of` (bool · 2 param) | `include/symmath/core/assumptions.hpp:163` | 1 | `/**` Testa se foi declarado que f depende da variável indicada. |
| `symmath::Assumptions::has_increasing` (bool · 1 param) | `include/symmath/core/assumptions.hpp:150` | 1 | `/**` Testa se f foi declarado crescente. |
| `symmath::Assumptions::has_injective` (bool · 1 param) | `include/symmath/core/assumptions.hpp:144` | 1 | `/**` Testa se f foi declarado injetivo. |
| `symmath::Assumptions::has_integer` (bool · 1 param) | `include/symmath/core/assumptions.hpp:108` | 1 | `/**` Testa se n foi declarado inteiro. |
| `symmath::Assumptions::has_negative` (bool · 1 param) | `include/symmath/core/assumptions.hpp:120` | 1 | `/**` Testa se foi declarado explicitamente que x é negativo. |
| `symmath::Assumptions::has_nonzero` (bool · 1 param) | `include/symmath/core/assumptions.hpp:126` | 1 | `/**` Testa se x foi declarado não nulo. |
| `symmath::Assumptions::has_odd` (bool · 1 param) | `include/symmath/core/assumptions.hpp:138` | 1 | `/**` Testa se f foi declarado ímpar por identidade de função abstrata. |
| `symmath::Assumptions::has_positive` (bool · 1 param) | `include/symmath/core/assumptions.hpp:114` | 1 | `/**` Testa se x foi declarado positivo ou se isso decorre de declaração maior que racional não negativo. |
| `symmath::Assumptions::has_real` (bool · 1 param) | `include/symmath/core/assumptions.hpp:102` | 1 | `/**` Testa se x foi declarado real ou é literal racional. |
| `symmath::Assumptions::implies_positive` (bool · 1 param) | `include/symmath/core/assumptions.hpp:177` | 1 | `/**` Testa se x foi declarado positivo, sem inferência além da declaração. |
| `symmath::Assumptions::items` (const std::vector<Assumption>& · 0 param) | `include/symmath/core/assumptions.hpp:95` | 1 | `/**` Retorna as hipóteses da coleção. |
| `symmath::Assumptions::size` (std::size_t · 0 param) | `include/symmath/core/assumptions.hpp:90` | 1 | `/**` Retorna a quantidade de hipóteses. |
| `symmath::Assumptions::with` (Assumptions · 1 param) | `include/symmath/core/assumptions.hpp:79` | 1 | `/**` Retorna uma nova coleção com o item acrescentado. |
| `symmath::Expression::Expression` (— · 0 param) | `include/symmath/core/expression.hpp:487` | 1 | `/**` Cria uma expressão nula, que representa ausência. |
| `symmath::Expression::Expression` (— · 1 param) | `include/symmath/core/expression.hpp:496` | 1 | `/**` Copia uma expressão, incrementando a posse do nó. |
| `symmath::Expression::Expression` (— · 1 param) | `include/symmath/core/expression.hpp:501` | 1 | `/**` Move uma expressão, deixando a origem nula. |
| `symmath::Expression::Expression` (— · 1 param) | `include/symmath/core/expression.hpp:518` | 1 | `/**` Cria uma expressão adotando um ponteiro de nó. |
| `symmath::Expression::args` (std::vector<Expression> · 0 param) | `include/symmath/core/expression.hpp:590` | 1 | `/**` Retorna os operandos diretos do nó. |
| `symmath::Expression::fn_kind` (FnKind · 0 param) | `include/symmath/core/expression.hpp:561` | 1 | `/**` Retorna o enumerador da função do nó Fn, ou FnKind::None quando não é Fn. |
| `symmath::Expression::is_null` (bool · 0 param) | `include/symmath/core/expression.hpp:524` | 1 | `/**` Testa se a expressão é nula. |
| `symmath::Expression::node` (const NodePtr& · 0 param) | `include/symmath/core/expression.hpp:604` | 1 | `/**` Retorna o ponteiro de nó interno. |
| `symmath::Expression::numeric_payload` (double · 0 param) | `include/symmath/core/expression.hpp:547` | 5 | `/**` Retorna o payload aproximado de um nó Numeric, ou 0.0 para outros tipos. |
| `symmath::Expression::operator=` (Expression& · 1 param) | `include/symmath/core/expression.hpp:507` | 1 | `/**` Atribui uma cópia de uma expressão. |
| `symmath::Expression::operator=` (Expression& · 1 param) | `include/symmath/core/expression.hpp:513` | 1 | `/**` Atribui por movimento. |
| `symmath::Expression::operator==` (bool · 1 param) | `include/symmath/core/expression.hpp:597` | 1 | `/**` Testa igualdade estrutural com outra expressão. |
| `symmath::Expression::operatorbool` (— · 0 param) | `include/symmath/core/expression.hpp:529` | 1 | `/**` Testa se a expressão não é nula. |
| `symmath::Expression::rational_value` (Rational · 0 param) | `include/symmath/core/expression.hpp:541` | 1 | `/**` Retorna o valor racional do nó, ou Rational() quando não é racional. |
| `symmath::Expression::symbol_identity` (Identifier · 0 param) | `include/symmath/core/expression.hpp:556` | 1 | `/**` Retorna a identidade simbólica do nó, ou Identifier() vazio quando não é símbolo/constante. |
| `symmath::Expression::try_fn_kind` (std::optional<FnKind> · 0 param) | `include/symmath/core/expression.hpp:577` | 1 | `/**` Retorna o enumerador somente quando é Fn. |
| `symmath::Expression::try_numeric_payload` (std::optional<double> · 0 param) | `include/symmath/core/expression.hpp:583` | 1 | `/**` Retorna o payload aproximado somente quando é Numeric. |
| `symmath::Expression::try_rational` (std::optional<Rational> · 0 param) | `include/symmath/core/expression.hpp:567` | 1 | `/**` Retorna o racional do nó somente quando é racional. |
| `symmath::Expression::try_symbol_identity` (std::optional<Identifier> · 0 param) | `include/symmath/core/expression.hpp:572` | 1 | `/**` Retorna a identidade somente quando é símbolo ou constante. |
| `symmath::Expression::type` (NodeType · 0 param) | `include/symmath/core/expression.hpp:536` | 1 | `/**` Retorna o tipo do nó. |
| `symmath::Expression::~Expression` (— · 0 param) | `include/symmath/core/expression.hpp:491` | 1 | `/**` Destrói a expressão, liberando a posse do nó. |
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
| `symmath::Head::structural_type` (NodeType · 0 param) | `include/symmath/core/head.hpp:51` | 1 | `/**` Retorna o tipo estrutural, ou Rational quando não estrutural. |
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
| `symmath::IntrusivePtr::IntrusivePtr` (— · 0 param) | `include/symmath/core/expression.hpp:219` | 1 | `/**` Cria um handle nulo. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:224` | 3 | `/**` Copia um handle, incrementando a contagem de referências. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:231` | 1 | `/**` Move um handle, deixando a origem nula. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:237` | 4 | `/**` Copia um handle de tipo convertível, incrementando a contagem. |
| `symmath::IntrusivePtr::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:245` | 2 | `/**` Move um handle de tipo convertível, deixando a origem nula. |
| `symmath::IntrusivePtr::get` (T* · 0 param) | `include/symmath/core/expression.hpp:289` | 1 | `/**` Retorna o ponteiro armazenado. |
| `symmath::IntrusivePtr::make` (IntrusivePtr · 1 param) | `include/symmath/core/expression.hpp:312` | 7 | `/**` Constrói um objeto numa única alocação com contagem inicial 1. |
| `symmath::IntrusivePtr::operator*` (T& · 0 param) | `include/symmath/core/expression.hpp:299` | 1 | `/**` Acessa o nó armazenado como referência. |
| `symmath::IntrusivePtr::operator->` (T* · 0 param) | `include/symmath/core/expression.hpp:294` | 1 | `/**` Acessa o nó armazenado como ponteiro. |
| `symmath::IntrusivePtr::operator=` (IntrusivePtr& · 1 param) | `include/symmath/core/expression.hpp:258` | 9 | `/**` Atribui uma cópia de um handle, liberando a posse antiga. |
| `symmath::IntrusivePtr::operator=` (IntrusivePtr& · 1 param) | `include/symmath/core/expression.hpp:272` | 7 | `/**` Atribui por movimento, liberando a posse antiga e deixando a origem nula. |
| `symmath::IntrusivePtr::operatorbool` (— · 0 param) | `include/symmath/core/expression.hpp:284` | 1 | `/**` Testa se o handle não é nulo. |
| `symmath::IntrusivePtr::use_count` (std::size_t · 0 param) | `include/symmath/core/expression.hpp:305` | 1 | `/**` Retorna a contagem forte de referências. |
| `symmath::IntrusivePtr::~IntrusivePtr` (— · 0 param) | `include/symmath/core/expression.hpp:251` | 1 | `/**` Libera a posse do handle, destruindo o nó quando a contagem zera. |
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
| `symmath::Node::Node` (— · 1 param) | `include/symmath/core/expression.hpp:450` | 1 | `/**` Constrói um nó do tipo pedido, construindo só o membro ativo do payload. |
| `symmath::Node::Node` (— · 1 param) | `include/symmath/core/expression.hpp:455` | 1 | `/**` Copia um nó, incluindo payload ativo e filhos. |
| `symmath::Node::Node` (— · 1 param) | `include/symmath/core/expression.hpp:460` | 1 | `/**` Move um nó, incluindo payload ativo e filhos. |
| `symmath::Node::operator=` (Node& · 1 param) | `include/symmath/core/expression.hpp:468` | 1 | `/**` Cópia de nó por atribuição é proibida; nós são imutáveis após adoção. |
| `symmath::Node::operator=` (Node& · 1 param) | `include/symmath/core/expression.hpp:472` | 1 | `/**` Movimento de nó por atribuição é proibido; nós são imutáveis após adoção. |
| `symmath::Node::~Node` (— · 0 param) | `include/symmath/core/expression.hpp:464` | 1 | `/**` Destrói o nó, destruindo o payload ativo e drenando os filhos iterativamente. |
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
| `symmath::Rational::Rational` (— · 0 param) | `include/symmath/core/rational_value.hpp:19` | 1 | `/**` Cria o racional zero, 0/1. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:28` | 1 | `/**` Copia um racional. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:33` | 1 | `/**` Move um racional. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:50` | 1 | `/**` Cria o racional n/1 a partir de um Integer. |
| `symmath::Rational::Rational` (— · 2 param) | `include/symmath/core/rational_value.hpp:57` | 1 | `/**` Cria um racional normalizado a partir de numerador e denominador arbitrários. |
| `symmath::Rational::Rational` (— · 1 param) | `include/symmath/core/rational_value.hpp:63` | 1 | `/**` Cria um racional inteiro a partir de um long long. |
| `symmath::Rational::Rational` (— · 2 param) | `include/symmath/core/rational_value.hpp:69` | 1 | `/**` Cria um racional a partir de numerador e denominador long long. |
| `symmath::Rational::denominator` (const Integer& · 0 param) | `include/symmath/core/rational_value.hpp:80` | 1 | `/**` Retorna o denominador normalizado positivo. |
| `symmath::Rational::is_integer` (bool · 0 param) | `include/symmath/core/rational_value.hpp:101` | 1 | `/**` Testa se o racional é inteiro. |
| `symmath::Rational::is_negative` (bool · 0 param) | `include/symmath/core/rational_value.hpp:96` | 1 | `/**` Testa se o racional é negativo. |
| `symmath::Rational::is_one` (bool · 0 param) | `include/symmath/core/rational_value.hpp:91` | 1 | `/**` Testa se o racional é um. |
| `symmath::Rational::is_zero` (bool · 0 param) | `include/symmath/core/rational_value.hpp:86` | 1 | `/**` Testa se o racional é zero. |
| `symmath::Rational::numerator` (const Integer& · 0 param) | `include/symmath/core/rational_value.hpp:75` | 1 | `/**` Retorna o numerador normalizado. |
| `symmath::Rational::operator!=` (bool · 2 param) | `include/symmath/core/rational_value.hpp:121` | 1 | `/**` Testa desigualdade numérica entre racionais. |
| `symmath::Rational::operator<` (bool · 2 param) | `include/symmath/core/rational_value.hpp:150` | 1 | `/**` Testa se a é menor que b por produto cruzado exato. |
| `symmath::Rational::operator<=` (bool · 2 param) | `include/symmath/core/rational_value.hpp:128` | 1 | `/**` Testa se a é menor ou igual a b por produto cruzado exato. |
| `symmath::Rational::operator=` (Rational& · 1 param) | `include/symmath/core/rational_value.hpp:39` | 1 | `/**` Atribui uma cópia de um racional. |
| `symmath::Rational::operator=` (Rational& · 1 param) | `include/symmath/core/rational_value.hpp:45` | 1 | `/**` Atribui por movimento. |
| `symmath::Rational::operator==` (bool · 2 param) | `include/symmath/core/rational_value.hpp:114` | 1 | `/**` Testa igualdade numérica entre racionais. |
| `symmath::Rational::operator>` (bool · 2 param) | `include/symmath/core/rational_value.hpp:135` | 1 | `/**` Testa se a é maior que b. |
| `symmath::Rational::operator>=` (bool · 2 param) | `include/symmath/core/rational_value.hpp:142` | 1 | `/**` Testa se a é maior ou igual a b. |
| `symmath::Rational::sign` (int · 0 param) | `include/symmath/core/rational_value.hpp:106` | 1 | `/**` Retorna o sinal do racional. |
| `symmath::Rational::~Rational` (— · 0 param) | `include/symmath/core/rational_value.hpp:23` | 1 | `/**` Destrói o racional. |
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
| `symmath::RefHeader::IntrusivePtr` (— · 1 param) | `include/symmath/core/expression.hpp:373` | 1 | `/**` Adota um ponteiro já alocado como posse do handle. |
| `symmath::RefHeader::header_at` (RefHeader* · 1 param) | `include/symmath/core/expression.hpp:340` | 3 | `/**` Retorna o cabeçalho de contagem na base da alocação. |
| `symmath::RefHeader::header_of` (RefHeader* · 1 param) | `include/symmath/core/expression.hpp:348` | 5 | `/**` Retorna o cabeçalho de contagem de um objeto. |
| `symmath::RefHeader::release` (void · 0 param) | `include/symmath/core/expression.hpp:357` | 10 | `/**` Libera a posse, destruindo o nó iterativamente quando a contagem zera. |
| `symmath::SymbolAttributes::SymbolAttributes` (— · 0 param) | `include/symmath/core/attributes.hpp:40` | 1 | `/**` Cria um conjunto de atributos vazio. |
| `symmath::SymbolAttributes::SymbolAttributes` (— · 1 param) | `include/symmath/core/attributes.hpp:45` | 1 | `/**` Cria um conjunto a partir de uma lista de atributos. |
| `symmath::SymbolAttributes::SymbolAttributes` (— · 1 param) | `include/symmath/core/attributes.hpp:50` | 1 | `/**` Cria um conjunto a partir de uma lista de inicialização. |
| `symmath::SymbolAttributes::attributes` (const std::vector<Attribute>& · 0 param) | `include/symmath/core/attributes.hpp:76` | 1 | `/**` Retorna os atributos do conjunto. |
| `symmath::SymbolAttributes::empty` (bool · 0 param) | `include/symmath/core/attributes.hpp:81` | 1 | `/**` Testa se o conjunto está vazio. |
| `symmath::SymbolAttributes::has` (bool · 1 param) | `include/symmath/core/attributes.hpp:57` | 1 | `/**` Testa se o atributo está no conjunto. |
| `symmath::SymbolAttributes::size` (std::size_t · 0 param) | `include/symmath/core/attributes.hpp:86` | 1 | `/**` Retorna a quantidade de atributos. |
| `symmath::SymbolAttributes::with` (SymbolAttributes · 1 param) | `include/symmath/core/attributes.hpp:64` | 1 | `/**` Retorna um novo conjunto com o atributo acrescentado. |
| `symmath::SymbolAttributes::without` (SymbolAttributes · 1 param) | `include/symmath/core/attributes.hpp:70` | 1 | `/**` Retorna um novo conjunto sem o atributo. |
| `symmath::abs` (Expression · 1 param) | `include/symmath/core/expression.hpp:1157` | 1 | `/**` Constrói o nó Fn abs sem avaliar. |
| `symmath::abstract_function` (Expression · 1 param) | `include/symmath/core/expression.hpp:849` | 1 | `/**` Cria uma função abstrata sem corpo como nó Fn com identidade e sem argumentos. |
| `symmath::add` (Expression · 1 param) | `include/symmath/core/expression.hpp:982` | 1 | `/**` Cria um nó Add a partir de uma lista de inicialização. |
| `symmath::all` (Index · 0 param) | `include/symmath/core/index.hpp:72` | 1 | `/**` Cria um índice que seleciona todas as partes em ordem. |
| `symmath::apply_function` (Expression · 2 param) | `include/symmath/core/expression.hpp:731` | 2 | `/**` Cria um nó Apply aplicando um termo a argumentos. |
| `symmath::apply_to_args` (Expression · 2 param) | `include/symmath/core/expression.hpp:969` | 1 | `/**` Cria um nó Apply usando os argumentos de um alvo como entrada. |
| `symmath::approximate` (Expression · 1 param) | `include/symmath/core/expression.hpp:639` | 1 | `/**` Cria um nó Numeric a partir de um valor aproximado explícito. |
| `symmath::arccos` (Expression · 1 param) | `include/symmath/core/expression.hpp:1187` | 1 | `/**` Constrói o nó Fn arccos sem avaliar. |
| `symmath::arcsin` (Expression · 1 param) | `include/symmath/core/expression.hpp:1182` | 1 | `/**` Constrói o nó Fn arcsin sem avaliar. |
| `symmath::arctan` (Expression · 1 param) | `include/symmath/core/expression.hpp:1192` | 1 | `/**` Constrói o nó Fn arctan sem avaliar. |
| `symmath::assumptions` (Assumptions · 1 param) | `include/symmath/core/assumptions.hpp:293` | 1 | `/**` Cria uma coleção de hipóteses a partir de uma lista de inicialização. |
| `symmath::attribute_name` (const char* · 1 param) | `include/symmath/core/attributes.hpp:33` | 1 | `/**` Retorna o nome canônico de um Attribute. |
| `symmath::attributes` (SymbolAttributes · 1 param) | `include/symmath/core/attributes.hpp:97` | 1 | `/**` Cria um SymbolAttributes a partir de uma lista de inicialização. |
| `symmath::beta` (Expression · 2 param) | `include/symmath/core/expression.hpp:1142` | 1 | `/**` Constrói o nó Fn beta sem avaliar. |
| `symmath::catalog_fn_names` (std::vector<std::string_view> · 0 param) | `include/symmath/core/expression.hpp:196` | 1 | `/**` Retorna os nomes de todas as funções nativas do catálogo. |
| `symmath::compare_values` (OrderResult · 2 param) | `include/symmath/core/equivalence.hpp:77` | 1 | `/**` Ordena matematicamente dois valores quando a ordem é provável. |
| `symmath::complex_imaginary_part` (std::optional<Expression> · 1 param) | `include/symmath/core/expression.hpp:664` | 1 | `/**` Retorna a parte imaginária de um Complex. |
| `symmath::complex_infinity` (Expression · 0 param) | `include/symmath/core/expression.hpp:799` | 1 | `/**` Cria um nó Extended de infinito complexo. |
| `symmath::complex_number` (Expression · 2 param) | `include/symmath/core/expression.hpp:633` | 1 | `/**` Cria um nó Complex com partes real e imaginária. |
| `symmath::complex_real_part` (std::optional<Expression> · 1 param) | `include/symmath/core/expression.hpp:658` | 1 | `/**` Retorna a parte real de um Complex. |
| `symmath::cond_and` (Expression · 1 param) | `include/symmath/core/expression.hpp:903` | 1 | `/**` Cria o relacional lógico nível expressão and. |
| `symmath::cond_equal` (Expression · 2 param) | `include/symmath/core/expression.hpp:868` | 1 | `/**` Cria o relacional nível expressão ==. |
| `symmath::cond_geq` (Expression · 2 param) | `include/symmath/core/expression.hpp:892` | 1 | `/**` Cria o relacional nível expressão >=. |
| `symmath::cond_greater` (Expression · 2 param) | `include/symmath/core/expression.hpp:886` | 1 | `/**` Cria o relacional nível expressão >. |
| `symmath::cond_leq` (Expression · 2 param) | `include/symmath/core/expression.hpp:898` | 1 | `/**` Cria o relacional nível expressão <=. |
| `symmath::cond_less` (Expression · 2 param) | `include/symmath/core/expression.hpp:880` | 1 | `/**` Cria o relacional nível expressão <. |
| `symmath::cond_not` (Expression · 1 param) | `include/symmath/core/expression.hpp:913` | 1 | `/**` Cria o relacional lógico nível expressão not. |
| `symmath::cond_not_equal` (Expression · 2 param) | `include/symmath/core/expression.hpp:874` | 1 | `/**` Cria o relacional nível expressão !=. |
| `symmath::cond_or` (Expression · 1 param) | `include/symmath/core/expression.hpp:908` | 1 | `/**` Cria o relacional lógico nível expressão or. |
| `symmath::condition_policy_name` (const char* · 1 param) | `include/symmath/core/assumptions.hpp:307` | 1 | `/**` Retorna o nome diagnóstico de uma ConditionPolicy. |
| `symmath::conjunction` (Assumptions · 2 param) | `include/symmath/core/assumptions.hpp:190` | 1 | `/**` Concatena duas coleções em uma nova coleção. |
| `symmath::constant` (Expression · 1 param) | `include/symmath/core/expression.hpp:627` | 1 | `/**` Cria um nó Constant com identidade textual sem valor numérico. |
| `symmath::cos` (Expression · 1 param) | `include/symmath/core/expression.hpp:1116` | 1 | `/**` Constrói o nó Fn cos sem avaliar. |
| `symmath::cosh` (Expression · 1 param) | `include/symmath/core/expression.hpp:1172` | 1 | `/**` Constrói o nó Fn cosh sem avaliar. |
| `symmath::coth` (Expression · 1 param) | `include/symmath/core/expression.hpp:1238` | 1 | `/**` Constrói coth(x) como cosh(x) * pow(sinh(x), -1). |
| `symmath::count_nodes` (std::size_t · 1 param) | `include/symmath/core/expression.hpp:1282` | 1 | `/**` Conta o número total de nós da floresta, raiz incluída. |
| `symmath::csc` (Expression · 1 param) | `include/symmath/core/expression.hpp:1220` | 1 | `/**` Constrói csc(x) como açúcar estrutural pow(sin(x), -1). |
| `symmath::csch` (Expression · 1 param) | `include/symmath/core/expression.hpp:1232` | 1 | `/**` Constrói csch(x) como açúcar estrutural pow(sinh(x), -1). |
| `symmath::custom_function` (Expression · 2 param) | `include/symmath/core/expression.hpp:824` | 1 | `/**` Cria um nó Fn de função definida pelo usuário. |
| `symmath::custom_function_name` (Identifier · 1 param) | `include/symmath/core/expression.hpp:842` | 1 | `/**` Retorna a identidade de uma função custom. |
| `symmath::decreasing_on` (Result<Assumption> · 3 param) | `include/symmath/core/assumptions.hpp:261` | 2 | `/**` Cria a hipótese de que f é decrescente em um intervalo. |
| `symmath::derivative_term` (Expression · 2 param) | `include/symmath/core/expression.hpp:955` | 2 | `/**` Cria um nó Derivative com função e ordens por variável. |
| `symmath::ei` (Expression · 1 param) | `include/symmath/core/expression.hpp:1152` | 1 | `/**` Constrói o nó Fn ei sem avaliar. |
| `symmath::equal` (Assumption · 2 param) | `include/symmath/core/assumptions.hpp:287` | 1 | `/**` Cria a hipótese de igualdade lhs == rhs. |
| `symmath::equivalent` (bool · 2 param) | `include/symmath/core/equivalence.hpp:40` | 1 | `/**` Testa equivalência matemática entre duas expressões. |
| `symmath::equivalent` (bool · 3 param) | `include/symmath/core/equivalence.hpp:48` | 2 | `/**` Testa equivalência matemática sob hipóteses declaradas. |
| `symmath::equivalent` (bool · 3 param) | `include/symmath/core/equivalence.hpp:57` | 2 | `/**` Testa equivalência matemática com orçamento explícito de trabalho. |
| `symmath::erf` (Expression · 1 param) | `include/symmath/core/expression.hpp:1197` | 1 | `/**` Constrói o nó Fn erf sem avaliar. |
| `symmath::error_of` ([[nodiscard]] inline const Error& · 1 param) | `include/symmath/core/error.hpp:64` | 7 | `/**` Extrai o erro de um Result de falha. |
| `symmath::error_of` ([[nodiscard]] inline const Error& · 1 param) | `include/symmath/core/error.hpp:78` | 5 | `/**` Extrai o erro de um MaybeResult de falha. |
| `symmath::estimate_footprint` (std::size_t · 1 param) | `include/symmath/core/complexity.hpp:53` | 1 | `/**` Estima a ocupação em bytes da representação de uma expressão. |
| `symmath::euler` (Expression · 0 param) | `include/symmath/core/constants.hpp:21` | 1 | `/**` Retorna o nó Constant "e", base do logaritmo natural. |
| `symmath::evaluate_cost` (long long · 2 param) | `include/symmath/core/complexity.hpp:45` | 1 | `/**` Avalia um critério de custo sobre uma expressão. |
| `symmath::even` (Result<Assumption> · 1 param) | `include/symmath/core/assumptions.hpp:224` | 1 | `/**` Cria a hipótese de paridade par para uma função abstrata. |
| `symmath::exp` (Expression · 1 param) | `include/symmath/core/expression.hpp:1126` | 1 | `/**` Constrói o nó Fn exp sem avaliar. |
| `symmath::expr_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1248` | 1 | `/**` Testa igualdade estrutural entre duas expressões. |
| `symmath::expression_from_numeric` (std::optional<Expression> · 1 param) | `include/symmath/core/numeric_core.hpp:49` | 1 | `/**` Converte um valor da facade de volta para expressão. |
| `symmath::expression_head` (NodeType · 1 param) | `include/symmath/core/expression.hpp:976` | 1 | `/**` Retorna o cabeçalho estrutural do nó, ou seja, seu tipo. |
| `symmath::extended_kind_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:59` | 1 | `/**` Retorna o nome diagnóstico de um ExtendedKind. |
| `symmath::extended_kind_of` (ExtendedKind · 1 param) | `include/symmath/core/expression.hpp:816` | 1 | `/**` Retorna a espécie de um nó Extended. |
| `symmath::failure_family_name` (const char* · 1 param) | `include/symmath/core/failure_matrix.hpp:396` | 1 | `/**` Retorna o nome diagnóstico de uma família de falha. |
| `symmath::failure_kind_name` (const char* · 1 param) | `include/symmath/core/failure.hpp:50` | 1 | `/**` Retorna o nome diagnóstico canônico de um FailureKind. |
| `symmath::failure_matrix_as_text` (std::string · 0 param) | `include/symmath/core/failure_matrix.hpp:409` | 1 | `/**` Formata a matriz inteira como texto humano, uma linha por entrada. |
| `symmath::failure_matrix_lookup` (const FailureMatrixEntry* · 1 param) | `include/symmath/core/failure_matrix.hpp:403` | 1 | `/**` Busca um literal canônico em todas as famílias. |
| `symmath::floor` (Expression · 1 param) | `include/symmath/core/expression.hpp:1202` | 1 | `/**` Constrói o nó Fn floor sem avaliar. |
| `symmath::fn_kind_name` (std::string_view · 1 param) | `include/symmath/core/expression.hpp:191` | 1 | `/**` Retorna o nome ASCII de um enumerador de função. |
| `symmath::fn_kind_of` (FnKind · 1 param) | `include/symmath/core/expression.hpp:178` | 1 | `/**` Converte um RelationKind de volta para o FnKind relacional (Ev*). |
| `symmath::fn_kind_of` (FnKind · 1 param) | `include/symmath/core/expression.hpp:185` | 1 | `/**` Converte um nome externo no enumerador do catálogo de funções. |
| `symmath::for_each_failure_matrix_entry` (std::size_t · 1 param) | `include/symmath/core/failure_matrix.hpp:416` | 9 | `/**` Itera somente leitura sobre a matriz chamando o callback por entrada. |
| `symmath::format` (std::string · 1 param) | `include/symmath/core/format.hpp:27` | 1 | `/**` Formata uma expressão como dump prefixado estável. |
| `symmath::format` (std::string · 1 param) | `include/symmath/core/format.hpp:34` | 1 | `/**` Formata uma hipótese como texto diagnosticável. |
| `symmath::format` (std::string · 1 param) | `include/symmath/core/format.hpp:40` | 1 | `/**` Formata uma coleção de hipóteses como conjunção textual. |
| `symmath::format_into` (std::size_t · 3 param) | `include/symmath/core/format.hpp:50` | 1 | `/**` Escreve a formatação de uma expressão em buffer do chamador sem alocar. |
| `symmath::format_into` (std::size_t · 3 param) | `include/symmath/core/format.hpp:60` | 1 | `/**` Escreve a formatação de hipóteses em buffer do chamador sem alocar. |
| `symmath::from_end` (Index · 1 param) | `include/symmath/core/index.hpp:64` | 4 | `/**` Cria um índice contado a partir do fim. |
| `symmath::function_of` (Result<Assumption> · 2 param) | `include/symmath/core/assumptions.hpp:269` | 1 | `/**` Cria a hipótese de que f é função da variável indicada. |
| `symmath::gamma` (Expression · 1 param) | `include/symmath/core/expression.hpp:1136` | 1 | `/**` Constrói o nó Fn gamma sem avaliar. |
| `symmath::gaussian_add` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:128` | 1 | `/**` Soma dois valores gaussianos. |
| `symmath::gaussian_collapsed_rational` (std::optional<Rational> · 1 param) | `include/symmath/core/gaussian_value.hpp:165` | 1 | `/**` Colapsa um valor gaussiano para Rational quando a parte imaginária é zero. |
| `symmath::gaussian_div` (std::optional<GaussianValue> · 2 param) | `include/symmath/core/gaussian_value.hpp:149` | 2 | `/**` Divide dois valores gaussianos por racionalização exata. |
| `symmath::gaussian_mul` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:142` | 1 | `/**` Multiplica dois valores gaussianos. |
| `symmath::gaussian_neg` (GaussianValue · 1 param) | `include/symmath/core/gaussian_value.hpp:121` | 1 | `/**` Nega um valor gaussiano. |
| `symmath::gaussian_pow` (std::optional<GaussianValue> · 2 param) | `include/symmath/core/gaussian_value.hpp:157` | 2 | `/**` Eleva um valor gaussiano a potência inteira. |
| `symmath::gaussian_sub` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:135` | 1 | `/**` Subtrai dois valores gaussianos. |
| `symmath::gaussian_to_double` (std::optional<double> · 1 param) | `include/symmath/core/gaussian_value.hpp:171` | 1 | `/**` Converte um valor gaussiano para double quando colapsa para Rational em alcance. |
| `symmath::gaussian_value` (GaussianValue · 2 param) | `include/symmath/core/gaussian_value.hpp:114` | 1 | `/**` Cria um valor gaussiano a partir das partes reais. |
| `symmath::greater` (Assumption · 2 param) | `include/symmath/core/assumptions.hpp:275` | 1 | `/**` Cria a hipótese de desigualdade estrita lhs > rhs. |
| `symmath::hash_integer` (std::size_t · 1 param) | `include/symmath/core/integer.hpp:456` | 1 | `/**` Calcula o hash de um inteiro. |
| `symmath::head` (Head · 1 param) | `include/symmath/core/head.hpp:84` | 1 | `/**` Retorna o cabeçalho extensível de qualquer expressão. |
| `symmath::head_kind_name` (std::string_view · 1 param) | `include/symmath/core/head.hpp:91` | 1 | `/**` Retorna o nome diagnóstico de um HeadKind. |
| `symmath::hold` (Expression · 2 param) | `include/symmath/core/expression.hpp:749` | 1 | `/**` Cria um nó Hold com o modo de segurança indicado. |
| `symmath::hold_kind_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:742` | 1 | `/**` Retorna o nome diagnóstico de um HoldKind. |
| `symmath::hold_kind_of` (HoldKind · 1 param) | `include/symmath/core/expression.hpp:755` | 1 | `/**` Retorna o modo de um nó Hold. |
| `symmath::identifier_text` (std::string_view · 1 param) | `include/symmath/core/identifier.hpp:111` | 1 | `/**` Retorna o texto diagnóstico do identificador. |
| `symmath::igcd` (Integer · 2 param) | `include/symmath/core/rational_value.hpp:163` | 1 | `/**` Calcula o máximo divisor comum de dois inteiros. |
| `symmath::imaginary_unit` (Expression · 0 param) | `include/symmath/core/constants.hpp:26` | 1 | `/**` Retorna o nó Constant "I", a unidade imaginária. |
| `symmath::inactive` (Expression · 1 param) | `include/symmath/core/expression.hpp:855` | 1 | `/**` Cria um nó Inactive que nunca avalia seu conteúdo. |
| `symmath::increasing_on` (Result<Assumption> · 3 param) | `include/symmath/core/assumptions.hpp:252` | 2 | `/**` Cria a hipótese de que f é crescente em um intervalo. |
| `symmath::indeterminate` (Expression · 0 param) | `include/symmath/core/expression.hpp:804` | 1 | `/**` Cria um nó Extended de valor indeterminado. |
| `symmath::index_equal` (bool · 2 param) | `include/symmath/core/index.hpp:89` | 1 | `/**` Testa igualdade estrutural entre índices. |
| `symmath::index_kind_name` (const char* · 1 param) | `include/symmath/core/index.hpp:41` | 1 | `/**` Retorna o nome diagnóstico de um IndexKind. |
| `symmath::injective` (Result<Assumption> · 2 param) | `include/symmath/core/assumptions.hpp:244` | 1 | `/**` Cria a hipótese de injetividade de f em um domínio. |
| `symmath::integer` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:208` | 1 | `/**` Cria a hipótese de que n é inteiro. |
| `symmath::interval_order_valid` (bool · 2 param) | `include/symmath/core/interval.hpp:144` | 1 | `/**` Testa se a ordem dos limites é válida. |
| `symmath::interval_refusal_name` (const char* · 1 param) | `include/symmath/core/interval.hpp:30` | 1 | `/**` Retorna o nome diagnóstico de um IntervalRefusal. |
| `symmath::invariant_violation` (const char* · 1 param) | `include/symmath/core/node_invariants.hpp:27` | 1 | `/**` Retorna o nome do problema encontrado, ou nullptr quando válido. |
| `symmath::is_approximate` (bool · 1 param) | `include/symmath/core/expression.hpp:645` | 1 | `/**` Testa se a expressão é um nó Numeric. |
| `symmath::is_complex_number` (bool · 1 param) | `include/symmath/core/expression.hpp:670` | 1 | `/**` Testa se a expressão é um nó Complex. |
| `symmath::is_conditional` (bool · 1 param) | `include/symmath/core/expression.hpp:919` | 1 | `/**` Testa se a expressão é um relacional ou lógico nível expressão. |
| `symmath::is_constant_named` (bool · 2 param) | `include/symmath/core/constants.hpp:34` | 1 | `/**` Testa se o nó é Constant com exatamente o nome textual informado. |
| `symmath::is_custom_function` (bool · 1 param) | `include/symmath/core/expression.hpp:836` | 1 | `/**` Testa se a expressão é um nó Fn de função custom. |
| `symmath::is_derivative` (bool · 1 param) | `include/symmath/core/expression.hpp:962` | 1 | `/**` Testa se a expressão é um nó Derivative. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1255` | 1 | `/**` Testa igualdade estrutural entre duas expressões. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1262` | 1 | `/**` Testa igualdade estrutural entre um optional e uma expressão. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1269` | 1 | `/**` Testa igualdade estrutural entre uma expressão e um optional. |
| `symmath::is_equal` (bool · 2 param) | `include/symmath/core/expression.hpp:1276` | 1 | `/**` Testa igualdade estrutural entre dois optionais. |
| `symmath::is_extended` (bool · 1 param) | `include/symmath/core/expression.hpp:810` | 1 | `/**` Testa se a expressão é um nó Extended. |
| `symmath::is_failure` (bool · 1 param) | `include/symmath/core/failure.hpp:57` | 1 | `/**` Testa se um FailureKind representa falha. |
| `symmath::is_held` (bool · 1 param) | `include/symmath/core/expression.hpp:761` | 1 | `/**` Testa se a expressão é um nó Hold. |
| `symmath::is_inactive` (bool · 1 param) | `include/symmath/core/expression.hpp:861` | 1 | `/**` Testa se a expressão é um nó Inactive. |
| `symmath::is_list` (bool · 1 param) | `include/symmath/core/expression.hpp:778` | 1 | `/**` Testa se a expressão é um nó List. |
| `symmath::is_piecewise` (bool · 1 param) | `include/symmath/core/expression.hpp:947` | 1 | `/**` Testa se a expressão é um nó Piecewise. |
| `symmath::is_reserved_function_name` (bool · 1 param) | `include/symmath/core/expression.hpp:830` | 1 | `/**` Testa se um nome é reservado ou pertence ao catálogo nativo. |
| `symmath::is_root_object` (bool · 1 param) | `include/symmath/core/expression.hpp:932` | 1 | `/**` Testa se a expressão é um nó RootOf. |
| `symmath::is_symbol` (bool · 1 param) | `include/symmath/core/symbol.hpp:18` | 1 | `/**` Testa se a expressão é um nó Symbol. |
| `symmath::join` (std::string · 2 param) | `include/symmath/core/format.hpp:68` | 2 | `/**` Concatena os dumps de várias expressões com um separador. |
| `symmath::lambda` (Expression · 2 param) | `include/symmath/core/expression.hpp:725` | 1 | `/**` Cria um termo lambda com parâmetros e corpo. |
| `symmath::leaf_count_cost` (ComplexityFunction · 0 param) | `include/symmath/core/complexity.hpp:27` | 1 | `/**` Retorna o critério de custo pela contagem de folhas. |
| `symmath::less` (Assumption · 2 param) | `include/symmath/core/assumptions.hpp:281` | 1 | `/**` Cria a hipótese de desigualdade estrita lhs < rhs. |
| `symmath::list` (Expression · 1 param) | `include/symmath/core/expression.hpp:767` | 1 | `/**` Cria um nó List a partir de uma lista de inicialização. |
| `symmath::list` (Expression · 1 param) | `include/symmath/core/expression.hpp:772` | 1 | `/**` Cria um nó List a partir de um vetor. |
| `symmath::log` (Expression · 1 param) | `include/symmath/core/expression.hpp:1131` | 1 | `/**` Constrói o nó Fn log sem avaliar. |
| `symmath::machine_decimal_digits` (std::size_t · 0 param) | `include/symmath/core/machine_precision.hpp:74` | 1 | `/**` Retorna os dígitos decimais distinguíveis da configuração. |
| `symmath::machine_default_tolerance` (double · 0 param) | `include/symmath/core/machine_precision.hpp:84` | 1 | `/**` Retorna a tolerância default do mundo aproximado derivada da configuração. |
| `symmath::machine_eps` (double · 0 param) | `include/symmath/core/machine_precision.hpp:69` | 1 | `/**` Retorna o epsilon da máquina da configuração corrente. |
| `symmath::machine_power_of_ten` (double · 1 param) | `include/symmath/core/machine_precision.hpp:90` | 1 | `/**` Retorna potência de dez exata por tabela de literais. |
| `symmath::machine_precision` (const MachinePrecision& · 0 param) | `include/symmath/core/machine_precision.hpp:55` | 1 | `/**` Retorna a configuração global de precisão. |
| `symmath::machine_precision_from_ieee` (MachinePrecision · 2 param) | `include/symmath/core/machine_precision.hpp:49` | 1 | `/**` Declara uma precisão de formato IEEE. |
| `symmath::machine_precision_measure_binary64` (MachinePrecision · 0 param) | `include/symmath/core/machine_precision.hpp:41` | 1 | `/**` Mede a precisão do double do host real. |
| `symmath::machine_working_digits` (long long · 0 param) | `include/symmath/core/machine_precision.hpp:79` | 1 | `/**` Retorna os dígitos decimais garantidos pela mantissa. |
| `symmath::make_add` (Expression · 1 param) | `include/symmath/core/expression.hpp:701` | 1 | `/**` Cria um nó Add sobre os termos dados, sem simplificação. |
| `symmath::make_fn` (Expression · 2 param) | `include/symmath/core/expression.hpp:718` | 1 | `/**` Cria um nó Fn com enumerador e argumentos dados, sem validar aridade. |
| `symmath::make_mul` (Expression · 1 param) | `include/symmath/core/expression.hpp:706` | 1 | `/**` Cria um nó Mul sobre os fatores dados, sem simplificação. |
| `symmath::make_pow` (Expression · 2 param) | `include/symmath/core/expression.hpp:712` | 1 | `/**` Cria um nó Pow com exatamente dois operandos, sem validar domínio. |
| `symmath::mul` (Expression · 1 param) | `include/symmath/core/expression.hpp:987` | 1 | `/**` Cria um nó Mul a partir de uma lista de inicialização. |
| `symmath::negative_infinity` (Expression · 0 param) | `include/symmath/core/expression.hpp:795` | 1 | `/**` Cria um nó Extended de infinito negativo. |
| `symmath::node_category` (NodeCategory · 1 param) | `include/symmath/core/expression.hpp:81` | 1 | `/**` Classifica um NodeType na sua categoria de tratamento (segunda camada). |
| `symmath::node_category_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:88` | 1 | `/**` Retorna o nome diagnóstico de um NodeCategory. |
| `symmath::node_count_cost` (ComplexityFunction · 0 param) | `include/symmath/core/complexity.hpp:22` | 1 | `/**` Retorna o critério de custo pela contagem de nós. |
| `symmath::node_invariants_hold` (bool · 1 param) | `include/symmath/core/node_invariants.hpp:20` | 1 | `/**` Testa se o nó respeita as aridades e identidades exigidas por sua espécie. |
| `symmath::node_type_name` (const char* · 1 param) | `include/symmath/core/expression.hpp:66` | 1 | `/**` Retorna o nome diagnóstico de um NodeType. |
| `symmath::nonzero` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:218` | 1 | `/**` Cria a hipótese de que x é não nulo. |
| `symmath::number` (Expression · 1 param) | `include/symmath/core/expression.hpp:676` | 1 | `/**` Cria um nó Rational inteiro a partir de um long long. |
| `symmath::number` (Expression · 1 param) | `include/symmath/core/expression.hpp:688` | 1 | `/**` Cria um nó Rational a partir de um Integer arbitrário. |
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
| `symmath::numeric_value_of` (Numeric · 1 param) | `include/symmath/core/expression.hpp:651` | 1 | `/**` Retorna o valor Numeric de uma expressão aproximada. |
| `symmath::odd` (Result<Assumption> · 1 param) | `include/symmath/core/assumptions.hpp:230` | 1 | `/**` Cria a hipótese de paridade ímpar para uma função abstrata. |
| `symmath::ok` ([[nodiscard]] inline bool · 1 param) | `include/symmath/core/error.hpp:43` | 4 | `/**` Testa se um Result contém o valor. |
| `symmath::ok` ([[nodiscard]] inline bool · 1 param) | `include/symmath/core/error.hpp:53` | 4 | `/**` Testa se um MaybeResult contém o canal de verificação. |
| `symmath::operator!=` (bool · 2 param) | `include/symmath/core/expression.hpp:398` | 4 | `/**` Testa diferença de handle por ponteiro armazenado. |
| `symmath::operator&&` (Assumptions · 2 param) | `include/symmath/core/assumptions.hpp:197` | 1 | `/**` Concatena duas coleções em uma nova coleção. |
| `symmath::operator*` (Expression · 2 param) | `include/symmath/core/expression.hpp:1019` | 1 | `/**` Cria um nó Mul com dois operandos. |
| `symmath::operator*` (Expression · 2 param) | `include/symmath/core/expression.hpp:1087` | 1 | `/**` Cria produto entre uma expressão e um long long. |
| `symmath::operator+` (Expression · 1 param) | `include/symmath/core/expression.hpp:995` | 1 | `/**` Retorna a própria expressão sem construir novo nó. |
| `symmath::operator+` (Expression · 2 param) | `include/symmath/core/expression.hpp:1007` | 1 | `/**` Cria um nó Add com dois operandos. |
| `symmath::operator+` (Expression · 2 param) | `include/symmath/core/expression.hpp:1075` | 1 | `/**` Cria soma entre uma expressão e um long long. |
| `symmath::operator-` (Expression · 1 param) | `include/symmath/core/expression.hpp:1001` | 1 | `/**` Cria o negativo de uma expressão como produto por -1. |
| `symmath::operator-` (Expression · 2 param) | `include/symmath/core/expression.hpp:1013` | 1 | `/**` Cria um nó Add de a e o negativo de b. |
| `symmath::operator-` (Expression · 2 param) | `include/symmath/core/expression.hpp:1081` | 1 | `/**` Cria subtração entre uma expressão e um long long. |
| `symmath::operator/` (Expression · 2 param) | `include/symmath/core/expression.hpp:1025` | 1 | `/**` Cria a razão de dois operandos como produto por potência inversa. |
| `symmath::operator/` (Expression · 2 param) | `include/symmath/core/expression.hpp:1093` | 1 | `/**` Cria razão entre uma expressão e um long long. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/expression.hpp:1292` | 1 | `/**` Imprime a expressão via o formatador único, em dump prefixado estável. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/format.hpp:81` | 1 | `/**` Imprime uma expressão via o formatador único. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/integer.hpp:448` | 1 | `/**` Imprime o inteiro decimal em um stream. |
| `symmath::operator<<` (std::ostream& · 2 param) | `include/symmath/core/rational_value.hpp:174` | 1 | `/**` Imprime o racional como inteiro ou fração. |
| `symmath::operator==` (bool · 2 param) | `include/symmath/core/expression.hpp:388` | 4 | `/**` Testa identidade de handle por ponteiro armazenado. |
| `symmath::operator==` (bool · 2 param) | `include/symmath/core/expression.hpp:407` | 2 | `/**` Testa se o handle não é nulo. |
| `symmath::operator^` (Expression · 2 param) | `include/symmath/core/expression.hpp:1031` | 1 | `/**` Cria um nó Pow com base e expoente dados. |
| `symmath::operator^` (Expression · 2 param) | `include/symmath/core/expression.hpp:1099` | 1 | `/**` Cria uma potência entre uma expressão e um long long. |
| `symmath::operator^` (Expression · 2 param) | `include/symmath/core/expression.hpp:1105` | 1 | `/**` Cria uma potência entre um long long e uma expressão. |
| `symmath::order_result_name` (const char* · 1 param) | `include/symmath/core/equivalence.hpp:69` | 1 | `/**` Retorna o nome diagnóstico de um OrderResult. |
| `symmath::periodic` (Result<Assumption> · 2 param) | `include/symmath/core/assumptions.hpp:237` | 1 | `/**` Cria a hipótese de periodicidade para uma função abstrata. |
| `symmath::pi` (Expression · 0 param) | `include/symmath/core/constants.hpp:16` | 1 | `/**` Retorna o nó Constant "pi". |
| `symmath::piecewise` (Expression · 2 param) | `include/symmath/core/expression.hpp:940` | 2 | `/**` Cria um nó Piecewise com pares condição/valor e valor padrão opcional. |
| `symmath::position` (Index · 1 param) | `include/symmath/core/index.hpp:54` | 4 | `/**` Cria um índice pela posição n-ésima, base 1. |
| `symmath::positive` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:213` | 1 | `/**` Cria a hipótese de que x é positivo. |
| `symmath::positive_infinity` (Expression · 0 param) | `include/symmath/core/expression.hpp:791` | 1 | `/**` Cria um nó Extended de infinito positivo. |
| `symmath::pow` (Expression · 2 param) | `include/symmath/core/expression.hpp:1038` | 1 | `/**` Cria um nó Pow com base e expoente dados. |
| `symmath::pow` (Expression · 2 param) | `include/symmath/core/expression.hpp:1044` | 1 | `/**` Cria um nó Pow com expoente inteiro pequeno. |
| `symmath::predicate_kind_name` (const char* · 1 param) | `include/symmath/core/assumptions.hpp:47` | 1 | `/**` Retorna o nome diagnóstico de um PredicateKind. |
| `symmath::proof_origin_name` (const char* · 1 param) | `include/symmath/core/proof_origin.hpp:48` | 1 | `/**` Retorna o literal canônico ASCII da origem de validação. |
| `symmath::rational` (Expression · 2 param) | `include/symmath/core/expression.hpp:683` | 1 | `/**` Cria um nó Rational exato normalizado. |
| `symmath::rational` (Expression · 2 param) | `include/symmath/core/expression.hpp:695` | 1 | `/**` Cria um nó Rational exato a partir de numerador e denominador arbitrários. |
| `symmath::real` (Assumption · 1 param) | `include/symmath/core/assumptions.hpp:203` | 1 | `/**` Cria a hipótese de que x é real. |
| `symmath::rebuild` (Expression · 2 param) | `include/symmath/core/expression.hpp:786` | 1 | `/**` Constrói um nó novo a partir de head e argumentos. |
| `symmath::recognize_rational` (RationalRecognition · 3 param) | `include/symmath/core/numeric_facade.hpp:196` | 2 | `/**` Reconhece o melhor representante racional de um valor dentro de tolerância. |
| `symmath::reject` ([[noreturn]] void · 1 param) | `include/symmath/core/trap.hpp:26` | 1 | `/**` Reporta entrada inválida e encerra sem retornar. |
| `symmath::reject` ([[noreturn]] void · 1 param) | `include/symmath/core/trap.hpp:32` | 1 | `/**` Reporta entrada inválida e encerra sem retornar. |
| `symmath::reject_overflow` ([[noreturn]] void · 1 param) | `include/symmath/core/trap.hpp:39` | 1 | `/**` Reporta magnitude fora do intervalo e encerra sem retornar. |
| `symmath::relation_kind_of` (std::optional<RelationKind> · 1 param) | `include/symmath/core/expression.hpp:171` | 1 | `/**` Projeta um FnKind relacional/logico (Ev*) para RelationKind. |
| `symmath::root_of` (Expression · 2 param) | `include/symmath/core/expression.hpp:926` | 1 | `/**` Cria um nó RootOf para a k-ésima raiz de um polinômio. |
| `symmath::sec` (Expression · 1 param) | `include/symmath/core/expression.hpp:1214` | 1 | `/**` Constrói sec(x) como açúcar estrutural pow(cos(x), -1). |
| `symmath::sech` (Expression · 1 param) | `include/symmath/core/expression.hpp:1226` | 1 | `/**` Constrói sech(x) como açúcar estrutural pow(cosh(x), -1). |
| `symmath::set_machine_precision` (void · 1 param) | `include/symmath/core/machine_precision.hpp:61` | 1 | `/**` Define a configuração global de precisão. |
| `symmath::si` (Expression · 1 param) | `include/symmath/core/expression.hpp:1147` | 1 | `/**` Constrói o nó Fn si sem avaliar. |
| `symmath::sign` (Expression · 1 param) | `include/symmath/core/expression.hpp:1207` | 1 | `/**` Constrói o nó Fn sign sem avaliar. |
| `symmath::sin` (Expression · 1 param) | `include/symmath/core/expression.hpp:1111` | 1 | `/**` Constrói o nó Fn sin sem avaliar. |
| `symmath::sinh` (Expression · 1 param) | `include/symmath/core/expression.hpp:1167` | 1 | `/**` Constrói o nó Fn sinh sem avaliar. |
| `symmath::span` (Index · 2 param) | `include/symmath/core/index.hpp:79` | 3 | `/**` Cria um índice de intervalo inclusivo. |
| `symmath::sqrt` (Expression · 1 param) | `include/symmath/core/expression.hpp:1162` | 1 | `/**` Constrói sqrt(x) como pow(x, 1/2). |
| `symmath::structural_less` (bool · 2 param) | `include/symmath/core/equivalence.hpp:94` | 1 | `/**` Testa se left precede right na ordem estrutural total. |
| `symmath::structural_order` (int · 2 param) | `include/symmath/core/equivalence.hpp:86` | 1 | `/**` Compara duas árvores por ordem estrutural total determinística. |
| `symmath::symbol` (Expression · 1 param) | `include/symmath/core/expression.hpp:617` | 1 | `/**` Cria um nó Symbol a partir de texto. |
| `symmath::symbol` (Expression · 1 param) | `include/symmath/core/expression.hpp:622` | 1 | `/**` Cria um nó Symbol a partir de um token atômico. |
| `symmath::symbol_of` (Identifier · 1 param) | `include/symmath/core/symbol.hpp:27` | 1 | `/**` Retorna a identidade do símbolo. |
| `symmath::tan` (Expression · 1 param) | `include/symmath/core/expression.hpp:1121` | 1 | `/**` Constrói o nó Fn tan sem avaliar. |
| `symmath::tanh` (Expression · 1 param) | `include/symmath/core/expression.hpp:1177` | 1 | `/**` Constrói o nó Fn tanh sem avaliar. |
| `symmath::value_of` ([[nodiscard]] inline const T& · 1 param) | `include/symmath/core/error.hpp:90` | 5 | `/**` Extrai o valor de um Result de sucesso. |
| `symmath::with_penalty` (ComplexityFunction · 2 param) | `include/symmath/core/complexity.hpp:35` | 2 | `/**` Combina um critério base com uma penalidade aditiva. |

## Internal (423)

| Funcao | Local | Linhas | Doc |
|---|---|---:|---|
| `Assumptions::Assumptions` (— · 1 param) | `src/core/assumptions.cpp:337` | 1 | `//`  |
| `Assumptions::Assumptions` (— · 1 param) | `src/core/assumptions.cpp:339` | 1 | ⚠️ **sem doc** |
| `Assumptions::has_decreasing` (bool · 1 param) | `src/core/assumptions.cpp:140` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_equal` (bool · 2 param) | `src/core/assumptions.cpp:161` | 6 | ⚠️ **sem doc** |
| `Assumptions::has_even` (bool · 1 param) | `src/core/assumptions.cpp:118` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_function_of` (bool · 2 param) | `src/core/assumptions.cpp:148` | 9 | `//` [DIFF-OP] Canal de dependência DECLARADA ('y=function(x)' da ponte sessão→lib cai aqui via |
| `Assumptions::has_increasing` (bool · 1 param) | `src/core/assumptions.cpp:135` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_injective` (bool · 1 param) | `src/core/assumptions.cpp:130` | 4 | `//` [DEC-33 O1] Consultas no MESMO padrão de has_even/has_odd (matching por token fn_identity ou |
| `Assumptions::has_integer` (bool · 1 param) | `src/core/assumptions.cpp:52` | 5 | ⚠️ **sem doc** |
| `Assumptions::has_negative` (bool · 1 param) | `src/core/assumptions.cpp:71` | 12 | ⚠️ **sem doc** |
| `Assumptions::has_nonzero` (bool · 1 param) | `src/core/assumptions.cpp:84` | 8 | ⚠️ **sem doc** |
| `Assumptions::has_odd` (bool · 1 param) | `src/core/assumptions.cpp:123` | 4 | ⚠️ **sem doc** |
| `Assumptions::has_positive` (bool · 1 param) | `src/core/assumptions.cpp:61` | 9 | `//` COR-07: inferencia Sound e trivial embutida na consulta — greater(x, c) com c racional |
| `Assumptions::has_real` (bool · 1 param) | `src/core/assumptions.cpp:43` | 8 | ⚠️ **sem doc** |
| `Assumptions::implies_positive` (bool · 1 param) | `src/core/assumptions.cpp:159` | 1 | `//` Sem motor generalizado: apenas declaracao direta + a unica regra sound de COR-07. |
| `Assumptions::with` (Assumptions · 1 param) | `src/core/assumptions.cpp:37` | 5 | ⚠️ **sem doc** |
| `Expression::Expression` (— · 1 param) | `src/core/expression.cpp:484` | 1 | `//` [ROM-01 C] Construtor NodePtr fora de linha. |
| `Expression::Expression` (— · 1 param) | `src/core/expression.cpp:485` | 1 | ⚠️ **sem doc** |
| `Expression::Expression` (— · 1 param) | `src/core/expression.cpp:486` | 1 | ⚠️ **sem doc** |
| `Expression::args` (std::vector<Expression> · 0 param) | `src/core/expression.cpp:468` | 8 | ⚠️ **sem doc** |
| `Expression::fn_kind` (FnKind · 0 param) | `src/core/expression.cpp:437` | 4 | ⚠️ **sem doc** |
| `Expression::rational_value` (Rational · 0 param) | `src/core/expression.cpp:427` | 4 | `//` Acessores defensivos delegam aos try_* (portão por tipo único): Rational{} / Identifier{} / |
| `Expression::symbol_identity` (Identifier · 0 param) | `src/core/expression.cpp:432` | 4 | ⚠️ **sem doc** |
| `Expression::try_fn_kind` (std::optional<FnKind> · 0 param) | `src/core/expression.cpp:454` | 4 | ⚠️ **sem doc** |
| `Expression::try_numeric_payload` (std::optional<double> · 0 param) | `src/core/expression.cpp:461` | 6 | `//` [B2] Mesma disciplina dos tres irmaos defensivos: presenca == "o no é desse tipo". |
| `Expression::try_rational` (std::optional<Rational> · 0 param) | `src/core/expression.cpp:442` | 4 | ⚠️ **sem doc** |
| `Expression::try_symbol_identity` (std::optional<Identifier> · 0 param) | `src/core/expression.cpp:447` | 6 | ⚠️ **sem doc** |
| `Expression::type` (NodeType · 0 param) | `src/core/expression.cpp:416` | 7 | ⚠️ **sem doc** |
| `Expression::~Expression` (— · 0 param) | `src/core/expression.cpp:482` | 1 | `//` [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho. |
| `GaussianValue::GaussianValue` (— · 1 param) | `src/core/gaussian_value.cpp:11` | 1 | ⚠️ **sem doc** |
| `GaussianValue::GaussianValue` (— · 1 param) | `src/core/gaussian_value.cpp:12` | 1 | ⚠️ **sem doc** |
| `GaussianValue::~GaussianValue` (— · 0 param) | `src/core/gaussian_value.cpp:10` | 1 | ⚠️ **sem doc** |
| `Head::functional` (Head · 1 param) | `src/core/head.cpp:23` | 6 | ⚠️ **sem doc** |
| `Head::functional_term` (Expression · 0 param) | `src/core/head.cpp:38` | 3 | ⚠️ **sem doc** |
| `Head::structural` (Head · 1 param) | `src/core/head.cpp:9` | 6 | ⚠️ **sem doc** |
| `Head::structural_type` (NodeType · 0 param) | `src/core/head.cpp:30` | 3 | ⚠️ **sem doc** |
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
| `Integer::divmod` (IntegerDivision · 1 param) | `src/core/integer.cpp:508` | 58 | ⚠️ **sem doc** |
| `Integer::fits_long_long` (bool · 0 param) | `src/core/integer.cpp:357` | 11 | ⚠️ **sem doc** |
| `Integer::from_decimal` (Integer · 1 param) | `src/core/integer.cpp:322` | 21 | ⚠️ **sem doc** |
| `Integer::is_negative` (bool · 0 param) | `src/core/integer.cpp:692` | 1 | ⚠️ **sem doc** |
| `Integer::is_zero` (bool · 0 param) | `src/core/integer.cpp:690` | 1 | ⚠️ **sem doc** |
| `Integer::limbs` (std::size_t · 0 param) | `src/core/integer.cpp:694` | 1 | ⚠️ **sem doc** |
| `Integer::pow` (Integer · 1 param) | `src/core/integer.cpp:571` | 11 | ⚠️ **sem doc** |
| `Integer::sign` (int · 0 param) | `src/core/integer.cpp:344` | 1 | ⚠️ **sem doc** |
| `Integer::to_decimal` (std::string · 0 param) | `src/core/integer.cpp:592` | 53 | ⚠️ **sem doc** |
| `Integer::to_long_long` (long long · 0 param) | `src/core/integer.cpp:369` | 12 | ⚠️ **sem doc** |
| `Integer::~Integer` (— · 0 param) | `src/core/integer.cpp:298` | 1 | `//` [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho. |
| `Limbs::Limbs` (— · 2 param) | `src/core/integer.cpp:18` | 1 | `//` Contratos idênticos ao vector anterior: at() LANÇA std::out_of_range fora do bound; resize só |
| `Limbs::Limbs` (— · 1 param) | `src/core/integer.cpp:48` | 19 | ⚠️ **sem doc** |
| `Limbs::Limbs` (— · 1 param) | `src/core/integer.cpp:68` | 12 | ⚠️ **sem doc** |
| `Limbs::at` (std::uint32_t& · 1 param) | `src/core/integer.cpp:141` | 6 | ⚠️ **sem doc** |
| `Limbs::at` (const std::uint32_t& · 1 param) | `src/core/integer.cpp:148` | 4 | ⚠️ **sem doc** |
| `Limbs::back` (std::uint32_t · 0 param) | `src/core/integer.cpp:153` | 1 | ⚠️ **sem doc** |
| `Limbs::begin` (const std::uint32_t* · 0 param) | `src/core/integer.cpp:678` | 1 | ⚠️ **sem doc** |
| `Limbs::begin` (std::uint32_t* · 0 param) | `src/core/integer.cpp:680` | 1 | ⚠️ **sem doc** |
| `Limbs::clear_sign` (void · 0 param) | `src/core/integer.cpp:676` | 1 | ⚠️ **sem doc** |
| `Limbs::data` (std::uint32_t* · 0 param) | `src/core/integer.cpp:686` | 1 | ⚠️ **sem doc** |
| `Limbs::data` (const std::uint32_t* · 0 param) | `src/core/integer.cpp:688` | 1 | ⚠️ **sem doc** |
| `Limbs::discard_heap` (void · 0 param) | `src/core/integer.cpp:22` | 5 | ⚠️ **sem doc** |
| `Limbs::empty` (bool · 0 param) | `src/core/integer.cpp:664` | 1 | ⚠️ **sem doc** |
| `Limbs::end` (const std::uint32_t* · 0 param) | `src/core/integer.cpp:682` | 1 | ⚠️ **sem doc** |
| `Limbs::end` (std::uint32_t* · 0 param) | `src/core/integer.cpp:684` | 1 | ⚠️ **sem doc** |
| `Limbs::grow_to` (void · 1 param) | `src/core/integer.cpp:28` | 19 | ⚠️ **sem doc** |
| `Limbs::pop_back` (void · 0 param) | `src/core/integer.cpp:155` | 4 | ⚠️ **sem doc** |
| `Limbs::push_back` (void · 1 param) | `src/core/integer.cpp:160` | 5 | ⚠️ **sem doc** |
| `Limbs::resize` (void · 2 param) | `src/core/integer.cpp:166` | 6 | ⚠️ **sem doc** |
| `Limbs::set_negative` (void · 1 param) | `src/core/integer.cpp:674` | 1 | ⚠️ **sem doc** |
| `Limbs::size` (std::size_t · 0 param) | `src/core/integer.cpp:666` | 1 | ⚠️ **sem doc** |
| `Limbs::~Limbs` (— · 0 param) | `src/core/integer.cpp:20` | 1 | ⚠️ **sem doc** |
| `Node::Node` (— · 1 param) | `src/core/expression.cpp:314` | 3 | ⚠️ **sem doc** |
| `Node::Node` (— · 1 param) | `src/core/expression.cpp:318` | 36 | ⚠️ **sem doc** |
| `Node::Node` (— · 1 param) | `src/core/expression.cpp:355` | 36 | ⚠️ **sem doc** |
| `Node::~Node` (— · 0 param) | `src/core/expression.cpp:392` | 23 | ⚠️ **sem doc** |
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
| `Rational::Rational` (— · 1 param) | `src/core/rational_value.cpp:12` | 1 | ⚠️ **sem doc** |
| `Rational::Rational` (— · 1 param) | `src/core/rational_value.cpp:13` | 1 | ⚠️ **sem doc** |
| `Rational::Rational` (— · 2 param) | `src/core/rational_value.cpp:41` | 17 | ⚠️ **sem doc** |
| `Rational::denominator` (const Integer& · 0 param) | `src/core/rational_value.cpp:80` | 1 | ⚠️ **sem doc** |
| `Rational::is_integer` (bool · 0 param) | `src/core/rational_value.cpp:26` | 1 | ⚠️ **sem doc** |
| `Rational::is_negative` (bool · 0 param) | `src/core/rational_value.cpp:25` | 1 | ⚠️ **sem doc** |
| `Rational::is_one` (bool · 0 param) | `src/core/rational_value.cpp:22` | 3 | ⚠️ **sem doc** |
| `Rational::is_zero` (bool · 0 param) | `src/core/rational_value.cpp:21` | 1 | ⚠️ **sem doc** |
| `Rational::numerator` (const Integer& · 0 param) | `src/core/rational_value.cpp:78` | 1 | ⚠️ **sem doc** |
| `Rational::sign` (int · 0 param) | `src/core/rational_value.cpp:27` | 1 | ⚠️ **sem doc** |
| `Rational::~Rational` (— · 0 param) | `src/core/rational_value.cpp:11` | 1 | `//` [ROM-01] Definicoes fora de linha dos membros especiais declarados no cabecalho. |
| `RationalInterval::add` (RationalInterval · 1 param) | `src/core/interval.cpp:49` | 8 | ⚠️ **sem doc** |
| `RationalInterval::build` (std::optional<RationalInterval> · 2 param) | `src/core/interval.cpp:39` | 7 | ⚠️ **sem doc** |
| `RationalInterval::contains` (bool · 1 param) | `src/core/interval.cpp:144` | 3 | ⚠️ **sem doc** |
| `RationalInterval::disjoint` (bool · 1 param) | `src/core/interval.cpp:129` | 4 | ⚠️ **sem doc** |
| `RationalInterval::div` (std::optional<RationalInterval> · 1 param) | `src/core/interval.cpp:107` | 11 | ⚠️ **sem doc** |
| `RationalInterval::intersection` (std::optional<RationalInterval> · 1 param) | `src/core/interval.cpp:136` | 7 | ⚠️ **sem doc** |
| `RationalInterval::mul` (RationalInterval · 1 param) | `src/core/interval.cpp:69` | 15 | ⚠️ **sem doc** |
| `RationalInterval::neg` (RationalInterval · 0 param) | `src/core/interval.cpp:58` | 6 | ⚠️ **sem doc** |
| `RationalInterval::overlaps` (bool · 1 param) | `src/core/interval.cpp:134` | 1 | ⚠️ **sem doc** |
| `RationalInterval::pow` (std::optional<RationalInterval> · 1 param) | `src/core/interval.cpp:92` | 14 | ⚠️ **sem doc** |
| `RationalInterval::scale` (RationalInterval · 1 param) | `src/core/interval.cpp:85` | 6 | ⚠️ **sem doc** |
| `RationalInterval::sqrt` (std::optional<RationalInterval> · 0 param) | `src/core/interval.cpp:119` | 9 | ⚠️ **sem doc** |
| `RationalInterval::sub` (RationalInterval · 1 param) | `src/core/interval.cpp:65` | 3 | ⚠️ **sem doc** |
| `SymbolAttributes::has` (bool · 1 param) | `src/core/attributes.cpp:24` | 3 | ⚠️ **sem doc** |
| `SymbolAttributes::with` (SymbolAttributes · 1 param) | `src/core/attributes.cpp:28` | 6 | ⚠️ **sem doc** |
| `SymbolAttributes::without` (SymbolAttributes · 1 param) | `src/core/attributes.cpp:35` | 7 | ⚠️ **sem doc** |
| `std::denominator` ((std::hash<symmath::Integer>{}(value. · 0 param) | `src/core/rational_value.cpp:92` | 1 | ⚠️ **sem doc** |
| `std::origin` (static_cast<std::size_t>(static_cast<int>(id. · 0 param) | `src/core/identifier.cpp:60` | 1 | ⚠️ **sem doc** |
| `symmath::abstract_function` (Expression · 1 param) | `src/core/nodes.cpp:164` | 1 | `//` Fábrica aditiva da Fase 1 "funções abstratas": o assento é o MESMO nó Fn + fn_identity, |
| `symmath::add` (Expression · 1 param) | `src/core/expression.cpp:705` | 3 | ↪ doc na declaração (header) |
| `symmath::add_magnitude` (Limbs · 2 param) | `src/core/integer.cpp:208` | 12 | `/**` Soma duas magnitudes sem sinal. |
| `symmath::affine_add_root` (bool · 3 param) | `src/core/format.cpp:507` | 49 | `/**` Extrai símbolo e raiz de um Add afim a*s + b. |
| `symmath::angle_residue_mod2` (Rational · 1 param) | `src/core/equivalence.cpp:64` | 7 | `/**` Reduz um coeficiente racional módulo 2 por aritmética exata. |
| `symmath::append` (void · 3 param) | `src/core/failure_matrix.cpp:23` | 8 | `/**` Anexa texto a um cursor sem ultrapassar o fim do buffer. |
| `symmath::apply_function` (Expression · 2 param) | `src/core/expression.cpp:692` | 7 | ↪ doc na declaração (header) |
| `symmath::apply_to_args` (Expression · 2 param) | `src/core/nodes.cpp:195` | 5 | ↪ doc na declaração (header) |
| `symmath::approximate` (Expression · 1 param) | `src/core/expression.cpp:598` | 7 | ↪ doc na declaração (header) |
| `symmath::assumptions` (Assumptions · 1 param) | `src/core/assumptions.cpp:324` | 1 | ↪ doc na declaração (header) |
| `symmath::attribute_name` (const char* · 1 param) | `src/core/attributes.cpp:8` | 15 | ↪ doc na declaração (header) |
| `symmath::attributes` (SymbolAttributes · 1 param) | `src/core/attributes.cpp:43` | 3 | ↪ doc na declaração (header) |
| `symmath::attributes_` (: · 1 param) | `src/core/attributes.cpp:49` | 1 | ⚠️ **sem doc** |
| `symmath::attributes_` (: · 1 param) | `src/core/attributes.cpp:52` | 1 | ⚠️ **sem doc** |
| `symmath::base_` (: · 1 param) | `src/core/identifier_generator.cpp:11` | 1 | `//` Cópia direta: Identifier é trivialmente copiável, então std::move aqui seria teatro. |
| `symmath::beta` (Expression · 2 param) | `src/core/expression.cpp:758` | 1 | ↪ doc na declaração (header) |
| `symmath::build_add` (Expression · 1 param) | `src/core/expression.cpp:514` | 3 | `/**` Constrói um nó Add a partir de um vetor de termos. |
| `symmath::build_mul` (Expression · 1 param) | `src/core/expression.cpp:523` | 3 | `/**` Constrói um nó Mul a partir de um vetor de fatores. |
| `symmath::build_nary` (Expression · 5 param) | `src/core/expression.cpp:501` | 7 | `/**` Constrói um nó n-ário a partir de operandos, sem reter ponteiros do chamador. |
| `symmath::catalog_fn_names` (std::vector<std::string_view> · 0 param) | `src/core/expression.cpp:180` | 10 | ↪ doc na declaração (header) |
| `symmath::collect_nonzero_roots` (bool · 4 param) | `src/core/format.cpp:565` | 37 | `/**` Coleta raízes não nulas de um sujeito afim no mesmo símbolo, fatorando quando permitido. |
| `symmath::compare_double` (int · 2 param) | `src/core/equivalence.cpp:260` | 17 | `/**` Compara doubles de forma total, com NaN depois dos finitos. |
| `symmath::compare_identifier` (int · 2 param) | `src/core/equivalence.cpp:284` | 9 | `/**` Compara identificadores por texto e, em empate, por procedência. |
| `symmath::compare_magnitude` (int · 2 param) | `src/core/integer.cpp:194` | 7 | `/**` Compara duas magnitudes sem sinal. |
| `symmath::compare_padded` (int · 4 param) | `src/core/integer.cpp:420` | 10 | `/**` Compara dois arranjos de palavras com zeros implícitos além do fim. |
| `symmath::compare_payload` (int · 2 param) | `src/core/equivalence.cpp:300` | 48 | `/**` Compara o payload discriminante de dois nós do mesmo tipo. |
| `symmath::compare_rational` (int · 2 param) | `src/core/equivalence.cpp:30` | 5 | `/**` Compara dois racionais exatamente. |
| `symmath::compare_values` (OrderResult · 2 param) | `src/core/equivalence.cpp:222` | 19 | ↪ doc na declaração (header) |
| `symmath::complex_imaginary_part` (std::optional<Expression> · 1 param) | `src/core/expression.cpp:630` | 4 | ↪ doc na declaração (header) |
| `symmath::complex_infinity` (Expression · 0 param) | `src/core/nodes.cpp:102` | 1 | ↪ doc na declaração (header) |
| `symmath::complex_number` (Expression · 2 param) | `src/core/expression.cpp:615` | 5 | ↪ doc na declaração (header) |
| `symmath::complex_real_part` (std::optional<Expression> · 1 param) | `src/core/expression.cpp:625` | 4 | ↪ doc na declaração (header) |
| `symmath::cond_and` (Expression · 1 param) | `src/core/nodes.cpp:235` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_equal` (Expression · 2 param) | `src/core/nodes.cpp:210` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_geq` (Expression · 2 param) | `src/core/nodes.cpp:227` | 3 | `//` [DESIG-FASE1/spec §1] Relacionais NÃO-ESTRITOS: '>=' e '<=' como portadores em AST. |
| `symmath::cond_greater` (Expression · 2 param) | `src/core/nodes.cpp:222` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_leq` (Expression · 2 param) | `src/core/nodes.cpp:231` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_less` (Expression · 2 param) | `src/core/nodes.cpp:218` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_not` (Expression · 1 param) | `src/core/nodes.cpp:243` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_not_equal` (Expression · 2 param) | `src/core/nodes.cpp:214` | 3 | ↪ doc na declaração (header) |
| `symmath::cond_or` (Expression · 1 param) | `src/core/nodes.cpp:239` | 3 | ↪ doc na declaração (header) |
| `symmath::condition_policy_name` (const char* · 1 param) | `src/core/assumptions.cpp:326` | 9 | ↪ doc na declaração (header) |
| `symmath::conjunction` (Assumptions · 2 param) | `src/core/assumptions.cpp:168` | 5 | ↪ doc na declaração (header) |
| `symmath::constant` (Expression · 1 param) | `src/core/expression.cpp:592` | 5 | ↪ doc na declaração (header) |
| `symmath::copy_if_fits` (std::size_t · 3 param) | `src/core/format.cpp:642` | 8 | `/**` Copia texto para um buffer somente quando cabe inteiro, com terminador. |
| `symmath::coth` (Expression · 1 param) | `src/core/expression.cpp:769` | 3 | ↪ doc na declaração (header) |
| `symmath::count_nodes` (std::size_t · 1 param) | `src/core/expression.cpp:839` | 6 | ↪ doc na declaração (header) |
| `symmath::csc` (Expression · 1 param) | `src/core/expression.cpp:766` | 1 | ↪ doc na declaração (header) |
| `symmath::csch` (Expression · 1 param) | `src/core/expression.cpp:768` | 1 | ↪ doc na declaração (header) |
| `symmath::custom_function` (Expression · 2 param) | `src/core/nodes.cpp:148` | 7 | `//` Portão de '#' (F11): quem chega aqui já passou pela validação do Identifier — texto User |
| `symmath::custom_function_name` (Identifier · 1 param) | `src/core/nodes.cpp:166` | 4 | ↪ doc na declaração (header) |
| `symmath::decreasing_on` (Result<Assumption> · 3 param) | `src/core/assumptions.cpp:262` | 3 | ↪ doc na declaração (header) |
| `symmath::derivative_term` (Expression · 2 param) | `src/core/nodes.cpp:70` | 15 | ↪ doc na declaração (header) |
| `symmath::derive_decimal_digits` (std::size_t · 1 param) | `src/core/machine_precision.cpp:44` | 4 | `/**` Deriva os dígitos decimais distinguíveis a partir da mantissa. |
| `symmath::derived_kind` (NumericKind · 1 param) | `src/core/numeric_core.cpp:62` | 5 | `/**` Deriva a espécie a partir do armazenamento variant. |
| `symmath::dump` (void · 2 param) | `src/core/format.cpp:34` | 1 | ⚠️ **sem doc** |
| `symmath::dump` (void · 2 param) | `src/core/format.cpp:289` | 83 | `/**` Imprime uma expressão como dump prefixado estável. |
| `symmath::dump_arguments` (void · 2 param) | `src/core/format.cpp:33` | 1 | ⚠️ **sem doc** |
| `symmath::dump_arguments` (void · 2 param) | `src/core/format.cpp:378` | 7 | `/**` Imprime somente os operandos e o fechamento, assumindo rótulo já escrito. |
| `symmath::dump_assumption_args` (void · 2 param) | `src/core/format.cpp:436` | 30 | `/**` Imprime os argumentos de uma hipótese conforme sua espécie. |
| `symmath::dump_complex_node` (void · 2 param) | `src/core/format.cpp:100` | 182 | `/**` Imprime um nó Complex em notação matemática legível. |
| `symmath::dump_parenthesized_mul` (void · 2 param) | `src/core/format.cpp:84` | 9 | `/**` Imprime um Mul parentizado para leitura textual. |
| `symmath::dump_scoped_fn_predicate` (void · 2 param) | `src/core/format.cpp:421` | 9 | `/**` Imprime o sujeito e o escopo de um predicado de função. |
| `symmath::dump_two_operand_call` (void · 2 param) | `src/core/format.cpp:56` | 15 | `/**` Imprime chamadas de dois operandos como rótulo(a, b). |
| `symmath::equal` (Assumption · 2 param) | `src/core/assumptions.cpp:316` | 7 | ↪ doc na declaração (header) |
| `symmath::equivalent` (bool · 2 param) | `src/core/equivalence.cpp:199` | 3 | ↪ doc na declaração (header) |
| `symmath::equivalent` (bool · 3 param) | `src/core/equivalence.cpp:203` | 3 | ↪ doc na declaração (header) |
| `symmath::equivalent` (bool · 3 param) | `src/core/equivalence.cpp:207` | 14 | ↪ doc na declaração (header) |
| `symmath::estimate_footprint` (std::size_t · 1 param) | `src/core/complexity.cpp:74` | 55 | ↪ doc na declaração (header) |
| `symmath::evaluate_cost` (long long · 2 param) | `src/core/complexity.cpp:34` | 3 | ↪ doc na declaração (header) |
| `symmath::even` (Result<Assumption> · 1 param) | `src/core/assumptions.cpp:211` | 1 | ↪ doc na declaração (header) |
| `symmath::expr_equal` (bool · 2 param) | `src/core/expression.cpp:792` | 46 | ↪ doc na declaração (header) |
| `symmath::expression_from_numeric` (std::optional<Expression> · 1 param) | `src/core/numeric_core.cpp:249` | 13 | ↪ doc na declaração (header) |
| `symmath::expression_head` (NodeType · 1 param) | `src/core/expression.cpp:700` | 4 | ↪ doc na declaração (header) |
| `symmath::extended_kind_name` (const char* · 1 param) | `src/core/expression.cpp:124` | 9 | ↪ doc na declaração (header) |
| `symmath::extended_kind_of` (ExtendedKind · 1 param) | `src/core/nodes.cpp:109` | 4 | ↪ doc na declaração (header) |
| `symmath::failure_family_name` (const char* · 1 param) | `src/core/failure_matrix.cpp:54` | 5 | ↪ doc na declaração (header) |
| `symmath::failure_kind_name` (const char* · 1 param) | `src/core/failure.cpp:6` | 9 | ↪ doc na declaração (header) |
| `symmath::failure_matrix_as_text` (std::string · 0 param) | `src/core/failure_matrix.cpp:67` | 8 | ↪ doc na declaração (header) |
| `symmath::failure_matrix_lookup` (const FailureMatrixEntry* · 1 param) | `src/core/failure_matrix.cpp:60` | 6 | ↪ doc na declaração (header) |
| `symmath::flat_mul_factors` (void · 2 param) | `src/core/format.cpp:492` | 7 | `/**` Achatta fatores de um Mul em um vetor de saída. |
| `symmath::fn_kind_name` (std::string_view · 1 param) | `src/core/expression.cpp:134` | 45 | ↪ doc na declaração (header) |
| `symmath::fn_kind_of` (FnKind · 1 param) | `src/core/expression.cpp:109` | 14 | ↪ doc na declaração (header) |
| `symmath::fn_kind_of` (FnKind · 1 param) | `src/core/expression.cpp:191` | 13 | ↪ doc na declaração (header) |
| `symmath::fname` (Assumption · 1 param) | `src/core/assumptions.cpp:179` | 6 | ⚠️ **sem doc** |
| `symmath::fname` (Expression · 1 param) | `src/core/expression.cpp:735` | 1 | ⚠️ **sem doc** |
| `symmath::fold_principal_powers` (Expression · 1 param) | `src/core/equivalence.cpp:106` | 59 | `/**` Dobra potências literais exatas e exp(I·c·π) na grade múltipla de π/2. |
| `symmath::format` (std::string · 1 param) | `src/core/format.cpp:469` | 5 | ↪ doc na declaração (header) |
| `symmath::format` (std::string · 1 param) | `src/core/format.cpp:661` | 9 | ↪ doc na declaração (header) |
| `symmath::format` (std::string · 1 param) | `src/core/format.cpp:671` | 30 | ↪ doc na declaração (header) |
| `symmath::format_into` (std::size_t · 3 param) | `src/core/format.cpp:653` | 7 | ↪ doc na declaração (header) |
| `symmath::format_into` (std::size_t · 3 param) | `src/core/format.cpp:702` | 4 | ↪ doc na declaração (header) |
| `symmath::from_pair` (GaussianValue · 1 param) | `src/core/gaussian_value.cpp:41` | 3 | `/**` Constrói um GaussianValue a partir de um par interno. |
| `symmath::function_of` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:269` | 11 | `//` [DIFF-OP] Fábrica da dependência declarada: escopo OBRIGATÓRIO validado na fábrica (mesma |
| `symmath::function_token_of` (Identifier · 1 param) | `src/core/assumptions.cpp:99` | 4 | `/**` Retorna o token de identidade de uma função custom, ou Identifier() vazio. |
| `symmath::gaussian_add` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:52` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_collapsed_rational` (std::optional<Rational> · 1 param) | `src/core/gaussian_value.cpp:77` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_div` (std::optional<GaussianValue> · 2 param) | `src/core/gaussian_value.cpp:64` | 6 | ↪ doc na declaração (header) |
| `symmath::gaussian_mul` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:60` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_neg` (GaussianValue · 1 param) | `src/core/gaussian_value.cpp:48` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_pow` (std::optional<GaussianValue> · 2 param) | `src/core/gaussian_value.cpp:71` | 5 | ↪ doc na declaração (header) |
| `symmath::gaussian_sub` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:56` | 3 | ↪ doc na declaração (header) |
| `symmath::gaussian_to_double` (std::optional<double> · 1 param) | `src/core/gaussian_value.cpp:81` | 7 | ↪ doc na declaração (header) |
| `symmath::gaussian_value` (GaussianValue · 2 param) | `src/core/gaussian_value.cpp:23` | 3 | ↪ doc na declaração (header) |
| `symmath::gcd` (Integer · 2 param) | `src/core/integer.cpp:583` | 8 | ⚠️ **sem doc** |
| `symmath::greater` (Assumption · 2 param) | `src/core/assumptions.cpp:300` | 7 | ↪ doc na declaração (header) |
| `symmath::half_pi_cos_sin` (std::optional<std::pair<Rational, Rational>> · 1 param) | `src/core/equivalence.cpp:77` | 8 | `/**` Retorna (cos, sin) de um ângulo múltiplo de π/2. |
| `symmath::hash_integer` (std::size_t · 1 param) | `src/core/integer.cpp:646` | 6 | ↪ doc na declaração (header) |
| `symmath::head` (Head · 1 param) | `src/core/head.cpp:61` | 51 | ↪ doc na declaração (header) |
| `symmath::head_kind_name` (std::string_view · 1 param) | `src/core/head.cpp:52` | 8 | ↪ doc na declaração (header) |
| `symmath::hold` (Expression · 2 param) | `src/core/nodes.cpp:24` | 9 | ↪ doc na declaração (header) |
| `symmath::hold_kind_name` (const char* · 1 param) | `src/core/nodes.cpp:15` | 9 | ↪ doc na declaração (header) |
| `symmath::hold_kind_of` (HoldKind · 1 param) | `src/core/nodes.cpp:34` | 12 | ↪ doc na declaração (header) |
| `symmath::hold_mode_is_typed` (bool · 1 param) | `src/core/node_invariants.cpp:66` | 11 | `/**` Testa se o modo de um Hold é um Rational inteiro dentro do intervalo de HoldKind. |
| `symmath::identifier_bytes` (std::size_t · 1 param) | `src/core/complexity.cpp:57` | 4 | `/**` Estima os bytes de um identificador na ocupação. |
| `symmath::identifier_text` (std::string_view · 1 param) | `src/core/identifier.cpp:25` | 1 | ↪ doc na declaração (header) |
| `symmath::igcd` (Integer · 2 param) | `src/core/rational_value.cpp:64` | 1 | ↪ doc na declaração (header) |
| `symmath::inactive` (Expression · 1 param) | `src/core/nodes.cpp:171` | 5 | ↪ doc na declaração (header) |
| `symmath::increasing_on` (Result<Assumption> · 3 param) | `src/core/assumptions.cpp:259` | 3 | ↪ doc na declaração (header) |
| `symmath::indeterminate` (Expression · 0 param) | `src/core/nodes.cpp:103` | 1 | ↪ doc na declaração (header) |
| `symmath::index_equal` (bool · 2 param) | `src/core/index.cpp:16` | 3 | ↪ doc na declaração (header) |
| `symmath::index_kind_name` (const char* · 1 param) | `src/core/index.cpp:6` | 9 | ↪ doc na declaração (header) |
| `symmath::injective` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:219` | 11 | `//` [DEC-33 O1] Escopo OBRIGATÓRIO validado na fábrica: sujeito e escopo nulos => reject() nomeado |
| `symmath::integer_overflow_bytes` (std::size_t · 1 param) | `src/core/complexity.cpp:67` | 4 | `/**` Estima os bytes excedentes de um Integer além da primeira palavra. |
| `symmath::interval_order_valid` (bool · 2 param) | `src/core/interval.cpp:47` | 1 | ↪ doc na declaração (header) |
| `symmath::interval_refusal_name` (const char* · 1 param) | `src/core/interval.cpp:29` | 9 | ↪ doc na declaração (header) |
| `symmath::invariant_violation` (const char* · 1 param) | `src/core/node_invariants.cpp:244` | 4 | ↪ doc na declaração (header) |
| `symmath::is_approximate` (bool · 1 param) | `src/core/expression.cpp:606` | 3 | ↪ doc na declaração (header) |
| `symmath::is_complex_number` (bool · 1 param) | `src/core/expression.cpp:621` | 3 | ↪ doc na declaração (header) |
| `symmath::is_conditional` (bool · 1 param) | `src/core/nodes.cpp:247` | 79 | ↪ doc na declaração (header) |
| `symmath::is_constant_named` (bool · 2 param) | `src/core/constants.cpp:6` | 4 | ↪ doc na declaração (header) |
| `symmath::is_custom_function` (bool · 1 param) | `src/core/nodes.cpp:156` | 4 | ↪ doc na declaração (header) |
| `symmath::is_derivative` (bool · 1 param) | `src/core/nodes.cpp:86` | 3 | ↪ doc na declaração (header) |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:778` | 1 | `//` Igualdade estrutural COMPLETA: além de tipo e operandos, le os payloads discriminantes que |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:780` | 3 | ↪ doc na declaração (header) |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:784` | 3 | ↪ doc na declaração (header) |
| `symmath::is_equal` (bool · 2 param) | `src/core/expression.cpp:788` | 3 | ↪ doc na declaração (header) |
| `symmath::is_extended` (bool · 1 param) | `src/core/nodes.cpp:105` | 3 | ↪ doc na declaração (header) |
| `symmath::is_failure` (bool · 1 param) | `src/core/failure.cpp:16` | 1 | ↪ doc na declaração (header) |
| `symmath::is_held` (bool · 1 param) | `src/core/nodes.cpp:47` | 3 | ↪ doc na declaração (header) |
| `symmath::is_inactive` (bool · 1 param) | `src/core/nodes.cpp:177` | 3 | ↪ doc na declaração (header) |
| `symmath::is_list` (bool · 1 param) | `src/core/nodes.cpp:60` | 3 | ↪ doc na declaração (header) |
| `symmath::is_piecewise` (bool · 1 param) | `src/core/nodes.cpp:191` | 3 | ↪ doc na declaração (header) |
| `symmath::is_reserved_function_name` (bool · 1 param) | `src/core/nodes.cpp:117` | 13 | `//` Colisões de nome são recusadas: `custom_function("sin", {x})` impressa é indistinguível |
| `symmath::is_root_object` (bool · 1 param) | `src/core/nodes.cpp:333` | 3 | ↪ doc na declaração (header) |
| `symmath::is_symbol` (bool · 1 param) | `src/core/symbol.cpp:6` | 3 | ↪ doc na declaração (header) |
| `symmath::join` (std::string · 2 param) | `src/core/format.cpp:707` | 10 | ↪ doc na declaração (header) |
| `symmath::lambda` (Expression · 2 param) | `src/core/expression.cpp:680` | 11 | ↪ doc na declaração (header) |
| `symmath::leaf_count_cost` (ComplexityFunction · 0 param) | `src/core/complexity.cpp:20` | 4 | ↪ doc na declaração (header) |
| `symmath::leaf_invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:19` | 41 | `/**` Verifica folhas sem operandos e identidade simbólica quando exigida. |
| `symmath::less` (Assumption · 2 param) | `src/core/assumptions.cpp:308` | 7 | ↪ doc na declaração (header) |
| `symmath::line_of` (std::string · 1 param) | `src/core/failure_matrix.cpp:37` | 14 | `/**` Formata uma entrada da matriz como uma linha de texto. |
| `symmath::list` (Expression · 1 param) | `src/core/nodes.cpp:50` | 3 | ↪ doc na declaração (header) |
| `symmath::list` (Expression · 1 param) | `src/core/nodes.cpp:54` | 5 | ↪ doc na declaração (header) |
| `symmath::machine_decimal_digits` (std::size_t · 0 param) | `src/core/machine_precision.cpp:88` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_default_tolerance` (double · 0 param) | `src/core/machine_precision.cpp:96` | 6 | ↪ doc na declaração (header) |
| `symmath::machine_eps` (double · 0 param) | `src/core/machine_precision.cpp:86` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_power_of_ten` (double · 1 param) | `src/core/machine_precision.cpp:103` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_precision` (const MachinePrecision& · 0 param) | `src/core/machine_precision.cpp:78` | 1 | ↪ doc na declaração (header) |
| `symmath::machine_precision_from_ieee` (MachinePrecision · 2 param) | `src/core/machine_precision.cpp:66` | 11 | ↪ doc na declaração (header) |
| `symmath::machine_precision_measure_binary64` (MachinePrecision · 0 param) | `src/core/machine_precision.cpp:53` | 12 | ↪ doc na declaração (header) |
| `symmath::machine_working_digits` (long long · 0 param) | `src/core/machine_precision.cpp:90` | 5 | ↪ doc na declaração (header) |
| `symmath::make_add` (Expression · 1 param) | `src/core/expression.cpp:667` | 1 | ↪ doc na declaração (header) |
| `symmath::make_extended` (Expression · 1 param) | `src/core/nodes.cpp:94` | 5 | `/**` Cria um nó Extended da espécie indicada. |
| `symmath::make_fn` (Expression · 2 param) | `src/core/expression.cpp:676` | 3 | ↪ doc na declaração (header) |
| `symmath::make_function_parity` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:196` | 14 | `/**` Fabrica uma hipótese de paridade para uma função abstrata. |
| `symmath::make_monotone` (Result<Assumption> · 5 param) | `src/core/assumptions.cpp:240` | 18 | `/**` Fabrica uma hipótese de monotonicidade exigindo os dois limites. |
| `symmath::make_mul` (Expression · 1 param) | `src/core/expression.cpp:669` | 1 | ↪ doc na declaração (header) |
| `symmath::make_number_node` (Expression · 1 param) | `src/core/expression.cpp:552` | 5 | `/**` Constrói um nó Rational a partir de um long long. |
| `symmath::make_pow` (Expression · 2 param) | `src/core/expression.cpp:671` | 4 | ↪ doc na declaração (header) |
| `symmath::make_relation` (Expression · 2 param) | `src/core/nodes.cpp:206` | 3 | `/**` Constrói um relacional ou lógico nível expressão. |
| `symmath::make_symbol_node` (Expression · 1 param) | `src/core/expression.cpp:563` | 5 | `/**` Constrói um nó Symbol a partir de texto. |
| `symmath::max_of` (Rational · 2 param) | `src/core/interval.cpp:25` | 1 | `/**` Retorna o maior de dois racionais. |
| `symmath::min_of` (Rational · 2 param) | `src/core/interval.cpp:18` | 1 | `/**` Retorna o menor de dois racionais. |
| `symmath::mul` (Expression · 1 param) | `src/core/expression.cpp:709` | 3 | ↪ doc na declaração (header) |
| `symmath::mul_magnitude` (Limbs · 2 param) | `src/core/integer.cpp:251` | 43 | `/**` Multiplica duas magnitudes sem sinal. |
| `symmath::negative_infinity` (Expression · 0 param) | `src/core/nodes.cpp:101` | 1 | ↪ doc na declaração (header) |
| `symmath::node_category` (NodeCategory · 1 param) | `src/core/expression.cpp:55` | 17 | ↪ doc na declaração (header) |
| `symmath::node_category_name` (const char* · 1 param) | `src/core/expression.cpp:73` | 10 | ↪ doc na declaração (header) |
| `symmath::node_construct_payload` (void · 2 param) | `src/core/expression.cpp:237` | 35 | `/**` Constrói somente o membro ativo do payload conforme o tipo do nó. |
| `symmath::node_count_cost` (ComplexityFunction · 0 param) | `src/core/complexity.cpp:14` | 5 | ↪ doc na declaração (header) |
| `symmath::node_destroy_payload` (void · 1 param) | `src/core/expression.cpp:276` | 36 | `/**` Destrói o membro ativo do payload conforme o tipo do nó. |
| `symmath::node_invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:236` | 7 | ↪ doc na declaração (header) |
| `symmath::node_type_name` (const char* · 1 param) | `src/core/expression.cpp:31` | 23 | ↪ doc na declaração (header) |
| `symmath::normalized_complex_value` (Expression · 2 param) | `src/core/equivalence.cpp:92` | 8 | `/**` Monta um valor complexo canônico a partir de partes racionais. |
| `symmath::number` (Expression · 1 param) | `src/core/expression.cpp:635` | 11 | ↪ doc na declaração (header) |
| `symmath::number` (Expression · 1 param) | `src/core/expression.cpp:655` | 5 | `//` Coeficientes arbitrários (D7): mesma construção, corpo vindo de Integer. |
| `symmath::numeric_accepts` (NumericFacadeBoundary · 1 param) | `src/core/numeric_core.cpp:164` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_add` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:108` | 8 | `//` [C++23] Dispatch por API pública já pinada (to_rational/to_double): sem amizade, sem campos |
| `symmath::numeric_div` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:135` | 19 | ↪ doc na declaração (header) |
| `symmath::numeric_from_expression` (NumericFromExpression · 1 param) | `src/core/numeric_core.cpp:185` | 63 | ↪ doc na declaração (header) |
| `symmath::numeric_kind_name` (const char* · 1 param) | `src/core/numeric_core.cpp:15` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_mul` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:126` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_neg` (std::optional<NumericValue> · 1 param) | `src/core/numeric_core.cpp:155` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_origin_name` (const char* · 1 param) | `src/core/numeric_core.cpp:26` | 8 | `//` [TRANSCENDENTES] Nomes canônicos + derivação única do rótulo de origem (append-only: |
| `symmath::numeric_origin_of` (NumericOrigin · 1 param) | `src/core/numeric_core.cpp:35` | 3 | ↪ doc na declaração (header) |
| `symmath::numeric_payload_bits` (std::uint64_t · 1 param) | `src/core/expression.cpp:23` | 5 | `/**` Extrai os bits de um double para comparação bit-exata. |
| `symmath::numeric_refusal_name` (const char* · 1 param) | `src/core/numeric_core.cpp:175` | 9 | ↪ doc na declaração (header) |
| `symmath::numeric_sub` (std::optional<NumericValue> · 2 param) | `src/core/numeric_core.cpp:117` | 8 | ↪ doc na declaração (header) |
| `symmath::numeric_value_of` (Numeric · 1 param) | `src/core/expression.cpp:610` | 4 | ↪ doc na declaração (header) |
| `symmath::odd` (Result<Assumption> · 1 param) | `src/core/assumptions.cpp:212` | 1 | ↪ doc na declaração (header) |
| `symmath::operator!=` (bool · 2 param) | `src/core/identifier.cpp:47` | 1 | ↪ doc na declaração (header) |
| `symmath::operator!=` (bool · 2 param) | `src/core/integer.cpp:702` | 1 | ↪ doc na declaração (header) |
| `symmath::operator!=` (bool · 2 param) | `src/core/rational_value.cpp:32` | 1 | ↪ doc na declaração (header) |
| `symmath::operator&&` (Assumptions · 2 param) | `src/core/assumptions.cpp:174` | 3 | ↪ doc na declaração (header) |
| `symmath::operator*` (Expression · 2 param) | `src/core/expression.cpp:720` | 1 | ↪ doc na declaração (header) |
| `symmath::operator*` (Integer Integer:: · 1 param) | `src/core/integer.cpp:500` | 7 | ⚠️ **sem doc** |
| `symmath::operator+` (Expression · 1 param) | `src/core/expression.cpp:715` | 1 | ↪ doc na declaração (header) |
| `symmath::operator+` (Expression · 2 param) | `src/core/expression.cpp:718` | 1 | ↪ doc na declaração (header) |
| `symmath::operator+` (Integer Integer:: · 1 param) | `src/core/integer.cpp:477` | 22 | ↪ doc na declaração (header) |
| `symmath::operator-` (Expression · 1 param) | `src/core/expression.cpp:716` | 1 | ↪ doc na declaração (header) |
| `symmath::operator-` (Expression · 2 param) | `src/core/expression.cpp:719` | 1 | ↪ doc na declaração (header) |
| `symmath::operator-` (Integer Integer:: · 0 param) | `src/core/integer.cpp:471` | 5 | ⚠️ **sem doc** |
| `symmath::operator-` (Integer Integer:: · 1 param) | `src/core/integer.cpp:696` | 1 | ↪ doc na declaração (header) |
| `symmath::operator/` (Expression · 2 param) | `src/core/expression.cpp:721` | 3 | ↪ doc na declaração (header) |
| `symmath::operator<` (bool · 2 param) | `src/core/identifier.cpp:49` | 6 | ↪ doc na declaração (header) |
| `symmath::operator<` (bool · 2 param) | `src/core/rational_value.cpp:35` | 3 | `//` Comparacao cruzada exata: a/b < c/d <=> a*d < c*b com b,d > 0. Sem truncamento e sem |
| `symmath::operator<<` (std::ostream& · 2 param) | `src/core/format.cpp:719` | 6 | ↪ doc na declaração (header) |
| `symmath::operator<<` (std::ostream& · 2 param) | `src/core/integer.cpp:654` | 3 | ↪ doc na declaração (header) |
| `symmath::operator<<` (std::ostream& · 2 param) | `src/core/rational_value.cpp:67` | 4 | ↪ doc na declaração (header) |
| `symmath::operator<=` (bool · 2 param) | `src/core/rational_value.cpp:82` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Expression& Expression:: · 1 param) | `src/core/expression.cpp:487` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Expression& Expression:: · 1 param) | `src/core/expression.cpp:488` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (GaussianValue& GaussianValue:: · 1 param) | `src/core/gaussian_value.cpp:13` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (GaussianValue& GaussianValue:: · 1 param) | `src/core/gaussian_value.cpp:14` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Limbs& Limbs:: · 1 param) | `src/core/integer.cpp:81` | 28 | ⚠️ **sem doc** |
| `symmath::operator=` (Limbs& Limbs:: · 1 param) | `src/core/integer.cpp:110` | 30 | ⚠️ **sem doc** |
| `symmath::operator=` (Integer& Integer:: · 1 param) | `src/core/integer.cpp:301` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Integer& Integer:: · 1 param) | `src/core/integer.cpp:302` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Rational& Rational:: · 1 param) | `src/core/rational_value.cpp:14` | 1 | ⚠️ **sem doc** |
| `symmath::operator=` (Rational& Rational:: · 1 param) | `src/core/rational_value.cpp:15` | 1 | ⚠️ **sem doc** |
| `symmath::operator==` (bool Expression:: · 1 param) | `src/core/expression.cpp:477` | 3 | ⚠️ **sem doc** |
| `symmath::operator==` (bool · 2 param) | `src/core/gaussian_value.cpp:16` | 3 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool Head:: · 1 param) | `src/core/head.cpp:42` | 9 | ⚠️ **sem doc** |
| `symmath::operator==` (bool · 2 param) | `src/core/identifier.cpp:42` | 4 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool · 2 param) | `src/core/integer.cpp:700` | 1 | ↪ doc na declaração (header) |
| `symmath::operator==` (bool · 2 param) | `src/core/rational_value.cpp:29` | 3 | ↪ doc na declaração (header) |
| `symmath::operator>` (bool · 2 param) | `src/core/integer.cpp:708` | 1 | ↪ doc na declaração (header) |
| `symmath::operator>` (bool · 2 param) | `src/core/rational_value.cpp:84` | 1 | ↪ doc na declaração (header) |
| `symmath::operator>=` (bool · 2 param) | `src/core/integer.cpp:710` | 1 | ⚠️ **sem doc** |
| `symmath::operator>=` (bool · 2 param) | `src/core/rational_value.cpp:86` | 1 | ⚠️ **sem doc** |
| `symmath::operator[]` (std::uint32_t& Limbs:: · 1 param) | `src/core/integer.cpp:668` | 1 | ⚠️ **sem doc** |
| `symmath::operator[]` (const std::uint32_t& Limbs:: · 1 param) | `src/core/integer.cpp:670` | 1 | ⚠️ **sem doc** |
| `symmath::operator^` (Expression · 2 param) | `src/core/expression.cpp:724` | 1 | ↪ doc na declaração (header) |
| `symmath::order_result_name` (const char* · 1 param) | `src/core/equivalence.cpp:242` | 9 | ↪ doc na declaração (header) |
| `symmath::parity_item_matches` (bool · 3 param) | `src/core/assumptions.cpp:111` | 6 | `/**` Testa se um item casa com a espécie de paridade procurada por token ou igualdade estrutural. |
| `symmath::periodic` (Result<Assumption> · 2 param) | `src/core/assumptions.cpp:286` | 13 | `//` [ABSTRACT] QV2-8: período no campo lhs existente — zero mudança na struct pública. |
| `symmath::piecewise` (Expression · 2 param) | `src/core/nodes.cpp:181` | 9 | ↪ doc na declaração (header) |
| `symmath::polynomial_equivalence` (bool · 3 param) | `src/core/equivalence.cpp:173` | 9 | `/**` Prova equivalência pela canonicização polinomial da diferença. |
| `symmath::positive_infinity` (Expression · 0 param) | `src/core/nodes.cpp:100` | 1 | ↪ doc na declaração (header) |
| `symmath::pow` (Expression · 2 param) | `src/core/expression.cpp:726` | 3 | ↪ doc na declaração (header) |
| `symmath::pow` (Expression · 2 param) | `src/core/expression.cpp:730` | 3 | ↪ doc na declaração (header) |
| `symmath::power_table_lookup` (double · 1 param) | `src/core/machine_precision.cpp:33` | 5 | `/**` Consulta a tabela exata de potências de dez, saturando as extremidades. |
| `symmath::predicate_kind_name` (const char* · 1 param) | `src/core/assumptions.cpp:13` | 23 | ↪ doc na declaração (header) |
| `symmath::predicate_label` (const char* · 1 param) | `src/core/format.cpp:391` | 23 | `/**` Retorna o rótulo textual de uma espécie de predicado. |
| `symmath::promote_mixed` (std::optional<NumericValue> · 3 param) | `src/core/numeric_core.cpp:95` | 7 | `/**` Aplica uma operação double após converter ambos os operandos. |
| `symmath::proof_origin_name` (const char* · 1 param) | `src/core/proof_origin.cpp:8` | 12 | ↪ doc na declaração (header) |
| `symmath::provably_positive` (bool · 1 param) | `src/core/format.cpp:77` | 1 | `/**` Testa se uma expressão é provadamente positiva por leitura estrutural. |
| `symmath::rational` (Expression · 2 param) | `src/core/expression.cpp:647` | 6 | ↪ doc na declaração (header) |
| `symmath::rational` (Expression · 2 param) | `src/core/expression.cpp:661` | 5 | ↪ doc na declaração (header) |
| `symmath::real_` (: · 1 param) | `src/core/gaussian_value.cpp:21` | 1 | ⚠️ **sem doc** |
| `symmath::rebuild` (Expression · 2 param) | `src/core/nodes.cpp:64` | 5 | ↪ doc na declaração (header) |
| `symmath::recognize_rational` (RationalRecognition · 3 param) | `src/core/numeric_core.cpp:265` | 83 | ↪ doc na declaração (header) |
| `symmath::reject` (void · 1 param) | `src/core/trap.cpp:34` | 1 | ↪ doc na declaração (header) |
| `symmath::reject` (void · 1 param) | `src/core/trap.cpp:36` | 4 | ↪ doc na declaração (header) |
| `symmath::reject_overflow` (void · 1 param) | `src/core/trap.cpp:41` | 1 | ↪ doc na declaração (header) |
| `symmath::reject_reserved_name` (void · 1 param) | `src/core/nodes.cpp:138` | 4 | `/**` Recusa um nome reservado ou do catálogo. |
| `symmath::relation_kind_of` (std::optional<RelationKind> · 1 param) | `src/core/expression.cpp:84` | 24 | ↪ doc na declaração (header) |
| `symmath::root_of` (Expression · 2 param) | `src/core/nodes.cpp:326` | 6 | ↪ doc na declaração (header) |
| `symmath::sec` (Expression · 1 param) | `src/core/expression.cpp:765` | 1 | `//` Açúcar estructural DEC-06=B: los cuatro recíprocos son POW con expoente −1 sobre la función |
| `symmath::sech` (Expression · 1 param) | `src/core/expression.cpp:767` | 1 | ↪ doc na declaração (header) |
| `symmath::set_machine_precision` (void · 1 param) | `src/core/machine_precision.cpp:80` | 5 | ↪ doc na declaração (header) |
| `symmath::shift_left_one` (void · 2 param) | `src/core/integer.cpp:437` | 8 | `/**` Desloca um arranjo de palavras uma posição para a esquerda. |
| `symmath::span_bit_length` (std::size_t · 2 param) | `src/core/integer.cpp:401` | 10 | `/**` Conta os bits significativos de um arranjo de palavras. |
| `symmath::special_invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:178` | 55 | `/**` Verifica espécies restantes por suas regras próprias. |
| `symmath::sqrt` (Expression · 1 param) | `src/core/expression.cpp:760` | 1 | ↪ doc na declaração (header) |
| `symmath::structural_invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:131` | 41 | `/**` Verifica operadores e estruturas compostas por aridade. |
| `symmath::structural_less` (bool · 2 param) | `src/core/equivalence.cpp:380` | 3 | ↪ doc na declaração (header) |
| `symmath::structural_order` (int · 2 param) | `src/core/equivalence.cpp:351` | 28 | ↪ doc na declaração (header) |
| `symmath::sub_magnitude` (Limbs · 2 param) | `src/core/integer.cpp:227` | 17 | `/**` Subtrai duas magnitudes sem sinal. |
| `symmath::sub_padded` (void · 4 param) | `src/core/integer.cpp:453` | 15 | `/**` Subtrai um arranjo de outro in place com empréstimo encadeado. |
| `symmath::symbol` (Expression · 1 param) | `src/core/expression.cpp:570` | 15 | ↪ doc na declaração (header) |
| `symmath::symbol` (Expression · 1 param) | `src/core/expression.cpp:586` | 5 | ↪ doc na declaração (header) |
| `symmath::symbol_of` (Identifier · 1 param) | `src/core/symbol.cpp:10` | 3 | ↪ doc na declaração (header) |
| `symmath::term_invariants_hold` (bool · 1 param) | `src/core/node_invariants.cpp:83` | 42 | `/**` Verifica termos de função e modo de Hold. |
| `symmath::to_pair` (detail::Gauss · 1 param) | `src/core/gaussian_value.cpp:33` | 3 | `/**` Converte um GaussianValue no par interno do detalhe. |
| `symmath::transcendental_equivalence` (bool · 3 param) | `src/core/equivalence.cpp:190` | 6 | `/**` Prova equivalência por identidades transcendentais do catálogo. |
| `symmath::trap` ([[noreturn]] void · 2 param) | `src/core/trap.cpp:17` | 14 | `/**` Encerra o processo pelo gancho de plataforma, distinguindo parâmetro malformado de overflow. |
| `symmath::trim` (void · 1 param) | `src/core/integer.cpp:184` | 3 | `/**` Remove palavras zero do topo da magnitude. |
| `symmath::try_format_nonzero_inequality` (bool · 2 param) | `src/core/format.cpp:611` | 23 | `/**` Tenta formatar uma hipótese nonzero como desigualdades de raízes. |
| `symmath::view_arity_rejection` (void · 3 param) | `src/core/format.cpp:42` | 7 | `/**` Imprime uma recusa nomeada de aridade excedente para ramos de aridade fixa. |
| `symmath::with_penalty` (ComplexityFunction · 2 param) | `src/core/complexity.cpp:25` | 8 | ↪ doc na declaração (header) |
| `symmath::within_work_budget` (bool · 3 param) | `src/core/equivalence.cpp:43` | 3 | `/**` Testa se as árvores cabem no orçamento de trabalho. |
