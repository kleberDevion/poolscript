# Limitações da Jinga para replicar o Next.js (projeto Flast)

Notas obtidas ao construir o **Flast** (`frameworks/Flast/`), um framework
que replica o Next.js App Router (file-system routing, layouts, loading,
error, not-found, route handlers, middleware, redirects, CSS, JSX em
`.fhx`, LSP).  Cada item tem: o que falhou, como foi contornado, e o
caminho ideal para a linguagem suportar nativamente.

Data: 2026-12-22 — testado com `jinga` (vm/jinga_vm.c, vm/jinker.c).

---

## Estado em 2026-12-28

Fila priorizada e estado consolidado: `notas/PENDENCIAS.md`.
Resolvidos no motor depois deste levantamento (`00a7e977`, `d77f932c`,
`5ad0b907`): 3 (catch-all), 4 (`request.query`), 5 (`html`/`send` com
`content_type`), 10 (`str.substr`), 14 (estático antes de parâmetro), 16
(`os.glob`) e a parte de `sys.stdin` do 18 (`is_eof`). Também feito:
pacote `__init__.pr` (`5ad0b907`), que atende parte do 2. Continuam
pendentes de motor: 1, 2 (import dinâmico), 7, 8, 13, 17 e 19; o 9 é
esclarecimento de documentação; o 12 e o 15 não são lacunas do motor.

## 1. Parser: JSX (`<Tag>`) não é aceito **— PENDENTE**

- **Falha**: `<Div class="x">{nome}</Div>` e `<>...</>` dão *SyntaxError* no
  parser (docs/linguagem não definem JSX; `vm/ps_parser.c` não tem token `<`
  de tag).
- **Contorno**: transpilador externo `tools/flast-jsx.pr` que lê `.fhx`
  (extensão própria, para não brigar com LSPs de JS) e gera Jinga puro:
  - `<Div class="x">{nome}</Div>` → `_JsxTag("div", {"class": "x"}, [nome])`
  - `<Titulo texto="x"/>` → `_JsxComp(Titulo, {"texto": "x"}, [])`
  - `<>...</>` → `_JsxFrag([...])`; `{...spread}` → `_JsxSpread(props, ...)`
  - Tags conhecidas (Div/H1/P...) viram `_JsxTag` minúsculo; nomes com
    Maiúscula fora da lista viram componente.
  - O `flast build` transpila `app/**/*.fhx` → `flast.gerado/app/**/*.pr`.
- **Ideal**: suporte nativo a JSX/FHX no parser (ou um hook de
  pré-processamento por extensão), ou um `import` de transpilador.

## 2. Import é estático e só no nível de módulo **— PARCIAL (pacotes `__init__.pr` feitos em `5ad0b907`; import dinâmico pendente)**

- **Falha**: `import` dentro de `funct` é rejeitado pelo parser (import
  deve estar no nível de módulo).  Não existe `import (variavel)` nem
  `importlib` / `eval` dinâmico.
- **Contorno**: o `flast build` gera `flast.carregadores.pr` com **um
  `from '<arquivo>' import ... as alias` por arquivo** e uma funct
  `Carregar()` que registra todos no framework via `_RegistraPage`,
  `_RegistraRoute`, etc.  Sem build, nenhuma página é carregada.
- **Ideal**: `import` dinâmico `import Arquivo as Nome` (`import(caminho)`)
  para roteadores file-system nativos sem codegen.

## 3. Jinker não tem catch-all (e só casa 1 path param por segmento) **— FEITO em `00a7e977` (`/<*resto>`)**

- **Falha**: `/a/<resto>` só casa UM segmento (comportamento de `<x>`);
  não existe `/a/<*resto>` para pegar `a/b/c/d`.
- **Contorno**: o Flast casa a URL inteira no seu próprio router
  (`framework/router.pr`: `Casa`, `Ordena`, catch-all `[...Slug]`) e
  registra no jinker fallbacks `/<a1>` … `/<a8>` (todos os verbos) que
  chamam `Despachar` com `request.path`.  Profundidade > 8 segmentos não
  casa e cai no 404 do jinker.
- **Ideal**: catch-all nativo no jinker (ex.: `/<*resto>`), ou um
  `app.fallback(handler)` global.

## 4. `RequestProxy` não expõe a lista de chaves da query string **— FEITO em `00a7e977` (`request.query()`; teste `d77f932c`)**

- **Falha**: `request` tem `.get(chave)`, `.path_param(nome)`,
  `.header(nome)`, `.cookie(nome)`, `.get_json()`, `.text()`, `.headers`
  (dict), `.method`, `.path` — mas **não** tem `.query`/`.get_query()`
  nem forma de listar as chaves da query string.
- **Contorno**: `Ctx["search"]`/`Ctx["query"]` ficam vazios; a leitura é
  sob demanda via `Q(Ctx, "chave", "padrao")` (usa `request.get`).
  `Ctx["req"]` guarda o RequestProxy.
- **Ideal**: `request.query` (dict) ou `request.get_query()`.

## 5. `JinkerResponse.send()` força `Content-Type: text/plain` **— FEITO em `00a7e977` (`send(..., content_type)` e `.html()`)**

- **Falha**: `.send(corpo, status)` define `ctype = text/plain` por
  padrão; para HTML precisa `.header("Content-Type", "text/html; charset=utf-8")`
  **depois** do `send` (o `.header` funciona, mas a ordem importa).
- **Contorno**: helper `RespHtml(corpo, status)` que faz
  `send(...).header("Content-Type", "text/html; charset=utf-8")`.
- **Ideal**: `.send(corpo, status, content_type)` / `.html()` no
  JinkerResponse.

## 6. `JinkerResponse.header()` + Set-Cookie **— NÃO É PENDÊNCIA: `JinkerResponse.cookie()` existe**

- `.header("Set-Cookie", ...)` funciona; para múltiplos cookies é preciso
  chamar `header` várias vezes no mesmo objeto.  Não há `.cookie()`
  específico no Response.  Documentado em `AplicarCabecalhos`.

## 7. `Object` (e tipos em geral) não aceita `Null` — e `Null` não é tipo **— PENDENTE (decisão de linguagem: Nullable/T?)**

- **Falha**: `Object X = Null` é *erro de compilador* ("atribuicao
  incompativel"); variável tipada (`str X = Null`, etc.) não aceita Null.
  Não existe `Object?` / `Nullable<T>` / união.
- **Contorno**: variáveis que podem valer Null são declaradas **sem tipo**
  (o compilador fixa o tipo na primeira atribuição não-nula e aceita
  Null depois); parâmetros idem.  Em toda a API do Flast: `Object` só onde
  o valor nunca é Null; sem tipo em `Params`, `Filho`, `Props`, `Body`,
  `Extra`, etc.
- **Ideal**: tipo `Nullable<T>` / `T?`, ou uma variante oficial (`Talvez`).

## 8. Não existe `import * as` (namespace) **— PENDENTE (recusa explícita; ver `docs/linguagem/09-imports.md`)**

- **Falha**: `from './x' import * as NS` é rejeitado (só
  `import x`/`from x import nome as alias` por nome).
- **Contorno**: o gerador importa cada símbolo com alias único
  (`Render as R_3`, `Handle as H_7`, `Get as V_2_Get`).
- **Ideal**: `import * as NS` (módulos como objeto).

## 9. `catch` precisa de tipo + nome (e o tipo precisa existir) **— DOC: `catch (e)` minúsculo funciona; `catch (E)` maiúsculo é lido como tipo**

- **Falha**: `try { ... } catch (E) { }` deixa `E` não declarada.  É preciso
  declarar antes: `E = ""` → `catch (E)`, ou usar tipo: `catch (Exception E)`,
  `catch (RuntimeError E)`, ou `catch ()` (sem nome).  `raise` de string
  exige `E` declarada antes.  Erros de runtime (divisão por zero,
  `d["nao_existe"]`) só são capturados por `catch (Exception E)`.
- **Contorno**: todo `catch` do framework usa `catch (Exception E)` com
  `E` sempre usada no bloco (ou `catch (Exception E) { }`).
- **Ideal**: `catch (E)` que declara automaticamente (como Python/JS).

## 10. `str` não tem `.substr()` **— FEITO em `00a7e977`**

- **Falha**: `s.substr(1, 3)` não existe (erro).  O corte é por slice
  `s[1:]`, `s[a:b]`, `s[:n]`.
- **Contorno**: slices em todo o framework (router, parsing de cookie, etc.).

## 11. `str.replace` tem assinatura inesperada **— RESOLVIDO na doc: omitir/negativo troca tudo; `count=0` não troca**

- **Falha**: `s.replace("a", "b", 0)` não "troca todas"; o 3º argumento é
  contagem (0 = 0 trocas).  `s.replace("a", "b")` (2 args) troca tudo.
- **Contorno**: `replace("route.", "", 1)` (1 ocorrência) ou 2 args.
  Vale revisar o doc de `replace` (contagem com default 0 é confusa).

## 12. Não há funções variádicas (`...args`) nem sobrecarga **— PARCIAL/NÃO BLOQUEANTE: o motor tem `*args`/`**kwarg`; `...args` não é sintaxe e não há sobrecarga**

- **Falha**: `funct Tag(nome, ...filhos)` não existe; não dá para
  `Div({...}, filho1, filho2)`.
- **Contorno**: API com lista de filhos: `Div(props, [filho1, filho2])`;
  `Filhos(...)` achata **qualquer** valor (str, int, list aninhada, Null,
  dict com "html", funct), sem o usuário precisar testar tipo.
- **Ideal**: variáddicos (`*args`) — simplificaria o JSX.

## 13. Sem classes para componentes **— PENDENTE (Flast é SSR; SPA/estado é outro projeto)**

- **Falha**: componentes são `funct` (não há classe com estado/hooks).
- **Contorno**: componente = `funct(Props: dict) -> str`, com
  `Componente(...)`, `Compor(...)`, `ParaCada`, `Se`, `Fragmento`
  (helpers em `framework/component.pr` e `framework/jsx.pr`).
- **Ideal**: classes/estado/reatividade (SPA) — o Flast é SSR.

## 14. Jinker não serve `static/` se houver rota catch-all **— FEITO em `00a7e977` (estático antes de parâmetro; literal antes de tudo)**

- **Falha**: o jinker serve `/static/*` da pasta `static/` sozinho, mas um
  catch-all registrado (`/<a1>`) pega `/static/app.css` antes.
- **Contorno**: `Despachar` intercepta `/static/<rel>` e lê `os.readFile`
  de `<base>/static/`, adivinhando MIME por extensão (`MimeDe`); bloqueia
  `..` (path traversal).
- **Ideal**: precedência de estáticos sobre rotas, ou API explícita
  `app.static("/static", "static")`.

## 15. Sem `print` — a saída é `post(...)` **— NÃO É PENDÊNCIA (decisão da linguagem)**

- **Falha**: `print(...)` não é builtin (erro de nome).
- **Contorno**: `post(...)` para logs (ex.: `_AnotaErro`).

## 16. Sem `os.glob` / listagem recursiva **— FEITO em `00a7e977`/`d77f932c` (`os.glob(padrao)`)**

- **Falha**: só `os.ls(dir)` (não recursivo) e `os.isdir`/`os.isfile`/
  `os.exists`.  Não há glob.
- **Contorno**: `framework/router.pr` anda com `os.ls` + `Walk` recursivo
  e classifica por nome de arquivo (`page.pr`, `route.pr`, `layout.pr`,
  `loading.pr`, `error.pr`, `not-found.pr`, `middleware.pr`,
  `route.<NNN>.pr`).
- **Ideal**: `os.glob("**/*.pr")` ou callback de walk.

## 17. Diretório base do script (`sys.argv[0]`) **— PENDENTE (`__file__`/`sys.script_dir`)**

- O `Create()` descobre a pasta do projeto via `os.pathFolder(sys.argv[0])`
  com try/catch.  Funcionou, mas `argv[0]` pode ser relativo ao **cwd** —
  por isso o gerador grava caminhos **absolutos** em `flast.carregadores.pr`
  (e `_DefineAppDir`).
- **Ideal**: `__file__` / `sys.script_dir`.

## 18. LSP para `.fhx` **— PARCIAL: `sys.stdin.is_eof` FEITO (`d77f932c`); LSP é do lado do Flast**

- O editor não entende `.fhx` (nem deve: a extensão evita conflito com
  LSP de JS/TS e com o parser Jinga, que não aceita `<`).
- **Feito em Jinga**: `tools/flast-lsp.pr` — LSP JSON-RPC sobre stdio
  (`sys.stdin.readline()`/`read(n)`, `sys.stdout.write`,
  `json.parse/stringify`):
  - `completion` (tags HTML + componentes do projeto),
  - `hover` (doc de tag/atributo/assinatura do componente),
  - `diagnostics` (tag não fechada/fechamento errado, via parser do transpilador),
  - `documentSymbol`, `definition` (acha a `funct` do componente no projeto).
- **Ideal**: uma LSP oficial .pr também, para completar o hover/def.
- **Nota da implementação em Jinga**: `sys.stdin.readline()` devolve `""`
  tanto para linha vazia quanto para EOF (não há `is_eof`); foi preciso
  decidir pelo `Content-Length` (buffer) para saber se é separador ou fim.
  Documentar isso em `docs/sys/stdin` ajudaria.
- **Nota**: `sys.argv` funciona em scripts (`jinga tools/flast-build.pr
  exemplo`), o que permitiu portar build/transpilador/LSP para Jinga sem
  Python.

## 19. Tipos literais do JSX / f-strings **— PENDENTE (escape automático é do Flast/JSX)**

- No `.fhx` o texto entre tags é literal; `{expr}` vira expressao Jinga.  Usei
  `H(x)` (`Esc(x)`) para escapar.  Não há interpolação automática.
- **Ideal**: escape automático de `{expr}` em texto JSX (como o React).

---

## Resumo: o que foi contornado e como

| # | Falha na Jinga | Contorno no Flast |
|---|----------------|-------------------|
| 1 | Sem JSX no parser | transpilador `.fhx` → `_JsxTag/_JsxComp/_JsxFrag` (`tools/flast-jsx.pr` + `jinga tools/flast-build.pr`) |
| 2 | Import estático/só topo | `flast build` (em Jinga) gera `flast.carregadores.pr` com 1 import por arquivo |
| 3 | Jinker sem catch-all | router próprio em Jinga + fallbacks `/<a1>..<a8>` |
| 4 | Sem listar query | `Q(Ctx, chave, padrao)` via `request.get` |
| 5 | `send` força text/plain | `RespHtml(...)` com header depois |
| 7 | `Object` rejeita Null | var sem tipo / `Object` só sem Null |
| 8 | Sem `import * as` | alias único por símbolo no gerador |
| 9 | `catch` exige tipo+nome | `catch (Exception E)` em todo o framework |
| 10 | Sem `str.substr` | slices `s[a:b]` |
| 11 | `replace` com contagem | 2 args ou contagem 1 |
| 12 | Sem variadics | `Div(props, [filhos])` + `Filhos()` achatando tudo |
| 14 | static vs catch-all | `ServirStatic` no `Despachar` |
| 15 | Sem `print` | `post()` |
| 16 | Sem glob | `Walk` recursivo com `os.ls` |
| 20 | `request` espera IPv6 ~10s antes de cair p/ IPv4 | **FEITO**: happy-eyeballs no `libhttp.c` (`tcp_conecta_lista`) |

## 20. `request` (HTTP cliente) espera timeout de IPv6 antes de cair para IPv4 **— FEITO (happy-eyeballs no `libhttp.c`)**

- Sintoma original: host com AAAA que não responde (ex.: `api.megalink.net.br`, AAAA
  `2804:1288:a:6::25` e A `191.242.216.25`) fazia **toda** chamada pagar **~10 s** —
  `curl -4` = 35 ms contra `curl -6` = 12 s; `request.get(url, timeout=5)` = 10 184 ms.
- Causa real (no `libhttp.c`, não no DNS): `tcp_conecta` percorria a lista do
  `getaddrinfo` em SÉRIE com `SO_RCVTIMEO`/`poll(timeout)` — o connect ao AAAA
  esperava o `timeout=` inteiro antes de tentar o IPv4 que respondia na hora.
  O DNS resolvia em milissegundos (por isso `curl -4` era rápido).
- Conserto em `libs/libhttp.c`: `tcp_conecta_lista` dispara os connects por família
  em paralelo (não-bloqueante + `poll(POLLOUT)` + `SO_ERROR`): a família que vem
  PRIMEIRO na lista do sistema sai na hora, a outra sai depois de
  `HE_ATRASO_MS` (250 ms) ou assim que a primeira falhar; a primeira que abrir
  ganha e o socket volta a bloqueante antes do TLS. O `timeout=` continua valendo
  para o connect inteiro e para leitura/escrita.
- Verificado em 2026-12-28: `request.get("https://api.megalink.net.br/invoices",
  timeout=5)` = 404 em 30–38 ms (era 10 046 ms); `localhost` com o servidor
  pendurado em `::1` e respondendo em `127.0.0.1` responde em < 1 s (`jinker_roda`).
- Também corrigido de quebra no mesmo arquivo: URL com IPv6 literal (`http://[::1]:N/`)
  no `parse_url` (o `Host` vai entre colchetes, RFC 7230).
