# Editores — a Jinga em VS Code, JetBrains e Neovim

O suporte a editor é um **servidor LSP sobre `vscode-languageserver`** — a
implementação de referência do protocolo, a mesma que as extensões sérias do
VS Code usam:

```bash
jinga-lsp               # instalado por `make install`; precisa de node
```

Ele fala **Language Server Protocol** por stdin/stdout, então serve qualquer
editor que seja cliente LSP — VS Code, Neovim, Helix, Emacs, JetBrains.

**No Windows** o `instalar.ps1` põe o `jinga-lsp.cmd` em
`%LOCALAPPDATA%\Programs\Jinga\bin` (no PATH do usuário) e o servidor em
`...\Jinga\share\jinga\lsp\server.js`. A extensão do VS Code acha o `.cmd` e
sobe esse `server.js` instalado com o node do próprio editor (o node não roda
um `.cmd` sem shell); o IntelliJ acha o `.cmd` pelo mesmo caminho e o roda
direto. Nos outros editores, aponte o comando pro `jinga-lsp.cmd` (ou
`node <...>\server.js --stdio`). O servidor acha o `jinga.exe` pelo PATH, sem
shell.

Os nomes de antes do rename continuam valendo: `poolscript-lsp`, `pool` e
`psl` seguem instalados como atalhos do mesmo binário, `POOLSCRIPT_HOME` ainda
é lida, `import poolscript.libs.X` ainda importa, e uma `~/.poolscript`
existente vira `~/.jinga` na primeira chamada do `jpkg` (com aviso).

**Por que não é escrito em Jinga.** Era, e o resultado foi ruim: o
servidor anterior implementava o protocolo à mão, anunciava QUATRO capacidades
e respondia `-32601` pra todo o resto — sem ir-pra-definição, sem outline, sem
signature help. E o pouco que fazia, fazia adivinhando com busca de string no
texto cru, o que dava:

| escrito no editor | o que acontecia |
|---|---|
| `import json as js` → `js.` | ZERO sugestão — o `as` era ignorado |
| `import random` | ZERO — lib instalada em `~/.jinga/libs` não era catalogada |
| `regex.sub("(", ` | o parêntese DENTRO DA STRING quebrava o detector |
| `f(` com `funct f(a, b)` | função LOCAL não oferecia parâmetro nenhum |
| `regex.sub("a", "b", ` | reoferecia os cinco parâmetros, inclusive os dois já dados |
| dentro de comentário | despejava a lista de módulos inteira |

Reimplementar protocolo não é onde está o valor. O que é NOSSO — e continua
sendo — é o conhecimento da linguagem, e esse vem do motor.

## O que ele entrega

- **completion type-aware** — a cadeia `conn = psodbc.connect()` →
  `DbConnection` → `cur = conn.cursor()` → `cur.` → `fetchall/fetchone/…`;
  membros de módulo (`regex.`); módulos e variáveis do arquivo quando não há
  receptor. Tipo desconhecido **não sugere nada** — zero método falso.

  Cada sugestão carrega três coisas, e é isso que a faz valer: o **nome**, a
  **assinatura real com o tipo de retorno** (`regex.compile(pattern) ->
  Pattern`) e a **frase da doc** explicando o que faz. Palavra da linguagem
  **não entra**: o editor já completa palavra do próprio buffer, e uma lista
  de `for`/`while` rotulada "palavra da linguagem" só empurra a sugestão útil
  pra baixo;
- **Entity: campos, métodos, `private` e herança.** `self.` dentro de um
  método lista os campos e métodos daquela Entity **e os herdados do pai**;
  `c = Conta(...)` seguido de `c.` lista os mesmos, agora **sem** os `private`
  — a mesma regra que a VM impõe em runtime (07-entity §7.6), porque o
  completion não pode contar uma história diferente da do motor. Conta como
  campo o declarado no corpo (`saldo: int` ou `int saldo`), o declarado no
  construtor (`private str nome = n`, §7.6.1) e o criado com `self.x = …`.
  Vale também pra Entity de **outro arquivo**, pelo `import`.

  Variável e campo (`self.x = …`) **sem tipo declarado** ganham o tipo da
  expressão atribuída, seja ela qual for: `con = psodbc.connect(...)`,
  `cur = con.cursor()` (construído de outra variável), `v = jinker.request`
  (valor de módulo), `y = x`, `x = x.upper()` (o `x` da direita é o de
  antes). `cur.` lista `execute/fetchall`; `self.con.cursor().` idem. A
  lista é só o que o tipo tem. Tipo sem métodos
  (`int`, `flo`, `bool`) e retorno que depende do conteúdo (`json.parse`,
  `list.pop`) não oferecem nada; o hover diz o tipo. Dentro de uma
  chamada (`connect(url=…`) os `nome=` que ainda faltam vêm no topo e o
  escopo inteiro vem junto — variável, parâmetro, campo `static` da
  classe pelo nome solto;
  método sem tipo de retorno declarado ganha o tipo dos `return` dele
  quando todos concordam. `base(` oferece os pais da Entity; `base().` /
  `base(Pai).` lista o que o pai tem, com o `__init__` (07-entity §7.5.2);
  hover em `base` mostra a seção. Item de lista/dict (`sys.argv[0].`) é de
  tipo desconhecido, texto indexado é texto; `str(x).` / `int(x).` começam
  a cadeia no tipo; `sys.stdout.` entra no submódulo. A linha que começa com
  `.` continua a expressão de cima (01-estrutura-lexica), inclusive várias
  continuações: o completion resolve a cadeia inteira, não o escopo solto.

  > O nome de Entity é `IDENT_UPPER` no lexer (§1.4) e o servidor exigia
  > `IDENT`. Uma linha — e com ela toda Entity, de todo arquivo, era invisível:
  > `self.` dava zero, `c.` dava zero, e o nome da classe não aparecia em lista
  > nenhuma.

- **escopo local** — parâmetro da funct que contém o cursor e variável ligada
  antes dele (atribuição, `for each`, desempacotamento), mais os **builtins**
  (`post`, `len`, `str`…) e as **palavras-chave** (`funct`, `if`, `for`…),
  que saem das tabelas do motor pelo `--metadata`. Módulo que o arquivo
  **não importou** não entra na lista: o servidor antigo despejava todo
  módulo do motor em qualquer ponto do arquivo. O lugar deles é depois do
  `import`, e é lá que estão;
- **`import`** — `import ` e `from ` oferecem os módulos do motor, as libs
  instaladas e os **arquivos e pastas** `.pr` ao lado do documento (`import
  pasta.` entra na pasta); `from X import ` oferece os **membros** de X —
  módulo, lib ou arquivo — menos os já listados;
- **escopo de bloco** — `if`/`while`/`for each`/`count each`/`try`/`catch`/
  `finally`/`case` abrem escopo próprio (4.6): o nome novo não vaza, o nome
  de fora recebe a escrita (write-through) e o laço reinicia o corpo a cada
  volta. `using` é a exceção — o `as` e o que nasce no corpo sobrevivem
  (4.8); `global` escreve no módulo. Passado o bloco, o hover do nome diz de
  que bloco ele era e que o bloco terminou; lido antes da linha que o liga
  (`prev`), diz em que linha ele nasce — nos dois casos sem mandar o usuário
  a um `NameError` (4.6.1/4.6.3);
- **todo receptor expõe o que é** — `x.` responde pelo tipo de `x`, venha de
  onde vier: declaração (`str s`), construção (`Jinker(…)`, `MailServer(…)`,
  `Rota()`), **literal** (`nome = "ana"` → métodos de `str`; `[…]`, `{…}`,
  `[1, 2].` → `list`, `(1, 2).` → `tup`, `"abc".` direto), retorno de método ou de funct com tipo declarado,
  `model` e `enum` do arquivo (`Rota.`, `Cor.`), `self.` com campos do corpo
  da classe, de `self.x = …` e os herdados. Receptor que existe mas cujo tipo
  é desconhecido (`for each x in …`) não recebe nada: desde o 18.0.0 nenhum
  membro vale pra todo valor;
- **hover de um valor apresenta o TIPO dele** — `Jinker nome` e, embaixo,
  o que `Jinker` é (quantos métodos), o resumo e o primeiro exemplo da
  página da doc; instância de Entity do arquivo mostra `class X { … }` com
  os membros; `int n` diz **sem membros**; retorno com mais de um tipo
  (`str|Process`) descreve cada lado. Não há mais apelido de tipo (a tabela
  `tipos_apelidos` do motor está vazia desde 2026-12-09; o hover responde pelos
  nomes canônicos que ela publica em `tipos_declaraveis`). O tipo primitivo (`str`, `int`, `list`, `dict`,
  `tup`, `byte`… os declaráveis que o `type()` devolve) diz `tipo primitivo`;
  o tipo do motor (`Jinker`, `Response`, `PoolFile`…) diz `tipo nativo`.
  `class` aparece só na classe escrita em Jinga;
- **hover de um nome da linguagem** — o builtin (`len`, `range`, `sum`…)
  mostra a assinatura e a página `docs/builtins/`; o nome de tipo mostra o
  tipo; `json.` sem `import json` diz que falta o import; `request` dentro de
  rota/middleware da jinker é o `RequestProxy` injetado, não o módulo cliente
  `request`. Nenhum nome que a linguagem liga sozinha cai no "rodando dá
  NameError";
- **hover do nome de um argumento nomeado** — `origins` em
  `cors(app, origins=lista)` é o parâmetro do chamado, não uma variável:
  `origins = Null`, "parâmetro de `cors`", com a assinatura. Vale no
  decorador (`@app.route("/chat", methods=["GET"])`), na chamada de várias
  linhas, no builtin, na funct e no construtor do arquivo. O nome que não é
  parâmetro diz isso e lista os parâmetros; o que um `**opcoes` recebe diz
  onde cai; o parâmetro de validação do campo de `model` (`length` em
  `nome: str(length=60)`) mostra o que ele confere. A ajuda de assinatura em
  `cors(` mostra `origins = Null`. A propriedade do motor sai sem
  parênteses (`r.status_code -> int`);
- **hover** — a assinatura real do método e o tipo que ele devolve, com a
  prosa da página `docs/…` achada pelo **caminho** (`jinker/request/get`;
  método de tipo em `docs/<tipo>/`, como `docs/str/upper/`, `docs/byte/decode/`).
  Sem página do membro, a prosa vem da linha da tabela da página do módulo/tipo
  (`sockets.SO_LINGER`, `sockets.socket`, `Response.get`); a constante sai como
  campo (`int sockets.SO_LINGER`), não como chamada.
  O receptor pode ser variável de tipo conhecido, **parâmetro tipado**
  (`byte raw` → `raw.split`), **literal** (`"x".encode`, `b"x".decode`) ou
  expressão de tipo **desconhecido** (`lines[1].decode`, `head.decode`): aí o
  hover não inventa o tipo — lista os tipos do motor que têm um membro com
  aquele nome, os declaráveis primeiro. Numa **palavra-chave** (`if`,
  `for each`, `try`, `funct`, `return`…) a seção de `docs/linguagem/` cujo
  título a traz em crase; numa variável, o tipo construído (`Jinker mapping`)
  e a linha; num parâmetro, `byte raw` e a funct dona; numa funct do arquivo,
  `int async funct f(...)` e o decorador em cima; num `model`, os campos;
  num `enum`, os membros com o valor de cada um; num membro de enum,
  `int User.idade = 17` e de qual enum é. O módulo na própria linha do
  `from X import`/`import X as Y` mostra a página dele; `__name__`, os
  `_match`/`_index`/`_count` do `count each`, `@dataentity` e o
  `static` de campo respondem como o motor os liga; o nome do campo, do
  método (`funct falar(self)`, o `__init__`) e do membro de enum na
  **declaração** mostra a assinatura dele; `raise Quebrou(...)` e
  `catch (Quebrou e)` dizem que o nome é o tipo literal da exceção (10.4.1);
  o `_` do `case` é o curinga que não liga nome (5.5).
  O hover **nunca fica em branco**: o nome que nada liga mesmo diz "não
  definido" (e, se um `import *` o deixou de fora por ser `private`, diz de
  qual módulo); membro que o tipo não tem
  diz `` `C` não tem `upper` `` e lista o que `C` tem; `lib.x` com `x`
  `private` na lib (funct, class, model, enum ou variável) diz que existe,
  mas é private, e a linha da declaração; dentro de uma string diz que é
  `str` (ou `byte`), com a página do tipo. O diagnóstico do acesso a um
  nome private traz a declaração como local relacionado (um clique até a
  lib);
- **outline** — a classe como um nó, com campos e métodos aninhados dentro;
- **diagnóstico** — `jinga --check` no arquivo, ao abrir e ao salvar, com linha
  e coluna do erro;
- **realce** — a gramática TextMate (`syntaxes/jinga.tmLanguage.json`)
  é **gerada** do `jinga --metadata` por `scripts/gera_realce.pr`: as listas de
  tipos, builtins e exceções saem das tabelas do motor, e o portão
  `gera_realce.pr --portao` reprova se o arquivo divergir do gerado. Nome novo
  na linguagem entra pintado ao regenerar; nenhuma lista é digitada à mão.

O modelo de tipos vem do **próprio binário** (`jinga --metadata`, lido das
tabelas do VM). Nada é digitado à mão, então nem o completion nem o hover
têm como divergir do motor.

A **prosa** vem de `docs/<escopo>/<nome>/<nome>.md` — a mesma página que o
`scripts/audita_doc.pr` confere contra o motor. Não há texto digitado no
servidor: se a doc muda, a sugestão muda junto; se a página não existe, a
sugestão vem sem prosa em vez de vir com invenção. É lido sob demanda e
memorizado, então completar `regex.` toca ~10 arquivos, não 353.

## VS Code

A extensão **Jinga** é o cliente: ela sobe o servidor e fala LSP com ele.
O servidor é o **`jinga-lsp` instalado** — o MESMO que o IntelliJ e o
Neovim sobem —, então um `make install` (ou o `instalar.sh`) atualiza os três
editores de uma vez; no VS Code, recarregue a janela depois. A extensão o
procura no PATH do editor e em `/usr/local/bin`, `/usr/bin`, `~/.local/bin`,
`~/bin`, `~/.jinga/bin` e `~/.poolscript/bin` (um VS Code aberto pelo menu não
herda o PATH do shell). Só quando não acha nenhum ela usa o `server.js` que vem
dentro da vsix, que é uma cópia de reserva e envelhece: o painel **Saída → Jinga**
diz, na primeira linha, qual dos dois subiu (`servidor: /usr/local/bin/jinga-lsp`
ou `servidor: embutido …`), e o servidor informa a versão do motor que usa.

Até 2026-09-21 a extensão subia SEMPRE o embutido, e o VS Code ficou dias
rodando um servidor de 17/09 enquanto o IntelliJ e o Neovim tinham as
correções — hover de model sem os parâmetros, static sem hover, import com
acento quebrado só nele.

Duas configurações existem, pra quando se está mexendo no servidor:

```json
{
  # roda o servidor direto do repositório, sem instalar
  "jinga.jinga": "/caminho/do/repo/pool",

  # desliga o servidor; sobra o realce da gramática, que é declarativo
  "jinga.lsp.ativo": false
}
```

> Depois de trocar o `extension.js`, o VS Code **precisa recarregar a janela**
> (`Ctrl+Shift+P` → *Developer: Reload Window*) — ele mantém a extensão antiga
> em memória — o processo antigo do servidor continua rodando até isso.

O painel **Saída → Jinga** mostra a conversa com o servidor; é o primeiro
lugar a olhar quando algo não vem — foi ele que mostrou o enquadramento
quebrado que derrubava o servidor a cada acento.

## Neovim

Nativo, sem plugin nenhum. A configuração pronta está em
`editor/nvim/jinga.lua` e se instala com:

```bash
make nvim          # vai pra ~/.config/nvim/init.lua
```

Se já existir um `init.lua` diferente, ele vira `init.lua.bak-<data>` e o novo
entra. **Antes o alvo recusava sobrescrever**, e o resultado foi o pior dos
dois mundos: a config da máquina ficou dias numa versão truncada — sem o
fechamento automático de `()`/`[]`/`{}` e sem o modo de edição permanente — e o
alvo dizia "não vou sobrescrever" toda vez, o que se lê como "está tudo certo".

O que a config entrega, além do LSP:

| | |
|---|---|
| menu de sugestão | abre **sozinho** enquanto se digita, como no VS Code (depois de um `.` ou de duas letras). `<C-Space>` força |
| `()` `[]` `{}` | fecham sozinhos; `)` sobre o fechamento já existente anda por cima; `<BS>` num par vazio apaga os dois |
| modo de edição | permanente — `Ctrl+S` salva, `Ctrl+Z` alterna |
| `K` / `gd` / `[d` `]d` | hover, ir pra definição, navegar diagnóstico |

O `completeopt` usa `noselect,noinsert`: o menu aparece, mas nada
é escrito no buffer até você escolher — o `<CR>` continua sendo quebra de linha.

O realce é o `syntax/jinga.vim`, espelho da gramática do VS Code: as
listas de tipos, apelidos, builtins e exceções são **geradas** pelo mesmo
`scripts/gera_realce.pr` (do `jinga --metadata`), e o portão do `make check`
reprova se divergirem. O Neovim traz `.pr` como SDL de fábrica; a config
declara a extensão como `jinga`, e sem ela o arquivo abre com o realce
errado — foi o que aconteceu com a config instalada antes desta, que ainda
só conhecia `.ps`.

O mínimo, se preferir montar a sua:

```lua
vim.filetype.add({ extension = { pr = "jinga" } })

vim.api.nvim_create_autocmd("FileType", {
  pattern = "jinga",
  callback = function()
    vim.lsp.start({
      name = "jinga",
      cmd = { "jinga-lsp" },             -- ou { "node", "<repo>/editor/vscode/server.js", "--stdio" }
      root_dir = vim.fs.dirname(vim.fs.find({ ".git" }, { upward = true })[1]),
    })
  end,
})
```

`editor/nvim/teste_nvim.sh` roda no `make check`: sobe um Neovim de verdade com
essa config, confere que os pares fecham, que o menu abre sozinho, que o
servidor anexa e que o completion responde. PULA sem `nvim`.

## Helix

Em `~/.config/helix/languages.toml`:

```toml
[language-server.jinga]
command = "node"
args = ["/caminho/do/repo/editor/vscode/server.js"]

[[language]]
name = "jinga"
file-types = ["pr"]
language-servers = ["jinga"]
```

## JetBrains (IntelliJ, PyCharm, …)

```bash
make intellij      # compila o plugin, sincroniza a gramática e instala
```

São três peças, e as três vêm do repositório:

| peça | o que dá | onde |
|---|---|---|
| plugin | realce do `.pr`, o servidor LSP declarado ao LSP4IJ, ícone, indentação no Enter, auto-fechamento de bracket/aspas com type-over | `editor/intellij/plugin` |
| bundle TextMate | a gramática do realce — **cópia** da do vsix, fonte única lá; vai **dentro do jar** | `editor/intellij/bundle` |
| LSP4IJ | o cliente LSP genérico do IDEA (plugin do marketplace); é a ele que o plugin da Jinga entrega o `jinga-lsp` | marketplace |

Depois do `make intellij`, **reinicie o IDEA** (plugin só carrega no boot).
O realce vem sozinho: o IDEA só colore com bundle TextMate *registrado*, e o
plugin registra o seu no boot (ponto de extensão
`com.intellij.textmate.bundleProvider`), extraindo-o para
`<sistema do IDEA>/jinga/Jinga.tmbundle`. Não há nada a adicionar
em `Settings → Editor → TextMate Bundles` — era esse passo manual que deixava
o `.pr` sem cor.

O LSP também vem sozinho: o plugin declara o servidor ao LSP4IJ (pontos de
extensão `com.redhat.devtools.lsp4ij.server` e `fileNamePatternMapping`,
`*.pr` com languageId `jinga`), com o caminho **absoluto** do
`jinga-lsp` e o do `jinga` em `initializationOptions` — o PATH do IDEA
aberto pelo desktop não é o do terminal. Precisa do plugin LSP4IJ instalado e
do `node` na máquina.

> **Migração:** quem cadastrou o servidor à mão (`Settings → Languages &
> Frameworks → Language Servers`, "Jinga") **apaga o cadastro** — o
> manual ainda mapeava `*.ps`, e era por isso que o `.pr` abria sem completion
> (só a de palavras do próprio IDEA); com os dois, sobem dois processos. O
> plugin avisa num balão se achar um.

Pra ver que respondeu: `View → Tool Windows → Language Servers` → Jinga
→ aba *Traces* (com *Trace: verbose* na aba *Debug*) mostra o `initialize`
com `initializationOptions.jinga`, o `didOpen` com `languageId: jinga` e
a resposta do `textDocument/completion`. Erro de registro do plugin vai pro
`idea.log`. O IDEA soma à lista a completion de palavras do próprio arquivo
(o VS Code a desliga; o IDEA não tem isso).

Quando o servidor não consegue rodar o `jinga` (fora do PATH do editor, por
exemplo), ele **avisa** o cliente (`window/showMessage`, balão no IDEA, toast
no VS Code) em vez de responder listas vazias em silêncio.

> O fonte do plugin morava em `ideia-icons/` e foi apagado junto com centenas
> de arquivos no commit `d91f2e9`. O `.jar` continuou instalado e funcionando,
> então nada acusou — mas sem o fonte ele não se reconstrói, não acompanha a
> gramática e não vai pra outra máquina. Um binário instalado não é uma
> entrega. O `build.sh` compila contra **stubs** (só as assinaturas usadas):
> não precisa de Gradle nem do SDK do IntelliJ, só de um `javac`.

## Tema

A gramática emite um escopo **próprio** para cada construção da linguagem
(`storage.type.function.jinga` para `funct`, `storage.type.class.jinga`
para `Entity`, `support.class.exception.jinga` para as exceções,
`string.quoted.bytes.jinga` para `b"..."`, …). Um tema comum só conhece os
escopos genéricos e pinta `if`, `funct`, `Entity`, `int` e `static` da mesma
cor. Por isso a extensão traz dois temas com regra para cada escopo — e o
portão `scripts/gera_realce.pr --portao` reprova escopo da gramática sem cor
neles.

**Jinga One Dark** (`Ctrl+K Ctrl+T`) — um papel, uma cor:

| papel | cor |
|---|---|
| controle (`if for while return try match import …`) | `#C678DD` (operador-palavra em itálico; verbos `PUSH GET POST` em negrito) |
| `funct` | `#E06C75` |
| nome de funct (declaração e chamada) | `#61AFEF` |
| `Entity class model enum` | `#D19A66` |
| nome da Entity/model (pai herdado em itálico) | `#E5C07B` |
| tipos (`str int byte list …`) e prefixo `f`/`r`/`b` | `#4EC9B0` |
| modificadores (`static nonnull private public`) | `#ABB2BF` itálico |
| builtins (`post len range …`) | `#DCDCAA` |
| exceções (`Exception ValueError …`) | `#F78C6C` |
| decorador (`@` e o nome) | `#FF79C6` |
| `self` | `#56B6C2` itálico |
| parâmetro | `#9CDCFE` |
| string · escape · chaves de interpolação | `#98C379` · `#56B6C2` · `#C678DD` |
| literal de bytes `b"..."` | `#B5CEA8` |
| número · `True False Null` | `#D19A66` · `#D19A66` itálico |
| operador de símbolo, pontuação, propriedade | `#ABB2BF` |
| dunder (`__name__ __init__`) | `#E5C07B` itálico |
| comentário | `#5C6370` itálico |

**Jinga C# Dark** — a paleta do C# no VS Code (`#569CD6` palavra da
linguagem e tipo primitivo, `#C586C0` controle, `#4EC9B0` nome de tipo e
exceção, `#DCDCAA` método, builtin e decorador, `#9CDCFE` parâmetro,
`#CE9178` string, `#D69D85` bytes, `#B5CEA8` número, `#6A9955` comentário).

Quem usa outro tema pode levar a paleta junto: copie as regras de
`editor/vscode/themes/jinga-one-dark.json` (as que começam com
`"Jinga:"`) para `editor.tokenColorCustomizations.textMateRules` no seu
`settings.json` — os escopos terminam em `.jinga`, então não tocam em
outra linguagem.

## Por dentro (pra quem mexe no repositório)

| Arquivo | O que é |
|---|---|
| `editor/vscode/server.js` | o servidor, sobre `vscode-languageserver` |
| `editor/vscode/extension.js` | o cliente do VS Code — só levanta o servidor |
| `editor/vscode/teste_servidor.js` | dirige o servidor como o editor faria e confere as respostas — inclusive como um cliente que não é o VS Code (initialize mínimo, URI `file:/` e percent-encoded, `jinga` ausente → aviso) |
| `editor/intellij/plugin/teste_intellij.sh` + `teste/ConfereLsp4ij.java` | o plugin contra os jars REAIS do IDEA e do LSP4IJ (o EP, a factory, o comando resolvido, as `initializationOptions`) e o `jinga-lsp` instalado respondendo ao LSP4J de verdade |

Os testes entram no `make check` (PULAM sem node/IDEA, dizendo que pularam).
Cada caso deles é uma das linhas da tabela lá em cima: são defeitos
reproduzidos, não features inventadas.

**A divisão, que é a razão do desenho:**

| camada | quem faz |
|---|---|
| protocolo | `vscode-languageserver` — sync incremental, capacidades, cancelamento |
| análise léxica | `jinga --tokens`, o lexer DE VERDADE. `STR` e `COMMENT` chegam como um token cada, então parêntese dentro de string ou comentário não existe como pontuação — a família inteira de defeitos de detecção some por construção |
| o que a linguagem tem | `jinga --metadata`, das tabelas do VM |
| diagnóstico | `jinga --check` |
| prosa | `docs/<escopo>/<nome>/<nome>.md` |

Nenhuma lista de módulo, método ou lib é digitada no servidor. Se o motor
ganha um método, o completion ganha junto, sem mudança no servidor.

O binário que o servidor consulta vem do cliente (`jinga.jinga`) ou do
PATH — apontar outro faria o completion descrever um motor diferente do que o
usuário roda.

Comandos do binário que existem pra servir o editor:

| Comando | Devolve |
|---|---|
| `jinga --metadata` | módulos, tipos e métodos, das tabelas do VM |
| `jinga --tokens [arq]` | `{"tokens":[…],"erros":[…]}` — tokens do lexer, com posição e tamanho |
| `jinga --ast [arq]` | a árvore do parser em JSON, com `erros` quando há |
| `jinga --contexto L:C [arq]` | o que o cursor toca naquela posição |
| `jinga --check [arq]` | o erro de compilação em JSON, com linha e coluna |
| `jinga --check a.pr b.pr …` | um JSON por linha, cada um com `"arquivo"` na frente; sai 1 se algum falhou |
| `jinga --check --path <arq>` | o mesmo, para um buffer não salvo que VALE como aquele arquivo |
| `jinga --bytecode [arq]` | o bytecode que o compilador gera, uma instrução por linha (`ip NOME arg ; significado`), por proto |

**Arquivo ou buffer.** Os quatro primeiros aceitam o caminho do arquivo; sem
caminho, leem o fonte da entrada padrão, que é como o editor manda o buffer
ainda não salvo. A opção vem ANTES do arquivo: depois do nome do programa,
tudo é `sys.argv` dele — `jinga tipos.pr --bytecode` entrega `--bytecode` ao
programa, não ao `jinga`. Um arquivo por vez: `--tokens`, `--ast`, `--bytecode` e
`--contexto` com arquivo a mais saem com uso errado (64); só o `--check`
confere vários. O arquivo que não abre (ou a entrada padrão que não se lê)
vem com o motivo, no formato de cada comando: no `--check`, `IOError` com a
frase (`nao consegui abrir 'x.pr'`, `nao consegui ler a entrada padrao`); no
`--tokens`, em `erros`; no `--contexto`, em `msg`.

**`--check --path`.** Sem o caminho, o motor não sabe onde o arquivo mora, e
os módulos vizinhos são procurados na pasta corrente, como o programa lido da
entrada padrão em outras linguagens. Com ele, `import util` ao lado resolve
igual ao arquivo salvo, de onde quer que se rode — é a forma que o servidor
usa.

```bash
printf 'import util\nutil.naoexiste()\n' | jinga --check --path src/main.pr
```

**Módulo que não existe.** O `--check` acusa `ImportError: No module named
'x'`, a mesma frase que aparece ao rodar, em `import x`, `from x import y` e
`from x import *`. Não acusa o import **opcional**: dentro de um `try` cujo
`catch` pega o `ImportError` (o tipo, um pai dele ou o catch sem tipo), o
programa roda e o catch trata. A exceção conhecida: módulo GERADO em tempo de
execução (o programa escreve o `.pr` e depois importa) é acusado pelo
checador, porque antes de rodar o arquivo não existe. Rodando, o cursor do
erro cai no nome do módulo, como no editor.

**Código pela metade.** Enquanto se digita, o arquivo passa a maior parte do
tempo inválido — e é exatamente aí que o editor precisa de resposta. Os
comandos de editor **não param no primeiro erro**:

- `--tokens` devolve os tokens das linhas boas; o trecho que o lexer não
  entendeu vira um token `ERRO`, e a lista `erros` diz o que sublinhar. String
  sem fechar vale até o fim da linha (a tripla, até o fim do arquivo).
- `--ast` devolve a árvore INTEIRA, com o que vem depois do erro: o statement
  quebrado é registrado em `erros` e o parser segue no próximo — no topo do
  arquivo **e dentro de bloco**. Uma linha quebrada no corpo de uma funct (ou
  de um `if`, de uma classe) não derruba a funct: ela continua na árvore com o
  resto do corpo, e nada do corpo vaza pro nível de cima.
- `--check` lista TODOS os erros de sintaxe em `erros`, os do lexer e os do
  parser juntos, na ordem do arquivo, como já fazia com os de tipo. Com
  sintaxe quebrada, a conferência de tipo não roda: o statement descartado
  levaria junto os nomes que ele liga, e cada uso viraria um "name is not
  defined" que não existe.
- cada item de `erros` traz `l2`/`c2`: a posição logo depois do último
  caractere do trecho acusado, como nos tokens e nos nós — o token, num
  erro de sintaxe (`x = = 2` → `"linha":1,"coluna":5,"l2":1,"c2":6`); o
  abridor, num grupo sem par; o nó inteiro, num erro de tipo (`int x =
  "abc"` → colunas 9 a 14, a string toda). `0` quando o motor não mediu.
  Com `--utf16`, `c2` sai convertido como `coluna`. O servidor sublinha de
  `coluna` até `c2`.

**Parêntese esquecido aberto.** Dentro de `(`, `[` e `{` de dicionário a
quebra de linha não conta, então um `(` sem par transformava o resto do
arquivo numa expressão só. Agora:

- o erro sai **no abridor** — `parentese '(' aberto nao foi fechado` (e
  `colchete '['...`, `chave '{'...`) —, uma vez por esquecimento: `funct f( {`
  é um `(` sem par, e o `{` colado nele não vira um segundo erro;
- o motor fecha o grupo e marca o ponto com um token `SINC` no `--tokens`
  (sem texto, `n` 0): num fechador que não casa (o `}` da funct com um `(`
  aberto dentro dela), no fim do arquivo, numa linha que só pode ser começo
  de declaração — `funct nome`, `int funct nome`, `class Nome`, `@decorador`,
  `import`, `from` — e numa linha que **volta à indentação da linha do
  abridor** (ou menos) sem começar com `)`, `]` ou `}`. Com isso a
  declaração de baixo volta pra árvore, e o `post(1)` embaixo de um
  `funct f( {` também: ele é a linha seguinte, não um argumento;
- o que o parser acusaria **entre** o abridor e o ponto onde o grupo fechou
  é sintoma do mesmo esquecimento e sai da lista (`funct f( {` não vira
  também um "esperado nome de parametro" no `{`). O que vem **depois** do
  fecho fica: `x = = 2` na linha de baixo é um erro por si só e aparece.

**String sem fechar é a causa.** A string que não fecha engole o que vinha
depois da aspa — o `)`, a vírgula, o `{` de um cabeçalho. O erro sai **na
aspa que abriu** (`string nao fechada antes da quebra de linha`, com o trecho
até o fim da linha), e o que ela engoliu não vira erro: o grupo que ficou sem
fechador não é acusado, e o que o parser acharia de errado no comando dela
sai da lista. Se ela engoliu o `{` de um `if`, o corpo e o `}` vão junto. Um
erro em outro comando continua aparecendo.

**Um erro só, na causa.** Também saem da lista: o 2º erro inventado depois de
um bloco de `:` recusado (`if x > 3:` e a linha recuada), o que o parser diria
no mesmo ponto em que o lexer já acusou um caractere (o `$`, o espaço
invisível, o acento num nome) e o parêntese "aberto" falso que um escape
inválido dentro de string produzia. O erro no fim do arquivo cai no fim do
último token, nunca numa linha que o arquivo não tem; e o de um cabeçalho sem
`{` cai no fim da linha dele, não no começo.

As duas regras (declaração e indentação) são palpite, e por isso só valem
na segunda passada e só pros grupos que a primeira passada achou sem par:
arquivo válido nunca passa por elas, um grupo que fecha direito nunca é
tocado, e o `--check` não recusa continuação válida como `f(1,\n  class=2)`
(palavra-chave como argumento nomeado), `f(\n1,\n2)` (continuação sem
indentação, dentro de um grupo que fecha) nem `h(funct(v) {\n  funct
interna() {...}\n})` (declaração dentro do corpo de uma lambda).

**Rodando, o mesmo erro.** `jinga arquivo.pr` não recupera (para no primeiro
erro), mas a frase e a posição são as do editor: quando o parser para dentro
de um grupo que o modo de recuperação fecharia à força, o motor acusa o
abridor — `parentese '(' aberto nao foi fechado` em 2:8 pra `funct f( {`, e
não "esperado nome de parametro" no `{`. Vale pro programa e pro módulo
importado (`mq: parentese '(' aberto nao foi fechado`, com o quadro de
dentro do módulo).

Rodar o programa (`jinga arquivo.pr`) continua parando no primeiro erro — e o
`(` esquecido também é acusado nele, não na linha de baixo. O erro de
sintaxe que rodar mostra é **sempre o primeiro da lista do `--check`**:
quando a compilação falha por sintaxe, o fonte passa de novo pelo lexer e
pelo parser com recuperação, como no `--check`, e sai o primeiro da lista
junta. Vale também pro módulo importado, o `--bytecode` e o `-o`. Antes, sem
recuperação, o parser lia os tokens só até o erro do lexer e o terminal
podia mostrar o sintoma: com um erro de sintaxe numa linha e um caractere
inválido mais abaixo saía o de baixo, e `int x<U+00A0>= 1` dava "declaracao
de variavel exige '='" no `x` em vez do espaço invisível.

**Onde cada coisa TERMINA.** Todo token do `--tokens` e todo nó do `--ast`
trazem `l2` e `c2`: a linha e a coluna logo depois do último caractere. Sem
elas o editor só sabia onde começa — sublinhava um caractere, e uma string de
três linhas ou um comentário de bloco não tinham fim nenhum pra dobrar. O que
não ocupa texto (`INDENT`, `DEDENT`, `SINC`) acaba onde começa; o token de
dentro da f-string traz o fim na posição do arquivo; e os `erros` do
`--tokens` e do `--ast` trazem o fim do trecho quando ele é medido.

```bash
$ printf 'x = "ab"\n' | jinga --tokens
{"tokens":[{"t":"IDENT","l":1,"c":1,"n":1,"l2":1,"c2":2,"v":"x"},…,
           {"t":"STR","l":1,"c":5,"n":4,"l2":1,"c2":9,"v":"ab"},…]}
```

**Dentro da f-string.** A f-string é UM token, mas o que está entre `{}` é
código. O token dela traz `interp`, o intervalo de cada interpolação — é com
ele que o editor sabe que ali não vale a regra de "cursor dentro de string",
inclusive no espaço entre os tokens e com a chave ainda aberta, que é como o
arquivo fica enquanto se digita:

```bash
$ printf 'post(f"oi {x}")\n' | jinga --tokens
{"t":"FSTRING","l":1,"c":6,"n":9,"l2":1,"c2":15,
 "interp":[{"l":1,"c":12,"l2":1,"c2":13}],"v":"oi {x}"}
```

O `--tokens` publica também os tokens de dentro, marcados com `"em":"fstring"`
e com a posição real no fonte (quem só quer o realce de string ignora esses).
O `--ast` traz as expressões como nós filhos do literal, em `lista`:

```bash
$ printf 'post(f"oi {n.upper()}")\n' | jinga --ast
… {"k":"Literal","l":1,"c":6,"l2":1,"c2":23,"texto":"oi {n.upper()}",
   "lista":[{"k":"Call","l":1,"c":19,…}]}
```

**Unidade das posições.** Linha e coluna começam em 1 e contam CARACTERE (code
point), não byte nem unidade UTF-16. O protocolo LSP conta UTF-16: cada
caractere fora do plano básico vale 2 lá e 1 aqui (para texto acentuado as
duas contagens coincidem).

Com `--utf16`, o motor entrega e aceita a contagem do protocolo, e o cliente
não converte nada. Vale em `--tokens`, `--ast`, `--contexto` e `--check` — na
saída inteira, inclusive nos `erros` e na `coluna_arquivo` do módulo
importado que não compila, e, no `--contexto`, também na coluna que se pede.
No `--tokens` o `n` (o tamanho do token) vai na mesma conta: numa string com
um caractere fora do plano básico, `n` e `c2 - c` dão o mesmo número.

```bash
$ printf 'a = "x"\npost(a)\n' | jinga --tokens --utf16
```

O `--contexto` responde `topo`, `membro` (com `receptor` ou `tipo`), `nenhum`,
`decorador`, `import`, `texto` (o cursor está dentro de uma string) e
`comentario`. Dentro de `{}` de uma f-string ele resolve o que está lá como
código. Quando o cursor está dentro de uma funct ou classe, vem também
`escopo` (`C.m`).
