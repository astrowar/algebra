# Medidas da camada de texto (host MinGW/x64, 2026-12-14)

## RAM estatica (estruturas fornecidas pelo chamador)
static core footprint: sizeof(sm_session)=13952 bytes

## Pilha por funcao do nucleo (-fstack-usage, bytes)
```
C:\dev\algebra\ui\src\render_2d.c:305:5:sm_render_2d	2688	static
C:\dev\algebra\ui\src\session.c:94:13:emit_result	1136	static
C:\dev\algebra\ui\src\session.c:541:6:sm_session_repl	768	static
C:\dev\algebra\ui\src\session.c:422:11:sm_session_run_line	752	static
C:\dev\algebra\ui\src\session.c:231:18:run_bare	672	static
C:\dev\algebra\ui\src\session.c:64:13:emit_err	256	static
C:\dev\algebra\ui\src\parser.c:494:15:parse_unary	240	static
C:\dev\algebra\ui\src\parser.c:603:8:sm_parse	208	static
C:\dev\algebra\ui\src\render_2d.c:207:13:d_expr	160	static
C:\dev\algebra\ui\src\parser.c:355:13:expect_close	160	static
C:\dev\algebra\ui\src\render_result.c:110:8:sm_render_result	144	static
C:\dev\algebra\ui\src\render_linear.c:131:8:sm_render_linear	144	static
```

## Tamanho compilado -Os + dead-strip (nucleo C99)
```
lineedit.c.obj       text=1476 data=0 bss=0
parser.c.obj         text=5452 data=0 bss=0
render_2d.c.obj      text=2472 data=0 bss=0
render_linear.c.obj  text=1360 data=0 bss=0
render_result.c.obj  text=1900 data=0 bss=0
session.c.obj        text=5104 data=0 bss=0
util.c.obj           text=748 data=0 bss=0
  30216	    132	    400	  30748	   781c	C:/Users/astro/AppData/Local/Temp/smu_demo_stripped.exe
```

## Pior caso de pilha (analise)
- Parser: cadeia por nivel de aninhamento cmp(96)+add(96)+mul(112)+unary(240)+power/primary(inlined ~200)
  ~= 750 B/nivel x SYM_UI_MAX_DEPTH(8) + sm_parse(400) ~= 6,4 KB — dentro do orcamento ESP32 3,5-8 KB.
- Sessao+editor (sem motor): run_line(~750)+emit_result(~1140)+edit feed(O(1)) ~= 2,5 KB.
- Render 2D: sm_render_2d(2688) + d_expr/m_expr recursivos (~160 B/nivel x profundidade <= 8) ~= 4,5 KB.
- Caminho COM adaptador: soma sessao + op_solve (sm_parse_ctx local ~4,7 KB + vetores heap) ~= 9-12 KB
  => hospede deve fornecer >= 16 KB de pilha quando o adaptador esta ligado ( registrado em porting.md ).
- Sem malloc obrigatorio em nenhum caminho: toda memoria vive nas estruturas fornecidas pelo chamador
  (sm_session 13,9 KB medido; reducível reduzindo os maximos de compilacao em sym/config.h).
