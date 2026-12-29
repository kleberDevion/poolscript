/*
 * Cliente LSP da Jinga para o VS Code.
 *
 * Este arquivo é o soquete: quem faz o trabalho é `server.js`, sobre
 * `vscode-languageserver` — a implementação de REFERÊNCIA do protocolo. O
 * cérebro da linguagem continua sendo o motor (`jinga --metadata`, `--tokens`,
 * `--check`); nada de lista de método escrita à mão.
 *
 * `"jinga.lsp.ativo": false` desliga e sobra só o realce da gramática,
 * que é declarativo. `"jinga.jinga"` aponta o binário quando ele não está
 * no PATH.
 */
const path = require('path');
const fs = require('fs');
const os = require('os');
const net = require('net');
const { spawn } = require('child_process');
const vscode = require('vscode');
const { workspace, window, commands, debug, languages } = vscode;
const { LanguageClient, TransportKind } = require('vscode-languageclient/node');

let cliente;
let saidaDebug;

// O binário da linguagem. O servidor pergunta TUDO pra ele — módulos, tokens,
// diagnóstico — então apontar pro `jinga` errado faz o completion descrever um
// motor que não é o que o usuário roda.
const WIN = process.platform === 'win32';

function jingaBin() {
  const dado = workspace.getConfiguration('jinga').get('jinga');
  if (typeof dado === 'string' && dado.trim()) return dado.trim();
  /* Caminho ABSOLUTO primeiro, como o `jingaLsp()` abaixo: `spawn` do binário
   * não passa por shell, então o nome `<seco>` só acharia pelo PATH do editor —
   * que pode não ter /usr/bin (VS Code aberto pelo menu) ou ser enxuto. */
  const casa = os.homedir();
  const fixas = WIN
    ? [path.join(process.env.LOCALAPPDATA || path.join(casa, 'AppData', 'Local'), 'Programs', 'Jinga', 'bin'),
       path.join(casa, '.jinga', 'bin')]
    : ['/usr/bin', '/usr/local/bin', path.join(casa, '.local', 'bin'),
       path.join(casa, 'bin'), path.join(casa, '.jinga', 'bin'),
       path.join(casa, '.poolscript', 'bin')];
  const pastas = (process.env.PATH || '').split(path.delimiter).filter(Boolean).concat(fixas);
  const nomes = WIN ? ['jinga.cmd', 'jinga.exe'] : ['jinga', 'pool'];
  for (const p of pastas) {
    for (const nome of nomes) {
      const c = path.join(p, nome);
      try {
        if (!WIN) fs.accessSync(c, fs.constants.X_OK);
        if (fs.statSync(c).isFile()) return c;
      } catch (_) { /* segue */ }
    }
  }
  return 'jinga';
}

// O `jinga-lsp` instalado, em caminho absoluto: o PATH do editor e as
// pastas onde o `make install`/`instalar.sh` o põem — a mesma busca do
// cliente do IntelliJ (editor/intellij/plugin/.../PoolLspFactory.java). Um
// VS Code aberto pelo menu não herda o PATH do shell, e ~/.local/bin fica de
// fora dele. `poolscript-lsp` é o nome de antes do rename: uma instalação
// antiga ainda vale, e ela entra depois do nome de hoje em CADA pasta.
// `null` quando não há nenhum executável.
// No Windows o `jinga-lsp` é um `.cmd` (instalar.ps1), na pasta que o
// instalador põe no PATH do usuário (%LOCALAPPDATA%\Programs\Jinga\bin).
function jingaLsp() {
  const casa = os.homedir();
  const fixas = WIN
    ? [path.join(process.env.LOCALAPPDATA || path.join(casa, 'AppData', 'Local'), 'Programs', 'Jinga', 'bin'),
       path.join(casa, '.jinga', 'bin')]
    : ['/usr/local/bin', '/usr/bin', path.join(casa, '.local', 'bin'),
       path.join(casa, 'bin'), path.join(casa, '.jinga', 'bin'),
       path.join(casa, '.poolscript', 'bin')];
  const pastas = (process.env.PATH || '').split(path.delimiter).filter(Boolean).concat(fixas);
  const nomes = WIN ? ['jinga-lsp.cmd', 'poolscript-lsp.cmd'] : ['jinga-lsp', 'poolscript-lsp'];
  for (const p of pastas) {
    for (const nome of nomes) {
      const c = path.join(p, nome);
      try {
        if (!WIN) fs.accessSync(c, fs.constants.X_OK);
        if (fs.statSync(c).isFile()) return c;
      } catch (_) { /* segue */ }
    }
  }
  return null;
}



/* Roda o arquivo do editor num painel de saída.
 *
 * Sem shell nenhum: `spawn` do binário direto, com o caminho absoluto e o `cwd`
 * na pasta do arquivo. Antes o comando ia como texto pro terminal integrado
 * (`cd '...'` e `'jinga' 't.pr'`), e dependia do shell que abriu o terminal —
 * num bash com o caminho antigo em cache (ou PATH enxuto) saía "bash:
 * /usr/local/bin/jinga: Arquivo ou diretório inexistente". Com `spawn` roda em
 * qualquer shell (bash, zsh, fish, PowerShell) e em qualquer lugar.
 *
 * Salva antes de rodar — rodar a versão em disco enquanto o editor mostra
 * outra é a forma mais rápida de perseguir um erro que já foi corrigido. */
let saidaRodar;
async function rodarArquivo() {
  const ed = window.activeTextEditor;
  if (!ed) {
    window.showWarningMessage('Jinga: nenhum arquivo aberto pra rodar.');
    return;
  }
  const doc = ed.document;
  if (doc.languageId !== 'jinga') {
    window.showWarningMessage('Jinga: este arquivo não é .pr.');
    return;
  }
  if (doc.isUntitled) {
    window.showWarningMessage('Jinga: salve o arquivo antes de rodar.');
    return;
  }
  if (doc.isDirty) await doc.save();

  const arq = doc.uri.fsPath;
  /* `cwd` na pasta do arquivo: caminho relativo do programa (`os.readFile`,
   * `import` por caminho) sai do diretório atual, então rodar da raiz do
   * projeto acharia arquivo diferente do que o programa espera. */
  const dir = path.dirname(arq);
  const bin = jingaBin();
  if (!fs.existsSync(bin)) {
    window.showErrorMessage('Jinga: não achei o binário da linguagem (jinga). '
      + 'Instale-o (make install) ou aponte o caminho em jinga.jinga.');
    return;
  }

  if (!saidaRodar) saidaRodar = window.createOutputChannel('Jinga (rodar)');
  saidaRodar.show(true);
  saidaRodar.appendLine('$ ' + bin + ' ' + arq);
  /* No Windows o `jinga` instalado é um `.cmd` (instalar.ps1): `spawn` direto
   * de `.cmd` dá EINVAL; lá vai por `cmd.exe /d /s /c` com o caminho entre
   * aspas. No resto é `spawn` direto do executável, sem shell. */
  const proc = WIN
    ? spawn(process.env.ComSpec || 'cmd.exe', ['/d', '/s', '/c', '"' + bin + '" "' + arq + '"'], { cwd: dir })
    : spawn(bin, [arq], { cwd: dir });
  proc.stdout.on('data', (d) => saidaRodar.append(String(d)));
  proc.stderr.on('data', (d) => saidaRodar.append(String(d)));
  proc.on('error', (e) => window.showErrorMessage('Jinga: não consegui rodar o motor — ' + e.message));
  proc.on('close', (codigo) => saidaRodar.appendLine('\n[sai com ' + codigo + ']'));
}

/* Começa uma sessão de depuração no arquivo do editor.
 *
 * Existe pra ficar ao lado do "Rodar" no topo do editor: quem está com o
 * arquivo aberto quer escolher entre rodar e depurar ali, não decorar que o
 * atalho global é F5. Salva antes, pelo mesmo motivo do `rodarArquivo` —
 * depurar a versão em disco enquanto o editor mostra outra é perseguir um erro
 * que já foi corrigido. */
async function depurarArquivo() {
  const ed = window.activeTextEditor;
  if (!ed) {
    window.showWarningMessage('Jinga: nenhum arquivo aberto pra depurar.');
    return;
  }
  const doc = ed.document;
  if (doc.languageId !== 'jinga') {
    window.showWarningMessage('Jinga: este arquivo não é .pr.');
    return;
  }
  if (doc.isUntitled) {
    window.showWarningMessage('Jinga: salve o arquivo antes de depurar.');
    return;
  }
  if (doc.isDirty) await doc.save();

  const arq = doc.uri.fsPath;
  const pasta = workspace.getWorkspaceFolder(doc.uri);
  await debug.startDebugging(pasta, {
    type: 'jinga',
    request: 'launch',
    name: 'Depurar ' + path.basename(arq),
    programa: arq,
    cwd: path.dirname(arq)
  });
}

/* ── `Rodar | Depurar` em cima do ponto de entrada ──────────────────────────
 *
 * O mesmo lugar em que o Java põe o `Run | Debug` acima do `main`: quem abriu o
 * arquivo age ali, sem procurar botão no topo nem decorar atalho.
 *
 * A âncora é o `if __name__ == "main" {`, que é onde um programa Jinga
 * começa de verdade. Sem essa guarda o arquivo roda de cima a baixo, e aí a
 * âncora é a primeira linha com código — pôr na linha 1 fixa deixaria a lente
 * flutuando acima de comentário de cabeçalho, longe do que ela executa.
 *
 * Sem regex, como o resto da extensão: são três testes de texto.
 */
function linhaDeEntrada(texto) {
  const linhas = texto.split('\n');
  for (let i = 0; i < linhas.length; i++) {
    const t = linhas[i].trim();
    if (t.startsWith('if') && t.includes('__name__') && t.includes('main')) return i;
  }
  for (let i = 0; i < linhas.length; i++) {
    const t = linhas[i].trim();
    if (t.length > 0 && !t.startsWith('#')) return i;
  }
  return -1;
}

const provedorLentes = {
  provideCodeLenses(doc) {
    const alvo = linhaDeEntrada(doc.getText());
    if (alvo < 0) return [];
    const faixa = new vscode.Range(alvo, 0, alvo, 0);
    return [
      new vscode.CodeLens(faixa, { title: 'Rodar',   command: 'jinga.rodar' }),
      new vscode.CodeLens(faixa, { title: 'Depurar', command: 'jinga.depurar' })
    ];
  }
};

/* ── depurador ──────────────────────────────────────────────────────────────
 *
 * Quem fala o Debug Adapter Protocol é o MOTOR (`pool --debug <porta>`), não
 * este arquivo: só a VM sabe onde a execução está, que frames existem e qual
 * variável mora em qual slot num dado ponto — o slot é reaproveitado entre
 * blocos, e uma cópia dessa regra aqui erraria calada. A extensão só escolhe
 * uma porta livre, sobe o processo e liga o VS Code nele.
 */

/* Uma porta livre, perguntando ao sistema em vez de chutar um número: porta
 * fixa colide quando se depura dois arquivos ao mesmo tempo. */
function portaLivre() {
  return new Promise((ok, falhou) => {
    const s = net.createServer();
    s.on('error', falhou);
    s.listen(0, '127.0.0.1', () => {
      const p = s.address().port;
      s.close(() => ok(p));
    });
  });
}

/* Espera o motor abrir a porta. O VS Code conecta assim que a fábrica retorna,
 * e o processo leva alguns milissegundos pra escutar — devolver antes disso dá
 * "connection refused" na cara do usuário, sem explicação. */
function esperaPorta(porta, prazoMs) {
  const limite = Date.now() + prazoMs;
  return new Promise((ok, falhou) => {
    const tenta = () => {
      const c = net.connect(porta, '127.0.0.1');
      c.on('connect', () => { c.destroy(); ok(); });
      c.on('error', () => {
        c.destroy();
        if (Date.now() > limite) falhou(new Error('o motor não abriu a porta ' + porta));
        else setTimeout(tenta, 50);
      });
    };
    tenta();
  });
}

const fabricaAdaptador = {
  async createDebugAdapterDescriptor(sessao) {
    const cfg = sessao.configuration;
    const programa = cfg.programa;
    if (!programa) {
      window.showErrorMessage('Jinga: a configuração de depuração não diz qual arquivo rodar.');
      return null;
    }
    const porta = await portaLivre();
    const cwd = cfg.cwd || path.dirname(programa);
    const args = ['--debug', String(porta), programa].concat(cfg.args || []);

    if (!saidaDebug) saidaDebug = window.createOutputChannel('Jinga (depuração)');
    saidaDebug.show(true);
    saidaDebug.appendLine('$ ' + jingaBin() + ' ' + args.join(' '));

    /* No Windows o `jinga` instalado é um `.cmd`: `spawn` direto dá EINVAL,
     * então vai por `cmd.exe /d /s /c` (com cada argumento entre aspas). No
     * resto é `spawn` direto do executável, sem shell. */
    const bin = jingaBin();
    const proc = WIN
      ? spawn(process.env.ComSpec || 'cmd.exe',
              ['/d', '/s', '/c', '"' + bin + '" ' + args.map((a) => '"' + a + '"').join(' ')],
              { cwd })
      : spawn(bin, args, { cwd });
    /* A saída do PROGRAMA vai pra este painel. Ela não pode ir pelo protocolo:
     * o DAP tem socket próprio justamente pra um `post()` no meio de uma
     * mensagem não quebrar o enquadramento. */
    proc.stdout.on('data', (d) => saidaDebug.append(String(d)));
    proc.stderr.on('data', (d) => saidaDebug.append(String(d)));
    proc.on('error', (e) => window.showErrorMessage('Jinga: não consegui rodar o motor — ' + e.message));

    try {
      await esperaPorta(porta, 10000);
    } catch (e) {
      proc.kill();
      window.showErrorMessage('Jinga: ' + e.message);
      return null;
    }
    return new vscode.DebugAdapterServer(porta);
  }
};

/* ── gráfico de execução ────────────────────────────────────────────────────
 *
 * Por onde o programa passou, e em que linha ele quebrou. O motor acumula as
 * arestas (linha → linha) durante a execução e as entrega no pedido
 * `jingaGrafico`; aresta repetida vira contador, então um laço de um
 * milhão de voltas é uma seta com peso, não um milhão de setas.
 */
let ultimoGrafico = null;

/* Sem regex: escapar HTML aqui é troca de literais, e é assim que o resto da
 * extensão faz. */
function escapaHtml(s) {
  return String(s)
    .split('&').join('&amp;')
    .split('<').join('&lt;')
    .split('>').join('&gt;')
    .split('"').join('&quot;');
}

function chaveNo(n) { return n.proto + ':' + n.linha; }

/* Desenha em SVG montado à mão. Nada de biblioteca de grafo: a webview do VS
 * Code não busca script de fora, e embutir uma só pra empilhar caixas custaria
 * mais do que o desenho. */
function svgDoGrafico(g) {
  const nos = g.nos || [];
  const arestas = g.arestas || [];
  if (!nos.length) return '<p>O programa não chegou a executar linha nenhuma.</p>';

  /* Ordem de execução: começa por um nó que ninguém aponta (a primeira linha) e
   * segue as arestas. Sobrando nó solto, ele entra no fim — melhor mostrar
   * fora de ordem do que sumir com ele. */
  const porChave = new Map();
  for (const n of nos) porChave.set(chaveNo(n), n);
  const apontados = new Set();
  for (const a of arestas) apontados.add(chaveNo(a.para));

  const ordem = [];
  const posto = new Set();
  const poe = (c) => {
    if (!c || posto.has(c) || !porChave.has(c)) return;
    posto.add(c); ordem.push(porChave.get(c));
    for (const a of arestas) if (chaveNo(a.de) === c) poe(chaveNo(a.para));
  };
  for (const n of nos) if (!apontados.has(chaveNo(n))) poe(chaveNo(n));
  for (const n of nos) poe(chaveNo(n));

  const ALT = 34, TOPO = 20, ESQ = 150, LARG = 300;
  const y = new Map();
  ordem.forEach((n, i) => y.set(chaveNo(n), TOPO + i * ALT));
  const altura = TOPO + ordem.length * ALT + 20;

  let s = '<svg width="100%" viewBox="0 0 ' + (ESQ + LARG + 60) + ' ' + altura
        + '" xmlns="http://www.w3.org/2000/svg">';
  s += '<defs><marker id="seta" markerWidth="8" markerHeight="8" refX="7" refY="3"'
     + ' orient="auto"><path d="M0,0 L0,6 L7,3 z" fill="currentColor"/></marker></defs>';

  /* Setas primeiro, pra ficarem ATRÁS das caixas. */
  for (const a of arestas) {
    const ya = y.get(chaveNo(a.de)), yb = y.get(chaveNo(a.para));
    if (ya === undefined || yb === undefined) continue;
    const volta = yb <= ya;                    /* aresta pra trás = laço */
    const x = ESQ - 14;
    const desvio = volta ? -34 : -14;
    s += '<path d="M' + x + ',' + (ya + 12) + ' C' + (x + desvio) + ',' + (ya + 12)
       + ' ' + (x + desvio) + ',' + (yb + 12) + ' ' + x + ',' + (yb + 12) + '"'
       + ' fill="none" stroke="currentColor" stroke-opacity="' + (volta ? 0.65 : 0.35)
       + '" marker-end="url(#seta)"/>';
    if (a.vezes > 1) {
      s += '<text x="' + (x + desvio - 4) + '" y="' + ((ya + yb) / 2 + 16)
         + '" font-size="10" text-anchor="end" fill="currentColor" opacity="0.7">'
         + a.vezes + '×</text>';
    }
  }

  for (const n of ordem) {
    const yy = y.get(chaveNo(n));
    const quebrou = n.quebrou === true;
    s += '<rect x="' + ESQ + '" y="' + yy + '" width="' + LARG + '" height="24" rx="4"'
       + ' fill="' + (quebrou ? 'var(--vscode-inputValidation-errorBackground)'
                              : 'var(--vscode-editorWidget-background)') + '"'
       + ' stroke="' + (quebrou ? 'var(--vscode-errorForeground)'
                                : 'var(--vscode-editorWidget-border)') + '"/>';
    const rotulo = (n.nome || '<module>') + '  linha ' + n.linha
                 + (quebrou ? '   ← quebrou aqui' : '');
    s += '<text x="' + (ESQ + 8) + '" y="' + (yy + 16) + '" font-size="12"'
       + ' fill="' + (quebrou ? 'var(--vscode-errorForeground)'
                              : 'var(--vscode-foreground)') + '">'
       + escapaHtml(rotulo) + '</text>';
  }
  s += '</svg>';
  return s;
}

function mostraGrafico(g) {
  const painel = window.createWebviewPanel(
    'jingaGrafico', 'Jinga: gráfico de execução',
    vscode.ViewColumn.Beside, {});
  const quebrou = g.quebrou && g.quebrou.linha > 0;
  painel.webview.html =
    '<!doctype html><meta charset="utf-8">'
    + '<style>body{font-family:var(--vscode-font-family);color:var(--vscode-foreground);'
    + 'background:var(--vscode-editor-background);padding:12px}'
    + 'h2{font-size:13px;font-weight:600;margin:0 0 4px}'
    + 'p{font-size:12px;opacity:.8;margin:0 0 12px}</style>'
    + '<h2>Caminho da execução</h2>'
    + '<p>' + (quebrou
        ? 'O programa quebrou na linha ' + g.quebrou.linha + ', marcada em vermelho.'
        : 'O programa terminou sem erro.')
    + ' As setas à esquerda são os saltos; <em>N×</em> é quantas vezes o mesmo salto aconteceu.</p>'
    + svgDoGrafico(g);
}

/* Pega o gráfico ANTES de a sessão fechar: depois do `terminated` o VS Code
 * desconecta, e aí não há mais a quem perguntar. */
const fabricaRastreador = {
  createDebugAdapterTracker(sessao) {
    return {
      async onDidSendMessage(m) {
        if (!m || m.type !== 'event' || m.event !== 'terminated') return;
        try {
          const g = await sessao.customRequest('jingaGrafico');
          ultimoGrafico = g;
          /* Abre sozinho só quando quebrou — que é o caso em que o gráfico
           * responde a pergunta que a pessoa tem na hora. Sem erro, ela abre
           * pelo comando quando quiser. */
          if (g && g.quebrou && g.quebrou.linha > 0) mostraGrafico(g);
        } catch (e) {
          /* sessão já fechada: o comando ainda mostra o último capturado */
        }
      }
    };
  }
};

function comandoGrafico() {
  if (!ultimoGrafico) {
    window.showInformationMessage(
      'Jinga: rode uma sessão de depuração primeiro — o gráfico é o caminho que ela percorreu.');
    return;
  }
  mostraGrafico(ultimoGrafico);
}

const provedorConfig = {
  /* Sem `launch.json`, F5 num .pr aberto tem que funcionar: o VS Code chama
   * aqui com uma configuração vazia, e é este preenchimento que evita obrigar
   * o usuário a escrever um arquivo de configuração pra depurar um arquivo. */
  resolveDebugConfiguration(pasta, cfg) {
    if (!cfg.type && !cfg.request && !cfg.name) {
      const ed = window.activeTextEditor;
      if (ed && ed.document.languageId === 'jinga') {
        cfg.type = 'jinga';
        cfg.name = 'Depurar o arquivo aberto';
        cfg.request = 'launch';
        cfg.programa = ed.document.uri.fsPath;
      }
    }
    if (!cfg.programa) {
      window.showWarningMessage('Jinga: abra um .pr para depurar.');
      return undefined;
    }
    /* O motor lê o nome do PROTOCOLO (`stopOnEntry`); a configuração é escrita
     * em português. A tradução mora aqui, num lugar só. */
    if (cfg.pararNaEntrada) cfg.stopOnEntry = true;
    return cfg;
  }
};

function activate(context) {
  /* Os comandos ficam FORA do `if` do LSP: quem desliga o servidor de
   * linguagem não está pedindo pra perder o botão de rodar. */
  context.subscriptions.push(commands.registerCommand('jinga.rodar', rodarArquivo));
  context.subscriptions.push(commands.registerCommand('jinga.depurar', depurarArquivo));
  context.subscriptions.push(
    languages.registerCodeLensProvider(
      [{ language: 'jinga' }], provedorLentes));
  context.subscriptions.push(
    commands.registerCommand('jinga.grafico', comandoGrafico),
    debug.registerDebugConfigurationProvider('jinga', provedorConfig),
    debug.registerDebugAdapterDescriptorFactory('jinga', fabricaAdaptador),
    debug.registerDebugAdapterTrackerFactory('jinga', fabricaRastreador));

  if (!workspace.getConfiguration('jinga').get('lsp.ativo')) return;

  // O servidor é o `jinga-lsp` INSTALADO — o mesmo que o IntelliJ e o
  // Neovim sobem —, pra que um `make install` atualize os três editores de
  // uma vez. Antes subia sempre o `server.js` embutido na vsix; a vsix não é
  // reempacotada a cada mudança do servidor, e o VS Code ficou rodando o de
  // 17/09 enquanto os outros dois tinham as correções (19 de 187 checagens
  // falhavam nele). O embutido fica de reserva, pra máquina sem `make install`.
  const lsp = jingaLsp();
  const embutido = path.join(__dirname, 'server.js');
  /* No Windows o `jinga-lsp` é um `.cmd`, que o node não sobe sem shell: o
   * cliente roda o `server.js` INSTALADO ao lado dele (bin\..\share\jinga\lsp)
   * como módulo — o mesmo servidor, com o node do próprio editor. */
  let instalado = null;
  if (lsp && WIN) {
    const srv = path.join(path.dirname(lsp), '..', 'share', 'jinga', 'lsp', 'server.js');
    try { if (fs.statSync(srv).isFile()) instalado = srv; } catch (_) { /* fica o embutido */ }
  }
  const servidor = (lsp && !WIN)
    ? { run:   { command: lsp, transport: TransportKind.stdio },
        debug: { command: lsp, transport: TransportKind.stdio } }
    : { run:   { module: instalado || embutido, transport: TransportKind.stdio },
        debug: { module: instalado || embutido, transport: TransportKind.stdio,
                 options: { execArgv: ['--nolazy', '--inspect=6009'] } } };

  const cliente_opts = {
    documentSelector: [
      { scheme: 'file', language: 'jinga' },
    ],
    synchronize: { fileEvents: workspace.createFileSystemWatcher('**/*.pr') },
    outputChannelName: 'Jinga',
    initializationOptions: { jinga: jingaBin() },
  };

  cliente = new LanguageClient('jinga', 'Jinga', servidor, cliente_opts);
  // qual servidor subiu, no painel de saída "Jinga"
  cliente.outputChannel.appendLine('servidor: ' + ((lsp && !WIN) ? lsp : instalado
    || `embutido (${embutido}) — jinga-lsp não achado`));

  cliente.start().catch((e) => {
    // Falhar calado deixaria o usuário sem completion sem saber por quê.
    window.showErrorMessage(
      `Jinga: o servidor de linguagem não subiu. Confira se o \`jinga\` está ` +
      `no PATH (ou aponte \`jinga.jinga\`). Detalhe: ${e.message}`
    );
  });

  context.subscriptions.push({ dispose: () => cliente && cliente.stop() });
}

function deactivate() {
  return cliente ? cliente.stop() : undefined;
}

module.exports = { activate, deactivate };
