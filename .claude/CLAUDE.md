# Ordem em vigor (decisão do Kleber, 2026-10-16)

**Nada novo entra na Jinga até a correção da base que já existe estar
finalizada.** A base é o `main` (17.0.19). Esta ordem só muda por escrito
dele, neste arquivo.

## O que a sessão faz

1. Lê `notas/CORRECAO-BASE.md`: é a lista única dos defeitos da base, um por
   item, com o programa que mostra o erro e o que a doc promete.
2. Pega o próximo item da lista e conserta. Lote pequeno, plano antes
   (`EnterPlanMode`), aprovação dele, depois o código.
3. **Erro novo = teste novo.** Todo defeito consertado entra como caso fixo na
   suíte (`teste/casos_*.c`), no MESMO commit do conserto, com a saída exata.
   Defeito achado no caminho entra na lista e no conserto; nunca "pra depois".
4. Antes de dizer "pronto": roda o programa do item, com e sem JIT (`bin/testar`
   e `JINGA_JIT=0 bin/testar`), e mostra a saída. Diz o que rodou e o que não
   rodou. Sem isso, não está pronto.
5. **Os portões rodam a cada commit** (decisão dele de 2026-10-17, depois do
   `forAll`): a doc inteira é teste (P1), o checador e o motor concordam (P2),
   o editor e o motor concordam (P3), e a gramática gera programas (P4).
   Estão em `notas/PORTOES.md`, no `make check`. O que eles acham entra na
   lista, e falha conhecida aponta o item aberto.
6. Quando a lista zerar e os portões estiverem verdes, roda a sonda com
   agentes pelo método em `notas/SONDA-METODO.md`. Duas sondas seguidas sem
   defeito novo = base finalizada. Só então ele decide o que entra.

## O critério

O que a doc de cada módulo promete, o motor cumpre, para qualquer programa:
no `--check` e rodando, com o JIT ligado e desligado. Nenhum programa de
pessoa é régua; a régua é a doc. Onde a doc e o motor divergem, o item diz
qual dos dois está errado e ele decide.

## Proibido

- Propor outro método, outro plano ou outra ordem de trabalho. O método está
  escrito; a sessão executa.
- Recurso novo, sintaxe nova, módulo novo, lib nova.
- Mexer no ramo `obra/c1` (a biblioteca do C, parada) ou fazer merge dele.
- Dizer que algo está pronto sem ter rodado.

## Onde está cada coisa

- `notas/CORRECAO-BASE.md`: a lista (os portões e a sonda escrevem, o conserto risca).
- `notas/PORTOES.md`: os portões mecânicos, o que cada um confere e o que achou na entrada.
- `notas/SONDA-METODO.md`: como a sonda com agentes roda (quem olha o quê, como confirma).
- `notas/PLANO-TOKENS-SIMBOLOS.md` e `notas/ESTADO-TOKENS-SIMBOLOS.md`: o plano
  e o checkpoint do ramo `obra/tokens-tipados` (tokens com `PSSym`). Em
  2026-11-29: fases 1–2 concluídas, fase 3 quase fechada; sem link/teste no
  sandbox.
- `JINGA-TUDO.md` 6.2: o estado medido e o histórico de versões.
- As regras de trabalho dele (português, sem emoji, Jinga tipada, só Edit/Write,
  commit só com os arquivos do lote, bump a cada alteração, doc no mesmo
  commit) continuam valendo e estão na memória da sessão.

## O binário do PATH (decisão dele, 2026-11-12)

**Todo binário estável sai para o PATH na hora, com `sudo make install`.** Os
portões chamam `jinga` (do PATH) milhares de vezes; com o binário velho lá,
eles não terminam ou dão resultado errado, e o defeito parece ser do motor.

Em 2026-11-12 o PATH estava em 20.0.1 (de 29/10) e o código em 20.0.27. O
portão da gramática e o P3 "travavam" — levou uma sessão para descobrir que
era só o binário.

Antes de rodar qualquer portão, e depois de todo commit que mexa no motor:

1. `jinga --version` e `bin/pool --version` têm que dizer o MESMO número;
2. se não, `sudo make install` antes de tudo;
3. no codespace também (`sudo make install`, e o `npm install` do editor).

## O codespace (instrução dele, 2026-11-17)

O `make check` não cabe no tempo desta máquina local: ele passa de 120 s e o
terminal corta. **Rode no codespace, pelo `gh`**, não na máquina local:

```bash
gh codespace ssh -c symmetrical-space-goldfish-r4qqr6jxxppvcpvg7 -- \
  'cd /workspaces/poolscript && make check'
```

O codespace é `symmetrical-space-goldfish-r4qqr6jxxppvcpvg7`
(`kleberDevion/poolscript`, ramo `main`). Antes de rodar, lá dentro valem as
regras acima: `git pull`, `sudo make install` e `npm install` do editor.

O `check` inteiro leva ~20 min lá (o P3 sozinho, 702 s: 1334 blocos, 10611
hovers). Deixar no servidor, gravando o log, e ler depois — a saída do P3 só
sai no fim:

```bash
gh codespace ssh -c symmetrical-space-goldfish-r4qqr6jxxppvcpvg7 -- \
  'cd /workspaces/poolscript && setsid bash -c "(make check > /tmp/check.log 2>&1; echo RC=\$? >> /tmp/check.log) &"'
gh codespace ssh -c symmetrical-space-goldfish-r4qqr6jxxppvcpvg7 -- 'tail -3 /tmp/check.log'
```

Medido em 2026-11-17 (20.0.50, após a Fase 0): **RC=0**, suíte 10402/10402
com e sem JIT, unidade 249, P1–P4 com 0 falhas conhecidas, exemplos 11
rodados + 1 `PROPOSTA` (`types.pr`), e2e local ok.
