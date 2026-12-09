# Diagnóstico das exceções no Jinga/PoolScript

Data: 2026-12-08
Repositório: `kleberDevion/poolscript`
Main consultada: commit `5c1f60f235840a85d7913454f742be27d84ed54a`
Comparação anterior: commit `91548f089777ff2f8ad9dbc23fe7a9f1b77dc0c8` (anterior às PRs #12 e #13)

## Conclusão objetiva

Não foi reproduzida regressão no mecanismo de `raise`, `try`, `catch` ou `finally` entre os dois binários testados.

Nos testes realizados:

- `raise IOError('Erro:')` funciona no nível superior e dentro de função.
- `raise IndexError` sem mensagem funciona, mas produzia uma mensagem vazia depois de `IndexError:` (corrigido — ver "Correções aplicadas" abaixo).
- O traceback dentro de função contém tanto a chamada externa quanto a linha interna do `raise`.
- As saídas completas da main atual e do commit anterior às PRs #12/#13 foram idênticas nos casos comparados.
- O script fornecido também executou os dois ramos de `raise` quando recebeu argumentos que levavam a esses ramos.
- `catch (Tipo)` sem variável, `catch ()` sem nada, `raise` de variável que guarda exceção e `catch` da família pegando o filho (`catch (Exception e)` pega `IOError`) foram testados e funcionam — descartada a hipótese de que o `catch` por tipo estivesse quebrado.

Isso não prova que a instalação local usada para observar o problema esteja correta. Prova que o mecanismo não regrediu, que há dois problemas concretos no script analisado (condição de quantidade de argumentos e exceções sem mensagem útil) e que a linguagem, na época, deixava o segundo sair "sem explicação nenhuma".

## Alterações recentes e relação com exceções

As mudanças das PRs #12 e #13 estão presentes na main testada. Elas alteram:

- PR #12: escolha do diretório do spool de download em `request_comum`.
- PR #13: resposta HTTP em `ps_jk_responde` e correspondência de rotas em `jk_serve_uma`.

Essas alterações não modificam a implementação de `raise`, `try`, `catch`, `finally` ou a construção de tracebacks. Isso reduz a possibilidade de relação direta, mas não substitui teste do binário exato que apresenta o problema localmente.

## Teste 1 — `raise` no nível superior

Arquivo `ex1.pr`:

```pool
raise IOError('Erro:')
```

Saída nos dois binários:

```text
IOError: Erro:
  em ex1.pr, linha 1
  | raise IOError('Erro:')
  | ^^^
```

Resultado: a exceção é levantada, o tipo é preservado, a mensagem aparece e a linha/coluna é apontada.

## Teste 2 — `raise IndexError` sem mensagem

Arquivo `ex2.pr`:

```pool
raise IndexError
```

Saída nos dois binários:

```text
IndexError: 
  em ex2.pr, linha 1
  | raise IndexError
  | ^^^
```

Resultado: a exceção funciona, mas sua mensagem é vazia porque nenhuma mensagem foi fornecida.

Esse comportamento explica um erro que visualmente parece "sem explicação nenhuma, só apontando linha e coluna". Para obter diagnóstico útil, o script precisa fornecer a mensagem, por exemplo:

```pool
raise IndexError('uso: install.pr <install|uninstall> <biblioteca> [extra]')
```

## Teste 3 — `raise` dentro de função

Arquivo `ex3.pr`:

```pool
funct main() {
    raise IOError('Erro:')
}
main()
```

Saída completa da main atual:

```text
IOError: Erro:

Traceback (arquivo mais recente por último):
  em ex3.pr, linha 4
  | main()
  | ^^^
  em ex3.pr, linha 2
  |     raise IOError('Erro:')
  |     ^^^
```

A saída completa do binário anterior às PRs #12/#13 foi idêntica.

### Correção de uma falsa pista durante a investigação

Em uma primeira execução, a saída foi limitada com `head -6`. Isso cortou justamente o segundo frame e fez parecer que a linha do `raise` tinha desaparecido da main atual.

A comparação foi refeita sem truncamento. O frame não estava ausente; havia sido cortado pelo comando de inspeção. Portanto, essa falsa pista não deve ser tratada como defeito da linguagem.

## Teste 4 — script fornecido

O script foi salvo sem alterações como `install.pr`. Como o módulo real `untils` não estava disponível no ambiente de teste, foi usado apenas este stub local para permitir a análise do fluxo:

```pool
class Until {
    @static
    funct length(list l) { return len(l) }
}
```

Esse stub não faz parte do diagnóstico do módulo `untils`; ele só substitui `Until.length` por `len` para executar o restante do script.

Sem esse módulo, a primeira execução parou corretamente em:

```text
ImportError: No module named 'untils'
  em install.pr, linha 5
  | import untils
  |        ^^^
```

Esse `ImportError` é uma limitação do ambiente de teste, não evidência de defeito na instalação do usuário.

### Execução que cai no `raise IOError`

Comando:

```sh
pool install.pr prog install some lib
```

Saída:

```text
IOError: Erro:

Traceback (arquivo mais recente por último):
  em install.pr, linha 48
  | }; main()
  | ^^^
  em install.pr, linha 44
  |             raise IOError('Erro:')
```

O `raise IOError('Erro:')` foi executado porque `args[1]` era `prog`, não `install` nem `uninstall`.

### Execução que cai no `raise IndexError`

Comando:

```sh
pool install.pr prog install
```

Saída:

```text
IndexError: 

Traceback (arquivo mais recente por último):
  em install.pr, linha 48
  | }; main()
  | ^^^
  em install.pr, linha 47
  |     raise IndexError
```

Nesse caso, `sys.argv` tinha três elementos. A condição `Until.length(args) > 3` era falsa e o fluxo chegava ao `raise IndexError` final, sem mensagem.

## Descoberta importante sobre `sys.argv`

Teste separado:

```pool
import sys
post(sys.argv)
```

Comando:

```sh
pool argv.pr install exemplo extra
```

Saída:

```text
['argv.pr', 'install', 'exemplo', 'extra']
```

Portanto, no binário testado:

- `args[0]`: nome do script;
- `args[1]`: primeiro argumento depois do script;
- `args[2]`: segundo argumento depois do script;
- `args[3]`: terceiro argumento depois do script.

## Problema concreto no script: exige um argumento extra

O script usa:

```pool
str name = args[2];
...
if (untils.Until.length(args) > 3)
```

Para entrar no ramo `install`, são necessários simultaneamente:

1. `args[1] == 'install'`;
2. `args[2]` contendo o nome;
3. quantidade total de argumentos maior que três.

Assim, a forma que satisfaz a lógica atual é:

```sh
pool install.pr install exemplo extra
```

Ela produz:

```text
['install.pr', 'install', 'exemplo', 'extra']
```

Já a invocação aparentemente natural:

```sh
pool install.pr install exemplo
```

produz somente três elementos e cai no `raise IndexError` final, cuja mensagem está vazia.

Se a intenção é aceitar script + comando + nome, a condição deveria ser revista para aceitar três elementos, e não exigir mais de três. Se um quarto elemento realmente for obrigatório, a exceção deveria explicar isso.

## Melhoria recomendada no próprio script

Independentemente de qualquer investigação no motor, os erros deveriam informar o uso esperado e o comando recebido. Exemplo conceitual:

```pool
if (untils.Until.length(args) < 3)
{
    raise IndexError('uso: install.pr <install|uninstall> <biblioteca>')
}
```

E no ramo de comando desconhecido:

```pool
raise IOError('comando desconhecido; use install ou uninstall')
```

Se a linguagem aceitar interpolação nesse ponto, incluir `args[1]` na mensagem ajuda ainda mais.

Também é importante validar a quantidade de argumentos antes desta linha:

```pool
str name = args[2];
```

Hoje ela é executada antes de `main()` e pode gerar um erro de índice antes das mensagens de uso, quando faltam argumentos.

## A hipótese sobre os tipos de exceção

A sugestão de que as exceções teriam virado "tipos" e deixado de ser chamáveis fora do `raise` foi verificada diretamente contra o código-fonte da main e o commit anterior às PRs #12/#13:

### Exceções são V_TIPO, e isso é antigo e documentado

O commit `25789c8df38e174cf43addd98eb201d185412cd0` (2026-09-12, versão 15.90.27) diz explicitamente:

> "Excecoes sao valores: Exception, ValueError... expostas [...] Chamar a excecao fora do raise diz onde ela vale"

Ou seja: transformar `IOError`, `IndexError` etc. em valores de tipo global (V_TIPO) foi uma decisão documentada de 2026-09-12, não uma regressão recente. As duas implementações do TypeError "só vale depois de raise" existem IDÊNTICAS nos dois commits testados (pre: linhas 25991 e 28244; main: 26073 e 28326).

### Chamá-las fora do raise SEMPRE foi erro — com mensagem clara

Teste:

```pool
e = IOError('manual')
```

Saída (main atual, e idêntica no commit anterior):

```text
TypeError: IOError("msg") só vale depois de raise
  em ex5.pr, linha 1
  | e = IOError('manual')
  |            ^^^
```

Portanto, se um código fazia algo como `erro = IOError(...)` / `erro = IndexError(...)` para depois dar `raise erro`, esse código NUNCA funcionou no 15.90.27+ — e a linguagem responde com uma mensagem que diz exatamente isso. Não é "sem explicação nenhuma".

### Catch tipado e exceções nativas funcionam

```pool
try { raise KeyError('k') } catch (KeyError e) { post('pegou:', e) }
```

```text
pegou KeyError: k (linha 2)
```

```pool
d = {}; try { post(d['x']) } catch (KeyError e) { post('pego') }
```

```text
KeyError nativo pego
```

### O que isso muda no diagnóstico

- Se o erro é `TypeError: X("msg") só vale depois de raise` → o problema é o uso (exceção como valor), e a correção é usar `raise Tipo('msg')` direto ou guardar a mensagem em variável comum.
- Se o erro é `XError:` com mensagem vazia → é o `raise IndexError` sem argumento no script. Desde a 20.0.52 essa mensagem nunca mais sai vazia: o motor escreve `X levantado sem mensagem; passe o motivo: raise X('...')`.
- Se o erro é de fato outro, só o output real do binário local (não truncado) resolve — nada no diff pré/main mostra alteração em exceções.

## O que não ficou provado

- Não foi testado o módulo real `untils`; somente um stub local.
- Não foi executado o download nem a escrita em `/home/{USER}/.jinga/libs/`.
- Não foi testada a instalação/binário específico em que o problema foi observado.
- Não foi demonstrado que toda forma possível de exceção esteja correta; foram testados os casos diretamente relacionados ao relato e ao script fornecido.
- Não há evidência, nos testes acima, de que as PRs #12 ou #13 tenham alterado o comportamento das exceções.

## Como verificar o ambiente que ainda apresentar comportamento diferente

1. Confirmar qual executável `pool` está sendo chamado, evitando confundir um binário antigo com o recém-compilado.
2. Registrar o commit usado para compilar esse binário.
3. Executar os testes mínimos deste documento sem truncar `stdout` ou `stderr`.
4. Executar o teste de `sys.argv` com os mesmos argumentos usados na falha real.
5. Substituir temporariamente `raise IndexError` por uma exceção com mensagem descritiva.
6. Comparar a saída integral com as saídas registradas aqui.
7. Se houver diferença, reduzir o caso até obter um arquivo `.pr` mínimo, o comando exato, o commit e a saída completa. Esse conjunto permite investigar uma regressão real sem depender de hipóteses.

## Correções aplicadas (2026-12-09, versão 20.0.52)

Medido de novo na versão 20.0.52, o mecanismo de exceções continua igual ao descrito; o que mudou foi só o que o diagnóstico pediu:

1. **`raise` sem mensagem deixa de sair vazio (motor, `vm/jinga_vm.c`).** `raise IndexError`, `raise ValueError()` e `raise erro` (variável que guarda exceção) imprimiam `IndexError: ` — linha e coluna, e nada que diga o motivo. Agora a mensagem diz o que faltou:

   ```text
   IndexError: IndexError levantado sem mensagem; passe o motivo: raise IndexError('...')
     em ex2.pr, linha 1
     | raise IndexError
     | ^^^
   ```

   O `catch` recebe essa mesma frase como texto do erro. Mensagem fornecida (mesmo `''` explícito) continua sendo a mensagem — a frase só cobre o caso sem motivo. Casos fixos em `teste/ClangFILES/casos_linguagem.c` e `casos_diferencial.c`.
2. **`NotImplemented` removido da doc.** `docs/exceptions/exceptions.md`, `docs/Jinga.md` e `docs/LANGUAGE.md` listavam um tipo `NotImplemented` ("lib stub") que o motor não tem: a tabela `vm/ps_excecoes.def`, a que o `jinga --metadata` publica (e o editor usa), não o contém. O tipo real é `NotImplementedError`, filho de `RuntimeError`.
3. **Árvore de exceções corrigida na doc.** A árvore textual de `docs/exceptions/exceptions.md` pendurava `SyntaxError` sob `MemoryError`, omitia `NotImplementedError` e `TimeoutError` e desenhava `TypeError`/`AttributeError`/`NameError`/`ImportError` com `├──` no meio. Foi reescrita a partir de `vm/ps_excecoes.def`, a tabela única.

O problema do **script** (`until > 3` exigindo argumento a mais e validação de `args[2]` antes de `main()`) continua sendo do script, não do motor — a correção que este documento recomenda nele (mensagem de uso, validar quantidade antes de indexar) é a mesma e segue valendo.

Um aviso de regra de trabalho: `notas/CORRECAO-BASE.md` não existe neste repositório (o `CLAUDE.md` manda ler essa lista antes de consertar); a lista citada deve ter sido renomeada. Os defeitos aqui foram tratados direto, com teste fixo e doc no mesmo commit.

## Resumo final

O mecanismo básico de exceções funcionou nos dois binários comparados. O comportamento mais próximo de "erro sem explicação" no script fornecido vinha de duas escolhas do próprio código e de um defeito real na mensagem:

- `raise IndexError` não fornece mensagem — **o motor agora diz isso na própria mensagem**;
- a condição `length(args) > 3` faz uma invocação com comando e nome cair nesse `raise`, porque exige um argumento adicional.

A principal ação corretiva no script continua sendo corrigir a validação dos argumentos e colocar mensagens úteis nas exceções. Uma regressão local diferente disso só poderá ser afirmada após comparar o binário exato, o comando e a saída não truncada.
