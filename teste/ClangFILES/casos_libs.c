/*
 * Bibliotecas que rodam OFFLINE — o alcance que a suíte em Python tinha e a
 * suíte em C perdeu na migração.
 *
 * POR QUE ESTE ARQUIVO EXISTE: medindo as duas suítes com o mesmo método
 * (gcov, -O0, ramo), a suíte em pytest de `db0bcb6` cobria 78,8% de linha e
 * 53,3% de ramo; a suíte em C de hoje, 55,0% e 41,4%. A diferença não estava
 * na linguagem — estava nas BIBLIOTECAS: `ps_db.c`, `ps_pkg.c`, `ps_hash.c`,
 * `ps_http.c` e os 254 nativos `mod_*`/`met_*` que nenhum caso chamava. A
 * suíte antiga testava em processo e alcançava tudo isso; a nova roda só
 * fork/exec de programa `.pr` e empurrou a biblioteca inteira pro `e2e`.
 *
 * O que entra AQUI: o que roda em qualquer máquina, sem serviço externo —
 * hash, jwt, bytes, json, os, regex e o `psodbc` no driver sqlite (que é o
 * mesmo `ps_db.c` do postgres/mysql: muda o backend, não o buffer de
 * resultado nem o caminho de erro).
 *
 * O que NÃO entra: postgres, mysql, mongo, SMTP/IMAP e X11. Esses ficam no
 * `teste/e2e/`, e sua ausência é RELATADA — `PULOU` com o motivo —, nunca
 * silenciada.
 *
 * ORÁCULO EXTERNO, não a própria implementação: os digests de sha256 são os
 * vetores do FIPS 180-4, o base64 é o do RFC 4648, e o JWT confere contra a
 * regra do RFC 7519 (assinatura adulterada e `alg: none` têm que ser
 * recusadas). Comparar a saída com ela mesma não prova nada.
 *
 * Cada caso roda num diretório temporário próprio (o runner faz mkdtemp +
 * chdir), então caminho relativo é seguro e o caso é re-executável.
 */
#include "ps_teste.h"

const Caso CASOS_LIBS[] = {

/* ── sonda 2, arquivos: perda de dado e travamento (2026-10-06) ─────────── */
{ "os.copy no proprio arquivo e OSError e o conteudo fica (era zerado)",
  "import os\nos.writeFile(\"c1.txt\", \"conteudo importante\")\n"
  "try {\n    os.copy(\"c1.txt\", \"./c1.txt\")\n} catch (OSError e) {\n    post(\"erro:\", e)\n}\n"
  "post(os.size(\"c1.txt\"), os.readFile(\"c1.txt\"))\nos.copy(\"c1.txt\", \"c2.txt\")\npost(os.readFile(\"c2.txt\"))\n"
  "Object f = open(\"c2.txt\")\nf.close()\ntry {\n    f.copy(\"c2.txt\")\n} catch (OSError e) {\n    post(\"erro:\", e)\n}\npost(os.readFile(\"c2.txt\"))\n",
  "erro: origem e destino sao o mesmo arquivo: './c1.txt' (linha 4)\n19 conteudo importante\nconteudo importante\n"
  "erro: origem e destino sao o mesmo arquivo: 'c2.txt' (linha 14)\nconteudo importante", NULL, 0 },
{ "os.pathFile e sys.RelativePath com links simbolicos em ciclo respondem na hora",
  /* `a -> .` e `b -> .` na pasta: a busca que seguia link virava 2^prof
   * caminhos e ficava travada ate o timeout. Link pra pasta nao e descido.
   * O `ln` com `capture=True`, que espera: sem capture o `run` dispara e
   * volta, e o caso corria contra o `ln` (sem os links ele passava sem
   * testar o ciclo). O `isdir("a/b/a/b")` prova que o ciclo existe. */
  "import os\nimport sys\nos.mkdir(\"ciclo\", exist_ok=True)\nos.run([\"ln\", \"-sf\", \".\", \"ciclo/a\"], capture=True)\nos.run([\"ln\", \"-sf\", \".\", \"ciclo/b\"], capture=True)\n"
  "os.chdir(\"ciclo\")\npost(os.isdir(\"a/b/a/b\"))\ntry {\n    post(os.pathFile(\"nao_existe_xyz.txt\"))\n} catch (e) {\n    post(\"erro:\", e)\n}\npost(sys.RelativePath(\"nao_existe_xyz.txt\"))\n",
  "True\nerro: [Errno 2] No such file or directory: 'nao_existe_xyz.txt' (linha 9)\nNull", NULL, 0, NULL, 0, "unix" },

/* ── save= : o corpo vai pro DISCO, nao pra memoria (2026-09-11) ───────────
 * `request.get(url)` guarda o corpo inteiro: baixar 237 MB custava 480 MB de
 * RSS, porque o corpo vira `char*` e depois vira string da linguagem — existe
 * duas vezes. Com `save=` o pedaco vai direto pro arquivo e nada acumula:
 * o mesmo download passou a 17,6 MB de pico.
 *
 * O primeiro conserto tinha um SIGSEGV: `ncorpo` guardava o total BAIXADO
 * enquanto `corpo` era uma string vazia, e o `monta_response` fazia
 * `memcpy(destino, corpo, ncorpo)` — 64 MB lidos de um buffer de 1 byte.
 * Com corpo pequeno nem sinal havia: o `.content` voltava com heap do proprio
 * processo (medido: 4096 bytes de ponteiros e lixo em vez dos dados). Agora
 * `ncorpo` descreve SEMPRE o que esta no buffer, e o total fica em `nbaixado`.
 * O caso abaixo e o que pegaria a volta do vazamento. */
/* `save=` abria o caminho do usuario com "wb" ANTES de conectar: nome que
 * nao resolvia, conexao recusada ou timeout no meio deixavam o arquivo dele
 * ZERADO ou pela metade, e o erro nao dizia isso. Agora o corpo desce num
 * temporario na mesma pasta e so o sucesso faz o `rename`. */
{ "save= com falha de rede deixa o arquivo do usuario INTACTO",
  "import request\nimport os\n"
  "os.writeFile(\"ps93.bin\", \"ORIGINAL\")\n"
  "try { request.get(\"http://127.0.0.1:1/x\", save=\"ps93.bin\") } catch (e) { pass }\n"
  "post(os.readFile(\"ps93.bin\"))\n"
  /* conta pelo os.ls, que ve arquivo oculto, sem depender de ls e grep */
  "sobras = 0\n"
  "for each item in os.ls(\".\") {\n"
  "    if \"ps_resposta_\" in item[\"name\"] or \".jinga_save_\" in item[\"name\"] {\n"
  "        sobras = sobras + 1\n"
  "    }\n"
  "}\n"
  "post(sobras)\n",
  "ORIGINAL\n0", NULL, 0 },
{ "save= com conexao recusada devolve NetworkError, sem crash",
  "import request\nimport os\n"
  "r = request.get(\"http://127.0.0.1:1/x\", save=\"s.bin\")\n",
  "", "NetworkError", 1 },
{ "save= que nao pode ser criado diz o caminho, e nao envia nada",
  "import request\n"
  "request.get(\"http://127.0.0.1:1/x\", save=\"/pasta/que/nao/existe/s.bin\")\n",
  "", "No such file or directory", 1 },
{ "save= exige str",
  "import request\nrequest.get(\"http://127.0.0.1:1/x\", save=7)\n",
  "", "save must be str, not int", 1 },
/* Sem save=, o corpo mora num `tmpfile()` ANÔNIMO: nao existe nome na pasta,
 * nem antes nem depois. O runner roda cada caso numa pasta nova, entao a
 * contagem de sobras so pode ser zero. */
{ "sem save=, conexao recusada nao deixa arquivo do motor na pasta",
  "import os\nimport request\n"
  "try { request.get(\"http://127.0.0.1:1/x\") } catch (e) { pass }\n"
  "sobras = 0\n"
  "for each item in os.ls(\".\") {\n"
  "    if \"ps_resposta_\" in item[\"name\"] or \".jinga_save_\" in item[\"name\"] {\n"
  "        sobras = sobras + 1\n"
  "    }\n"
  "}\n"
  "post(sobras)\n",
  "0", NULL, 0 },



/* ── hash: vetores do FIPS 180-4 e do RFC 4648 ───────────────────────────── */
{ "sha256 do vetor \"abc\" (FIPS 180-4)",
  "import hash\npost(hash.sha256(\"abc\"))\n",
  "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad", NULL, 0 },
{ "sha256 da string vazia (FIPS 180-4)",
  "import hash\npost(hash.sha256(\"\"))\n",
  "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855", NULL, 0 },
{ "sha256 de 448 bits (FIPS 180-4, 2o vetor)",
  "import hash\npost(hash.sha256(\"abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq\"))\n",
  "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1", NULL, 0 },
{ "base64 dos vetores do RFC 4648",
  "import hash\n"
  "post(hash.b64encode(\"\"), hash.b64encode(\"f\"), hash.b64encode(\"fo\"))\n"
  "post(hash.b64encode(\"foo\"), hash.b64encode(\"foob\"), hash.b64encode(\"fooba\"))\n"
  "post(hash.b64encode(\"foobar\"))\n",
  " Zg== Zm8=\nZm9v Zm9vYg== Zm9vYmE=\nZm9vYmFy", NULL, 0 },
{ "base64 ida e volta (RFC 4648)",
  "import hash\n"
  "post(hash.b64decode(\"Zm9vYmFy\"), hash.b64decode(\"Zg==\"), hash.b64decode(\"\"))\n",
  "foobar f ", NULL, 0 },
{ "crypt/check: senha certa e errada",
  "import hash\n"
  "h = hash.crypt(\"segredo\")\n"
  "post(h.len() > 20, hash.check(h, \"segredo\"), hash.check(h, \"errada\"))\n",
  "True True False", NULL, 0 },
{ "crypt nao repete o hash (salt por chamada)",
  "import hash\npost(hash.crypt(\"x\") != hash.crypt(\"x\"))\n", "True", NULL, 0 },

/* ── jwt: RFC 7519 — o que importa é o que ele RECUSA ────────────────────── */
{ "jwt ida e volta devolve o payload",
  "import jwt\n"
  "t = jwt.gen({\"sub\": \"ana\", \"n\": 1}, \"chave\", \"HS256\")\n"
  "post(t.count(\".\") == 2, jwt.check(t, \"chave\"))\n",
  "True {'sub': 'ana', 'n': 1}", NULL, 0 },
{ "jwt com a chave errada e recusado",
  "import jwt\n"
  "t = jwt.gen({\"a\": 1}, \"certa\", \"HS256\")\n"
  "post(jwt.check(t, \"errada\"))\n",
  "Null", NULL, 0 },
{ "jwt com assinatura adulterada e recusado",
  "import jwt\n"
  "t = jwt.gen({\"a\": 1}, \"k\", \"HS256\")\n"
  "p = t.split(\".\")\n"
  "post(jwt.check(p[0] + \".\" + p[1] + \".xxxxxxxx\", \"k\"))\n",
  "Null", NULL, 0 },
{ "jwt com payload trocado e recusado",
  "import jwt\nimport hash\n"
  "t = jwt.gen({\"admin\": False}, \"k\", \"HS256\")\n"
  "p = t.split(\".\")\n"
  "outro = hash.b64encode(\"{\\\"admin\\\": true}\").replace(\"=\", \"\")\n"
  "post(jwt.check(p[0] + \".\" + outro + \".\" + p[2], \"k\"))\n",
  "Null", NULL, 0 },

/* ── taxonomia de erro: os tipos que o motor levanta ─────────────────────────
 *
 * Três decisões de API tomadas em 28/08 (notas/DECISOES-API.md), travadas aqui
 * porque o TIPO do erro é contrato: quem escreve `catch (X e)` depende dele. */
{ "divisao por zero tem tipo proprio, nao o balde geral",
  /* I8: era `TypeError: divisão por zero: division by zero` — tipo que
   * não dizia nada sobre divisão, e mensagem duplicada em dois idiomas. */
  "try {\n"
  "    post(1 / 0)\n"
  "} catch (ZeroDivisionError e) {\n"
  "    post(\"pegou pelo tipo\")\n"
  "} catch (e) {\n"
  "    post(\"caiu no generico\")\n"
  "}\n", "pegou pelo tipo", NULL, 0 },
{ "resto por zero tambem, inteiro e float",
  "n = 0\n"
  "for each e in [\"1 % 0\", \"1.5 % 0.0\", \"1 / 0\", \"7 / 0.0\"] {\n"
  "    pass\n"
  "}\n"
  "try { post(1 % 0) } catch (ZeroDivisionError e) { n = n + 1 }\n"
  "try { post(1.5 % 0.0) } catch (ZeroDivisionError e) { n = n + 1 }\n"
  "try { post(7 / 0.0) } catch (ZeroDivisionError e) { n = n + 1 }\n"
  "post(n)\n", "3", NULL, 0 },
{ "a mensagem de tipo incompativel diz QUAIS tipos",
  /* I14: era só "'+' entre tipos incompativeis" — o usuário tinha que adivinhar
   * qual dos dois lados estava errado. Hoje o texto é o do CPython, que ainda
   * nomeia os dois e ainda diz qual é o estranho: `can only concatenate str
   * (not "int") to str`. */
  "try {\n"
  "    post(\"a\" + [1][0])\n"
  "} catch (e) {\n"
  "    post(\"can only concatenate str (not \\\"int\\\") to str\" in str(e))\n"
  "}\n", "True", NULL, 0 },
{ "os cinco operadores nomeiam os tipos",
  /* O texto virou o do CPython, e ele não é um só: sequência à esquerda tem
   * frase própria em `+` e em `*`. O que este caso cobra continua sendo o
   * mesmo — que os DOIS tipos apareçam, com o nome que o `type()` devolve. */
  "n = 0\n"
  "try { post(\"a\" + [1][0]) } catch (e) { if \"str\" in str(e) and \"int\" in str(e) { n = n + 1 } }\n"
  "try { post(1 - [\"a\"][0]) } catch (e) { if \"'int' and 'str'\" in str(e) { n = n + 1 } }\n"
  "try { post([1] * [\"a\"][0]) } catch (e) { if \"non-int of type 'str'\" in str(e) { n = n + 1 } }\n"
  "try { post([\"a\"][0] / 2) } catch (e) { if \"'str' and 'int'\" in str(e) { n = n + 1 } }\n"
  "try { post([\"a\"][0] % [[]][0]) } catch (e) { if \"'str' and 'list'\" in str(e) { n = n + 1 } }\n"
  "post(n)\n", "5", NULL, 0 },
{ "AttributedValueError escrito certo",
  /* I7: o tipo era publicado com a grafia errada (`Atributted`).
   *
   * O caso mudou de EXPRESSÃO, não de intenção: `"a" + 1` levantava
   * AttributedValueError, e não devia — somar tipos que não somam é TypeError,
   * como no Python. AttributedValueError ficou com o que lhe cabe, que é
   * atribuir valor incompatível a variável TIPADA. É isso que ele prova
   * agora, e a grafia continua cobrada. O valor vem de `json.parse`, cujo
   * tipo só se sabe rodando: com o literal `10` o erro sai ANTES de rodar, e
   * aí não há `catch` que o pegue. */
  "import json\n"
  "try {\n"
  "    str x = json.parse(\"10\")\n"
  "} catch (AttributedValueError e) {\n"
  "    post(\"pegou\")\n"
  "}\n",
  "pegou", NULL, 0 },
{ "'+' entre tipos que nao somam e TypeError, nao AttributedValueError",
  "try {\n"
  "    post(\"a\" + [1][0])\n"
  "} catch (TypeError e) {\n"
  "    post(\"pegou\")\n"
  "}\n", "pegou", NULL, 0 },
{ "pool --check sai != 0 quando o arquivo nao compila",
  /* I16: saía 0 SEMPRE, então `pool --check f.pr || exit 1` nunca disparava —
   * e o --check roda no editor a cada tecla e no `psl install` de pacote de
   * terceiro. Sem shell: o código vem do `wait()`, e a saída é drenada e
   * descartada (o `> /dev/null` de antes, que o cmd.exe não conhece). */
  "import os\n"
  "import sys\n"
  "using open(\"quebrado.pr\", \"w\") as f {\n"
  "    f.write(\"post(\\n\")\n"
  "}\n"
  "using open(\"bom.pr\", \"w\") as f {\n"
  "    f.write(\"post(1)\\n\")\n"
  "}\n"
  "funct codigo_do_check(arq) {\n"
  "    p = os.run([sys.executable, \"--check\", arq], capture=\"live\")\n"
  "    pedaco = p.read(65536)\n"
  "    while pedaco != \"\" {\n"
  "        pedaco = p.read(65536)\n"
  "    }\n"
  "    pedaco = p.read_err(65536)\n"
  "    while pedaco != \"\" {\n"
  "        pedaco = p.read_err(65536)\n"
  "    }\n"
  "    return p.wait()\n"
  "}\n"
  "post(codigo_do_check(\"quebrado.pr\") != 0, codigo_do_check(\"bom.pr\") == 0)\n",
  "True True", NULL, 0 },

/* ── bytes: os 42 métodos do VALOR, conferidos contra o CPython ───────────
 *
 * `str(e).split(" (linha ")[0]` aparece em todo catch daqui: `catch (e)` liga
 * `e` a uma STRING que já traz " (linha N)" no fim. O que se compara com o
 * CPython é a MENSAGEM; prender o número da linha no esperado faria o caso
 * reprovar por alguém ter inserido um comentário acima dele.
 *
 * POR QUE ESTES CASOS EXISTEM: `bytes` tinha três métodos — `decode`, `hex` e
 * `len`. Faltava tudo o que serve pra CONFERIR conteúdo binário: `find`,
 * `startswith`, `split`, `count`, e o `in`. Escrevendo o teste do vazamento
 * de pilha do jinker foi preciso converter a resposta inteira pra hexadecimal
 * e varrer a string de dois em dois bytes, porque `0 in resposta` não existia.
 * Conferência que precisa de rodeio é conferência que ninguém escreve.
 *
 * O ORÁCULO É O CPYTHON, não a nossa implementação. Cada esperado abaixo foi
 * colhido rodando o mesmo caso no `python3` — os 114 casos da varredura saíram
 * byte a byte iguais. Comparar a saída com ela mesma não prova nada.
 *
 * As diferenças entre `bytes` e `str` que estes casos travam, porque são as
 * que se erra copiando o método do str:
 *
 *   - caixa (`upper`/`lower`/`title`) mexe SÓ no ASCII;
 *   - `splitlines` quebra em \n, \r e \r\n e MAIS NADA;
 *   - `find`/`count`/`index` aceitam um INTEIRO de 0 a 255;
 *   - `strip(chars)` é CONJUNTO de bytes, não prefixo;
 *   - indexar dá inteiro, fatiar dá bytes, iterar dá inteiro.
 */
{ "bytes: find/rfind/index/count, com bytes e com inteiro",
  "b = \"Hello, World\".encode()\n"
  "post(b.find(\"o\".encode()), b.find(111), b.find(\"zz\".encode()))\n"
  "post(b.find(\"o\".encode(), 5), b.find(\"o\".encode(), 0, 5), b.rfind(\"o\".encode()))\n"
  "post(b.index(\"o\".encode()), b.count(108), \"aaaa\".encode().count(\"aa\".encode()))\n"
  /* agulha vazia conta POSIÇÕES, que são len+1 — é o que o Python faz */
  "post(\"aaaa\".encode().count(\"\".encode()), \"\".encode().count(\"\".encode()))\n",
  "4 4 -1\n8 4 8\n4 3 2\n5 1", NULL, 0 },
{ "bytes: index sem achar levanta com a frase do CPython",
  /* a frase do bytes NÃO é a do str: "subsection not found", não "substring" */
  "try {\n"
  "    \"abc\".encode().index(\"zz\".encode())\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n"
  "try {\n"
  "    \"abc\".encode().find([\"z\"][0])\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n"
  "try {\n"
  "    \"abc\".encode().find(300)\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "subsection not found\n"
  "argument should be integer or byte-like object, not 'str'\n"
  "byte must be in range(0, 256)", NULL, 0 },
{ "bytes: startswith/endswith com tupla e com faixa",
  "b = \"abcdef\".encode()\n"
  "post(b.startswith(\"abc\".encode()), b.endswith(\"def\".encode()))\n"
  "post(b.startswith((\"x\".encode(), \"ab\".encode())))\n"
  "post(b.startswith(\"cd\".encode(), 2), b.endswith(\"cd\".encode(), 0, 4))\n"
  "try {\n"
  "    b.startswith([\"a\"][0])\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "True True\nTrue\nTrue True\n"
  "startswith first arg must be byte or a tuple of byte, not str", NULL, 0 },
{ "bytes: caixa mexe SO no ASCII",
  /* 0xc0/0xe0 são À/à em latin-1 e o `str` do Python os trocaria; o `bytes`
   * NÃO, e copiar o método do str aqui corromperia dado binário */
  "import bytes\n"
  "post(\"hello\".encode().upper(), \"HELLO\".encode().lower())\n"
  "post(\"hello wOrld 3ab\".encode().title())\n"
  "post(\"hELLO\".encode().capitalize(), \"Hello\".encode().swapcase())\n"
  "post(bytes.fromhex(\"c0e0\").upper() == bytes.fromhex(\"c0e0\"))\n",
  "b'HELLO' b'hello'\nb'Hello World 3Ab'\nb'Hello' b'hELLO'\nTrue", NULL, 0 },
{ "bytes: predicados, e o vazio",
  /* vazio é False em todos MENOS no isascii — detalhe do Python que só
   * aparece quando alguém passa uma resposta vazia */
  "import bytes\n"
  "v = \"\".encode()\n"
  "post(\"abc\".encode().isalpha(), \"123\".encode().isdigit(), \"a1\".encode().isalnum())\n"
  "post(\" \\t\".encode().isspace(), \"ABC\".encode().isupper(), \"abc\".encode().islower())\n"
  "post(\"123\".encode().isupper(), \"Hello World\".encode().istitle(), \"A1b\".encode().istitle())\n"
  "post(v.isalpha(), v.isdigit(), v.isupper(), v.istitle())\n"
  "post(v.isascii(), \"abc\".encode().isascii(), bytes.fromhex(\"80\").isascii())\n",
  "True True True\nTrue True True\nFalse True False\n"
  "False False False False\nTrue True False", NULL, 0 },
{ "bytes: strip e o CONJUNTO de bytes",
  /* `chars` é conjunto, não prefixo: b\"xyaXbyx\".strip(b\"xy\") é b\"aXb\" */
  "post(\"  \\t a b \\n \".encode().strip())\n"
  "post(\"xyaXbyx\".encode().strip(\"xy\".encode()))\n"
  "post(\"xyaXbyx\".encode().lstrip(\"xy\".encode()), \"xyaXbyx\".encode().rstrip(\"xy\".encode()))\n"
  "post(\"abc\".encode().strip(\"\".encode()))\n"
  "post(\"Hello\".encode().removeprefix(\"He\".encode()), \"Hello\".encode().removeprefix(\"zz\".encode()))\n",
  "b'a b'\nb'aXb'\nb'aXbyx' b'xyaXb'\nb'abc'\nb'llo' b'Hello'", NULL, 0 },
{ "bytes: split, rsplit e o separador vazio",
  "post(\"a-b-c\".encode().split(\"-\".encode()))\n"
  "post(\"a-b-c\".encode().split(\"-\".encode(), 1), \"a-b-c\".encode().rsplit(\"-\".encode(), 1))\n"
  "post(\"  a  b \\t c \\n \".encode().split())\n"
  "post(\" a b c \".encode().split(Null, 1), \" a b c \".encode().rsplit(Null, 1))\n"
  "try {\n"
  "    \"abc\".encode().split(\"\".encode())\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "[b'a', b'b', b'c']\n"
  "[b'a', b'b-c'] [b'a-b', b'c']\n"
  "[b'a', b'b', b'c']\n"
  "[b'a', b'b c '] [b' a b', b'c']\n"
  "empty separator", NULL, 0 },
{ "bytes: splitlines quebra so em \\n, \\r e \\r\\n",
  /* o `str` também quebra em \\v e \\f; o `bytes` NÃO, e copiar o do str daria
   * linha a mais em dado binário */
  "import bytes\n"
  "post(\"a\\nb\\r\\nc\".encode().splitlines())\n"
  "post(\"a\\nb\".encode().splitlines(True))\n"
  "post(bytes.fromhex(\"610b620c63\").splitlines())\n",
  "[b'a', b'b', b'c']\n[b'a\\n', b'b']\n[b'a\\x0bb\\x0cc']", NULL, 0 },
{ "bytes: partition, rpartition e o lado em que sobra",
  /* sem achar, `partition` põe tudo no PRIMEIRO e `rpartition` no ÚLTIMO */
  "post(\"a=b=c\".encode().partition(\"=\".encode()))\n"
  "post(\"a=b=c\".encode().rpartition(\"=\".encode()))\n"
  "post(\"abc\".encode().partition(\"=\".encode()))\n"
  "post(\"abc\".encode().rpartition(\"=\".encode()))\n",
  "(b'a', b'=', b'b=c')\n(b'a=b', b'=', b'c')\n"
  "(b'abc', b'', b'')\n(b'', b'', b'abc')", NULL, 0 },
{ "bytes: join e replace, inclusive com agulha vazia",
  /* agulha vazia no replace enfia a troca entre cada byte E nas duas pontas */
  "post(\"-\".encode().join([\"a\".encode(), \"b\".encode(), \"c\".encode()]))\n"
  "post(\"\".encode().join([\"a\".encode(), \"b\".encode()]))\n"
  "post(\"aaa\".encode().replace(\"a\".encode(), \"b\".encode()))\n"
  "post(\"aaa\".encode().replace(\"a\".encode(), \"b\".encode(), 2))\n"
  "post(\"abc\".encode().replace(\"\".encode(), \"-\".encode()))\n"
  "try {\n"
  "    \"\".encode().join([\"a\".encode(), 1])\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "b'a-b-c'\nb'ab'\nb'bbb'\nb'bba'\nb'-a-b-c-'\n"
  "sequence item 1: expected a byte-like object, int found", NULL, 0 },
{ "bytes: ljust, rjust, center, zfill e expandtabs",
  /* no `center`, com sobra ímpar E largura ímpar, o byte a mais fica na
   * ESQUERDA — b\"ab\".center(7) é b\"***ab**\", não b\"**ab***\" */
  "post(\"ab\".encode().ljust(5, \".\".encode()), \"ab\".encode().rjust(5, \".\".encode()))\n"
  "post(\"ab\".encode().center(7, \"*\".encode()))\n"
  "post(\"abcdef\".encode().ljust(3))\n"
  "post(\"42\".encode().zfill(8), \"-42\".encode().zfill(8), \"abc\".encode().zfill(2))\n"
  "post(\"a\\tbc\\td\".encode().expandtabs(4))\n"
  "try {\n"
  "    \"ab\".encode().center(20, \"xy\".encode())\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "b'ab...' b'...ab'\nb'***ab**'\nb'abcdef'\n"
  "b'00000042' b'-0000042' b'abc'\nb'a   bc  d'\n"
  "center() argument 2 must be a byte string of length 1, not byte", NULL, 0 },
{ "bytes: maketrans e translate, com e sem delete",
  "t = \"\".encode().maketrans(\"abc\".encode(), \"xyz\".encode())\n"
  "post(t.len(), \"abcabc\".encode().translate(t))\n"
  "post(\"abcabc\".encode().translate(Null, \"b\".encode()))\n"
  "try {\n"
  "    \"abc\".encode().translate(\"ab\".encode())\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n"
  "try {\n"
  "    \"\".encode().maketrans(\"a\".encode(), \"bc\".encode())\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "256 b'xyzxyz'\nb'acac'\n"
  "translation table must be 256 characters long\n"
  "maketrans arguments must have same length", NULL, 0 },
{ "bytes: hex com separador e agrupamento",
  /* `n` positivo agrupa da DIREITA, negativo da ESQUERDA — a regra do Python,
   * porque número em hexadecimal se alinha pelo dígito menos significativo */
  "import bytes\n"
  "b = bytes.fromhex(\"01020304050607\")\n"
  "post(b.hex())\n"
  "post(b.hex(\"_\", 3))\n"
  "post(b.hex(\"_\", -3))\n"
  "post(bytes.fromhex(\"deadbeef\").hex(\"-\"))\n"
  "try {\n"
  "    b.hex(\"--\")\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "01020304050607\n01_020304_050607\n010203_040506_07\nde-ad-be-ef\n"
  "sep must be length 1.", NULL, 0 },
{ "bytes: os operadores de sequencia",
  /* Indexar dá INTEIRO e fatiar dá bytes; iterar dá INTEIRO. É o que faz
   * `if x == 0` funcionar direto pra procurar byte NUL num corpo de resposta —
   * antes disso a única saída era converter tudo pra hexadecimal. */
  "b = \"Hello\".encode()\n"
  "post(len(b), b[0], b[0:2], b[0:1], b[-1])\n"
  "post(b + \"!\".encode(), b * 2, 2 * \"ab\".encode(), \"ab\".encode() * 0)\n"
  "post(\"ell\".encode() in b, 101 in b, 1 in b)\n"
  "post(\"abc\".encode() < \"abd\".encode(), \"ab\".encode() < \"abc\".encode())\n"
  "post(sorted([\"b\".encode(), \"a\".encode()]))\n"
  "vs = []\n"
  "for each x in \"abc\".encode() {\n"
  "    addEnd(vs, x)\n"
  "}\n"
  "post(vs, list(\"abc\".encode()))\n",
  "5 72 b'He' b'H' 111\n"
  "b'Hello!' b'HelloHello' b'abab' b''\n"
  "True True False\nTrue True\n[b'a', b'b']\n"
  "[97, 98, 99] [97, 98, 99]", NULL, 0 },
{ "bytes: os operadores recusam com a frase do CPython",
  "b = \"ab\".encode()\n"
  "try {\n"
  "    post(b * [\"x\"][0])\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n"
  "try {\n"
  "    post(b < [\"x\"][0])\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n"
  "try {\n"
  "    post(\"x\" in b)\n"
  "} catch (TypeError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n"
  "try {\n"
  "    post(300 in b)\n"
  "} catch (ValueError e) {\n"
  "    post(str(e).split(\" (linha \")[0])\n"
  "}\n",
  "can't multiply sequence by non-int of type 'str'\n"
  "'<' not supported between instances of 'byte' and 'str'\n"
  "a byte-like object is required, not 'str'\n"
  "byte must be in range(0, 256)", NULL, 0 },
{ "bytes: procurar byte NUL sem rodeio",
  /* O caso de uso que fez tudo isto existir: conferir se um corpo de resposta
   * tem byte de memória vazada. Antes só dava pra fazer em hexadecimal, de
   * dois em dois caracteres. As três formas abaixo têm que concordar. */
  "import bytes\n"
  "resp = \"ok\".encode() + bytes.fromhex(\"00\") + \"lixo\".encode()\n"
  "limpa = \"ok, sem nada estranho\".encode()\n"
  "porin = [0 in resp, 0 in limpa]\n"
  "porfind = [resp.find(0) >= 0, limpa.find(0) >= 0]\n"
  "porlaco = []\n"
  "for each alvo in [resp, limpa] {\n"
  "    achou = False\n"
  "    for each x in alvo {\n"
  "        if x == 0 {\n"
  "            achou = True\n"
  "        }\n"
  "    }\n"
  "    addEnd(porlaco, achou)\n"
  "}\n"
  "post(porin, porfind, porlaco)\n"
  "post(porin == porfind and porfind == porlaco)\n",
  "[True, False] [True, False] [True, False]\nTrue", NULL, 0 },

/* ── bytes: a API inteira, offline ───────────────────────────────────────── */
{ "bytes hex ida e volta",
  "import bytes\n"
  "b = bytes.fromhex(\"48656c6c6f\")\n"
  "post(bytes.hex(b), bytes.tolist(b))\n",
  "48656c6c6f [72, 101, 108, 108, 111]", NULL, 0 },
{ "bytes fromint/toint nas duas ordens",
  "import bytes\n"
  "post(bytes.hex(bytes.fromint(258, 2, \"big\")), bytes.hex(bytes.fromint(258, 2, \"little\")))\n"
  "post(bytes.toint(bytes.fromint(258, 2, \"big\"), \"big\"), bytes.toint(bytes.fromint(258, 2, \"little\"), \"little\"))\n",
  "0102 0201\n258 258", NULL, 0 },
{ "bytes xor, slice, get e concat",
  "import bytes\n"
  "a = bytes.fromhex(\"0f0f\")\n"
  "k = bytes.fromhex(\"ff00\")\n"
  "post(bytes.hex(bytes.xor(a, k)), bytes.hex(bytes.slice(a, 0, 1)), bytes.get(a, 1))\n"
  "post(bytes.hex(bytes.concat([a, k])))\n",
  "f00f 0f 15\n0f0fff00", NULL, 0 },
/* `.len()` de bytes — entrou em 28/08 porque era o ÚNICO tipo embutido sem ele.
 *
 * A regra que estes casos travam: `b.len()` tem que devolver EXATAMENTE o que
 * `len(b)` devolve, em toda origem de bytes que a VM tem. Dois números
 * diferentes pra mesma pergunta seria pior que não ter o método. */
{ "bytes.len() conta BYTE, nao codepoint",
  /* o contraste com str é o ponto: bytes não sabem o que é caractere */
  "b = \"ção\".encode()\n"
  "post(b.len(), len(b))\n"
  "post(\"ção\".len(), len(\"ção\"))\n",
  "5 5\n3 3", NULL, 0 },
{ "bytes.len() bate com len() em TODA origem de bytes",
  /* Cada linha é um jeito DIFERENTE de a VM produzir bytes. Se algum caminho
   * devolver um objeto que não é bytes de verdade, o método some e o caso
   * falha aqui em vez de falhar num `try` de alguém. */
  "import bytes\n"
  "import hash\n"
  "casos = [\n"
  "    \"\".encode(),\n"
  "    \"abc\".encode(),\n"
  "    \"ção\".encode(),\n"
  "    (\"x\" * 1000).encode(),\n"
  "    bytes.fromhex(\"48656c6c6f\"),\n"
  "    bytes.fromint(258, 4, \"big\"),\n"
  "    bytes.frombase64(\"Dw8=\"),\n"
  "    bytes.slice(\"abcdef\".encode(), 1, 4),\n"
  "    bytes.concat([\"ab\".encode(), \"cd\".encode()]),\n"
  "    bytes.xor(\"ab\".encode(), \"cd\".encode()),\n"
  "    bytes.new(7),\n"
  "]\n"
  "difere = []\n"
  "tam = []\n"
  "for each b in casos {\n"
  "    addEnd(tam, b.len())\n"
  "    if b.len() != len(b) {\n"
  "        addEnd(difere, str(b.len()) + \"!=\" + str(len(b)))\n"
  "    }\n"
  "}\n"
  "post(tam)\n"
  "post(\"divergiram:\", difere)\n",
  "[0, 3, 5, 1000, 5, 4, 2, 3, 4, 2, 7]\ndivergiram: []", NULL, 0 },
{ "bytes.len() recusa argumento, como os outros len()",
  "try {\n"
  "    Object tam = \"ab\".encode().len; post(tam(1))\n"
  "} catch (e) {\n"
  "    post(\"recusou\")\n"
  "}\n",
  "recusou", NULL, 0 },
{ "os cinco tipos embutidos respondem .len()",
  /* O caso existe pra a lacuna nao voltar: se alguem criar um tipo novo e
   * esquecer o .len(), esta lista e onde se ve. */
  "post(\"ab\".len(), [1, 2, 3].len(), {\"a\": 1}.len(), (1, 2).len(),\n"
  "     \"abcd\".encode().len())\n",
  "2 3 1 2 4", NULL, 0 },
{ "bytes.len() de um arquivo lido em binario",
  /* PoolFile/loadFile é outra origem de bytes, por caminho diferente. O
   * arquivo fica na pasta do caso, que o runner apaga no fim (antes era
   * /tmp, limpo por um `rm` pelo shell). */
  "using open(\"ps_blen.bin\", \"wb\") as f {\n"
  "    f.write(\"abcde\".encode())\n"
  "}\n"
  "b = open(\"ps_blen.bin\", \"rb\").read()\n"
  "post(b.len(), len(b), b.len() == len(b))\n",
  "5 5 True", NULL, 0 },

{ "bytes base64 ida e volta",
  "import bytes\n"
  "a = bytes.fromhex(\"0f0f\")\n"
  "post(bytes.base64(a), bytes.hex(bytes.frombase64(\"Dw8=\")))\n",
  "Dw8= 0f0f", NULL, 0 },

/* ── psodbc no driver sqlite: é o MESMO ps_db.c do postgres/mysql ────────── */
{ "psodbc sqlite: cria, insere com parametro e le",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"t.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"create table t (a int, b text)\")\n"
  "cur.execute(\"insert into t values (?, ?)\", (1, \"um\"))\n"
  "cur.execute(\"insert into t values (?, ?)\", (2, \"dois\"))\n"
  "c.commit()\n"
  "cur.execute(\"select a, b from t order by a\")\n"
  "post(cur.fetchall())\n"
  "cur.close()\n"
  "c.close()\n",
  "[{'a': 1, 'b': 'um'}, {'a': 2, 'b': 'dois'}]", NULL, 0 },
/* URL de sqlite: `sqlite:///rel.db` e relativo; com caminho ABSOLUTO depois do
 * `sqlite:///` ele continua absoluto: `sqlite:////abs/x.db` no Linux e no
 * macOS, `sqlite:///C:/abs/x.db` no Windows (o parser tira UMA barra so). O
 * parser comia TODAS as barras, e o absoluto virava relativo ao cwd ("unable to
 * open database file") — caminho absoluto por URL nunca funcionou. A forma de
 * quatro barras (e essa regressao) so existe no Linux e no macOS. O caso abre
 * a URL de dentro de `sub/`: se o caminho virasse relativo, o arquivo nasceria
 * (ou falharia) debaixo de `sub/`. `sub/` vazia + a linha lida de volta na
 * pasta de cima = nasceu no caminho absoluto, sem depender de como o sistema
 * escreve um caminho absoluto. */
{ "psodbc sqlite url: tres barras e relativo ao cwd",
  "import psodbc\nimport os\n"
  "c = psodbc.connect(url=\"sqlite:///rel.db\")\n"
  "c.cursor().execute(\"create table t (a int)\")\n"
  "c.commit()\nc.close()\n"
  "post(os.exists(\"rel.db\"))\n",
  "True", NULL, 0 },
{ "psodbc sqlite url: caminho absoluto continua absoluto",
  "import psodbc\nimport os\n"
  "caminho = os.cwd() + \"/abs.db\"\n"
  "os.mkdir(\"sub\")\nos.chdir(\"sub\")\n"
  "c = psodbc.connect(url=\"sqlite:///\" + caminho)\n"
  "cur = c.cursor()\n"
  "cur.execute(\"create table t (a int)\")\n"
  "cur.execute(\"insert into t values (?)\", (7,))\n"
  "c.commit()\nc.close()\n"
  "fora = os.ls(\".\")\n"
  "os.chdir(\"..\")\n"
  "d = psodbc.connect(driver=\"sqlite\", base=\"abs.db\")\n"
  "k = d.cursor()\nk.execute(\"select a from t\")\n"
  "post(fora, k.fetchall())\nd.close()\n",
  "[] [{'a': 7}]", NULL, 0 },
/* O cursor mandava todo parametro como TEXTO: `True` virava 'True', e
 * `WHERE ativo = ?` nao casava com linha nenhuma. O atalho `psodbc.query` ja
 * ligava com tipo; o cursor passou a ligar igual. */
{ "psodbc sqlite cursor: parametro liga com o tipo do valor",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"tp.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"SELECT typeof(?) AS a, typeof(?) AS b, typeof(?) AS c, typeof(?) AS d, typeof(?) AS e\","
  " (1, 2.5, True, \"x\", Null))\n"
  "post(cur.fetchone())\nc.close()\n",
  "{'a': 'integer', 'b': 'real', 'c': 'integer', 'd': 'text', 'e': 'null'}", NULL, 0 },
{ "psodbc sqlite cursor: bool casa com a coluna booleana",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"tb.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"CREATE TABLE t (id INTEGER, ativo BOOLEAN)\")\n"
  "cur.execute(\"INSERT INTO t VALUES (?, ?)\", (1, True))\n"
  "cur.execute(\"INSERT INTO t VALUES (?, ?)\", (2, False))\n"
  "c.commit()\n"
  "cur.execute(\"SELECT id FROM t WHERE ativo = ?\", (True,))\n"
  "a = cur.fetchall()\n"
  "cur.execute(\"SELECT id FROM t WHERE ativo = ?\", (False,))\n"
  "post(a, cur.fetchall())\nc.close()\n",
  "[{'id': 1}] [{'id': 2}]", NULL, 0 },
{ "psodbc sqlite cursor: int em LIMIT e em conta continua int",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"tl.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"CREATE TABLE t (id INTEGER)\")\n"
  "cur.execute(\"INSERT INTO t VALUES (1), (2), (3)\")\n"
  "c.commit()\n"
  "cur.execute(\"SELECT id FROM t ORDER BY id LIMIT ? OFFSET ?\", (1, 1))\n"
  "a = cur.fetchall()\n"
  "cur.execute(\"SELECT ? + 1 AS v\", (41,))\n"
  "post(a, cur.fetchone())\nc.close()\n",
  "[{'id': 2}] {'v': 42}", NULL, 0 },
{ "psodbc sqlite: fetchone e fetchmany",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"t.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"create table t (a int)\")\n"
  "cur.execute(\"insert into t values (1)\")\n"
  "cur.execute(\"insert into t values (2)\")\n"
  "cur.execute(\"insert into t values (3)\")\n"
  "c.commit()\n"
  "cur.execute(\"select a from t order by a\")\n"
  "post(cur.fetchone())\n"
  "cur.execute(\"select a from t order by a\")\n"
  "post(cur.fetchmany(2))\n"
  "c.close()\n",
  "{'a': 1}\n[{'a': 1}, {'a': 2}]", NULL, 0 },
{ "psodbc sqlite: SQL invalido levanta, nao devolve calado",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"t.db\")\n"
  "cur = c.cursor()\n"
  "try {\n"
  "    cur.execute(\"select * from nao_existe\")\n"
  "    post(\"passou calado\")\n"
  "}\n"
  "catch (e) {\n"
  "    post(\"recusou\")\n"
  "}\n"
  "c.close()\n",
  "recusou", NULL, 0 },
{ "psodbc sqlite: null do banco vira null da linguagem",
  "import psodbc\n"
  "c = psodbc.connect(driver=\"sqlite\", base=\"t.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"create table t (a int, b text)\")\n"
  "cur.execute(\"insert into t (a) values (1)\")\n"
  "c.commit()\n"
  "cur.execute(\"select a, b from t\")\n"
  "post(cur.fetchall())\n"
  "c.close()\n",
  "[{'a': 1, 'b': Null}]", NULL, 0 },
/* motor-4: o `query` copiava o SQL num buffer de 4.096 bytes e executava o
 * pedaco que coube, calado: com o `WHERE` depois do corte, o `DELETE` apagava
 * a tabela inteira. O mysql (16 KB), o postgres com parametro (8 KB) e o odbc
 * (16 KB) recusavam o SQL maior com "sql grande demais". O SQL vai inteiro. */
{ "psodbc query: o SQL de mais de 4096 bytes vai inteiro (motor-4)",
  "import psodbc\n"
  "psodbc.query(base=\"corte.db\", cmd=\"CREATE TABLE t (id INT)\")\n"
  "psodbc.query(base=\"corte.db\", cmd=\"INSERT INTO t VALUES (1), (2), (3)\")\n"
  "psodbc.query(base=\"corte.db\", cmd=\"DELETE FROM t\" + \" \" * 4090 + \"WHERE id = 1\")\n"
  "post(psodbc.query(base=\"corte.db\", cmd=\"SELECT COUNT(*) AS n FROM t\"))\n",
  "[{'n': 2}]", NULL, 0 },
{ "psodbc query: INSERT em lote de mais de 20 KB (motor-4)",
  "import psodbc\n"
  "psodbc.query(base=\"lote.db\", cmd=\"CREATE TABLE t (id INT)\")\n"
  "list vs = []\n"
  "int i = 0\n"
  "while i < 3000 {\n"
  "    addEnd(vs, \"(\" + str(i) + \")\")\n"
  "    i = i + 1\n"
  "}\n"
  "str sql = \"INSERT INTO t VALUES \" + \", \".join(vs)\n"
  "post(sql.len() > 20000)\n"
  "psodbc.query(base=\"lote.db\", cmd=sql)\n"
  "post(psodbc.query(base=\"lote.db\", cmd=\"SELECT COUNT(*) AS n, SUM(id) AS s FROM t\"))\n",
  "True\n[{'n': 3000, 's': 4498500}]", NULL, 0 },
{ "psodbc execute: SQL de 100 KB (motor-4)",
  "import psodbc\n"
  "DbConnection c = psodbc.connect(driver=\"sqlite\", base=\":memory:\")\n"
  "DbCursor cur = c.cursor()\n"
  "cur.execute(\"create table t (s text)\")\n"
  "cur.execute(\"insert into t values ('\" + \"x\" * 100000 + \"')\")\n"
  "cur.execute(\"select length(s) as n from t\")\n"
  "post(cur.fetchall())\n",
  "[{'n': 100000}]", NULL, 0 },
/* motor-29: o SQL ia pro driver como texto do C, que acaba no primeiro NUL, e
 * `delete from t\x00 where id = 1` rodava `delete from t`. Texto com NUL nao
 * roda, no execute, no query e no `table=`; a frase e a do sqlite3 do Python. */
{ "psodbc: NUL no SQL e erro e nada roda (motor-29)",
  "import psodbc\n"
  "DbConnection c = psodbc.connect(driver=\"sqlite\", base=\"nul.db\")\n"
  "DbCursor cur = c.cursor()\n"
  "cur.execute(\"create table t (id int)\")\n"
  "cur.execute(\"insert into t values (1), (2), (3)\")\n"
  "c.commit()\n"
  "try {\n"
  "    cur.execute(\"delete from t\\x00 where id = 1\")\n"
  "} catch (DatabaseError e) {\n"
  "    post(e)\n"
  "}\n"
  "try {\n"
  "    psodbc.query(base=\"nul.db\", cmd=\"delete from t\\x00 where id = 1\")\n"
  "} catch (DatabaseError e) {\n"
  "    post(e)\n"
  "}\n"
  "try {\n"
  "    psodbc.query(base=\"nul.db\", cmd=\"delete from @t where id = 1\", table=\"t\\x00\")\n"
  "} catch (DatabaseError e) {\n"
  "    post(e)\n"
  "}\n"
  "cur.execute(\"select count(*) as n from t\")\n"
  "post(cur.fetchall())\n",
  "the query contains a null character (linha 8)\n"
  "the query contains a null character (linha 13)\n"
  "the query contains a null character (linha 18)\n"
  "[{'n': 3}]", NULL, 0 },
/* motor-30: o parametro ia como texto do C, e `"a\x00b"` gravava `"a"`; na
 * leitura, a celula media o texto com strlen. Vai e volta inteiro. */
{ "psodbc sqlite: parametro com NUL vai e volta inteiro (motor-30)",
  "import psodbc\n"
  "DbConnection c = psodbc.connect(driver=\"sqlite\", base=\":memory:\")\n"
  "DbCursor cur = c.cursor()\n"
  "cur.execute(\"create table u (s text)\")\n"
  "cur.execute(\"insert into u values (?)\", (\"a\\x00b\",))\n"
  "cur.execute(\"select length(cast(s as blob)) as n, s from u\")\n"
  "list r = cur.fetchall()\n"
  "post(r[0][\"n\"], r[0][\"s\"] == \"a\\x00b\", r[0][\"s\"].len())\n",
  "3 True 3", NULL, 0 },
/* motor-31: o prepare do sqlite le so o primeiro comando, e o resto era jogado
 * fora: `delete from t where id = 1; delete from t` rodava so o primeiro. Como
 * no sqlite3 do Python, sobrou comando e erro, antes de rodar qualquer um; o
 * `;` do fim, o comentario depois dele e o `;` do comeco valem. */
{ "psodbc sqlite: um comando por vez (motor-31)",
  "import psodbc\n"
  "DbConnection c = psodbc.connect(driver=\"sqlite\", base=\":memory:\")\n"
  "DbCursor cur = c.cursor()\n"
  "cur.execute(\"create table t (id int)\")\n"
  "cur.execute(\"insert into t values (1), (2), (3)\")\n"
  "for each sql in [\"delete from t where id = 1; delete from t\", \"select 1;;\"] {\n"
  "    try {\n"
  "        cur.execute(sql)\n"
  "    } catch (DatabaseError e) {\n"
  "        post(e)\n"
  "    }\n"
  "}\n"
  "for each sql in [\"select 1;\", \"select 1; -- comentario\", \"select 1; /* bloco */ \", \"; select 1\"] {\n"
  "    cur.execute(sql)\n"
  "}\n"
  "cur.execute(\"select count(*) as n from t\")\n"
  "post(cur.fetchall())\n",
  "You can only execute one statement at a time. (linha 8)\n"
  "You can only execute one statement at a time. (linha 8)\n"
  "[{'n': 3}]", NULL, 0 },
{ "psodbc query: um comando por vez (motor-31)",
  "import psodbc\n"
  "psodbc.query(base=\"dois.db\", cmd=\"CREATE TABLE t (id INT)\")\n"
  "psodbc.query(base=\"dois.db\", cmd=\"INSERT INTO t VALUES (1), (2), (3)\")\n"
  "try {\n"
  "    psodbc.query(base=\"dois.db\", cmd=\"DELETE FROM t WHERE id = 1; DELETE FROM t\")\n"
  "} catch (DatabaseError e) {\n"
  "    post(e)\n"
  "}\n"
  "post(psodbc.query(base=\"dois.db\", cmd=\"SELECT COUNT(*) AS n FROM t\"))\n",
  "You can only execute one statement at a time. (linha 5)\n[{'n': 3}]", NULL, 0 },

/* ── sqlite3: o outro caminho (nativo, dentro do jinga_vm.c) ─────────────── */
{ "sqlite3: cria, insere e le",
  "import sqlite3\n"
  "c = sqlite3.connect(\"s.db\")\n"
  "cur = c.cursor()\n"
  "cur.execute(\"create table t (a int)\")\n"
  "cur.execute(\"insert into t values (?)\", (7,))\n"
  "c.commit()\n"
  "cur.execute(\"select a from t\")\n"
  "post(cur.fetchall())\n"
  "c.close()\n",
  "[{'a': 7}]", NULL, 0 },
/* motor-29 e motor-31 no modulo sqlite3: o mesmo corte no NUL e o mesmo resto
 * jogado fora, no prepare dele. */
{ "sqlite3: NUL no SQL e dois comandos sao erro, e nada roda (motor-29, motor-31)",
  "import sqlite3\n"
  "PoolConnection c = sqlite3.connect(\":memory:\")\n"
  "PoolCursor cur = c.cursor()\n"
  "cur.execute(\"create table t (id int)\")\n"
  "cur.execute(\"insert into t values (1), (2), (3)\")\n"
  "for each sql in [\"delete from t\\x00 where id = 1\", \"delete from t where id = 1; delete from t\"] {\n"
  "    try {\n"
  "        cur.execute(sql)\n"
  "    } catch (DatabaseError e) {\n"
  "        post(e)\n"
  "    }\n"
  "}\n"
  "cur.execute(\"select 1; -- fim\")\n"
  "cur.execute(\"select count(*) as n from t\")\n"
  "post(cur.fetchall())\n",
  "the query contains a null character (linha 8)\n"
  "You can only execute one statement at a time. (linha 8)\n"
  "[{'n': 3}]", NULL, 0 },

/* ── os: arquivo de verdade, no diretorio temporario do caso ─────────────── */
{ "os: escreve, le, tamanho e existencia",
  "import os\n"
  "os.writeFile(\"a.txt\", \"oi\")\n"
  "post(os.exists(\"a.txt\"), os.isfile(\"a.txt\"), os.isdir(\"a.txt\"), os.size(\"a.txt\"))\n"
  "post(os.readFile(\"a.txt\"))\n",
  "True True False 2\noi", NULL, 0 },
{ "os: copia, move e apaga",
  "import os\n"
  "os.writeFile(\"a.txt\", \"x\")\n"
  "os.copy(\"a.txt\", \"b.txt\")\n"
  "os.move(\"b.txt\", \"c.txt\")\n"
  "post(os.exists(\"a.txt\"), os.exists(\"b.txt\"), os.exists(\"c.txt\"))\n",
  "True False True", NULL, 0 },
{ "os: mkdir, ls e rmdir",
  "import os\n"
  "os.mkdir(\"d\")\n"
  "os.writeFile(\"d/x.txt\", \"1\")\n"
  "itens = os.ls(\"d\")\n"
  "post(itens.len(), itens[0][\"name\"], itens[0][\"type\"])\n"
  "os.rmdir(\"d\", force=True)\n"
  "post(os.exists(\"d\"))\n",
  "1 x.txt file\nFalse", NULL, 0 },
{ "os: ler arquivo inexistente levanta",
  "import os\n"
  "try {\n"
  "    os.readFile(\"nao_existe.txt\")\n"
  "    post(\"passou calado\")\n"
  "}\n"
  "catch (e) {\n"
  "    post(\"recusou\")\n"
  "}\n",
  "recusou", NULL, 0 },

/* ── caminho com quebra de linha é texto, nao nome de arquivo (2026-10-08) ──
 * Pedido dele: `open(sw)` com `sw` = o CONTEUDO de um arquivo dava
 * `OSError: [Errno 36] File name too long: '<o texto inteiro>'`, que mandava
 * procurar o defeito no nome. A frase diz a causa, com o comeco do texto e a
 * quebra visivel; o tipo e o mesmo de antes (o catch de OSError pega). */
{ "caminho que e o conteudo de um arquivo: a frase diz que e texto",
  "import os\nstr conteudo = \"x\" * 300 + \"\\nsegunda linha\"\ntry {\n    open(conteudo, \"r\")\n} catch (OSError e) {\n"
  "    post(e)\n}\n",
  "o caminho tem 2 linhas (314 caracteres): e texto, nao nome de arquivo — comeca com "
  "'xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx...' (linha 4)", NULL, 0 },
{ "caminho com a quebra de linha no fim (o nome lido com o \\n)",
  "import os\ntry {\n    post(os.readFile(\"sumiu.txt\\n\"))\n} catch (OSError e) {\n    post(e)\n}\n",
  "o caminho tem quebra de linha: e texto, nao nome de arquivo — 'sumiu.txt\\n' (linha 3)", NULL, 0 },
{ "caminho com quebra de linha: o tipo do erro e o de antes (FileNotFoundError)",
  "import os\ntry {\n    os.readFile(\"a\\nb\")\n} catch (FileNotFoundError e) {\n    post(\"FileNotFoundError:\", e)\n}\n",
  "FileNotFoundError: o caminho tem 2 linhas (3 caracteres): e texto, nao nome de arquivo — comeca com 'a\\nb' (linha 3)",
  NULL, 0, NULL, 0, "linux" },
{ "destino com quebra de linha: a frase cita o destino, e a origem fica",
  "import os\nos.writeFile(\"origem.txt\", \"x\")\ntry {\n    os.rename(\"origem.txt\", \"pasta_que_nao_existe/novo\\nnome.txt\")\n"
  "} catch (OSError e) {\n    post(e)\n}\npost(os.readFile(\"origem.txt\"))\n",
  "o destino tem 2 linhas (34 caracteres): e texto, nao nome de arquivo — comeca com "
  "'pasta_que_nao_existe/novo\\nnome.txt' (linha 4)\nx", NULL, 0 },
{ "move que cai na copia: a frase cita o caminho que falhou",
  "import os\nos.writeFile(\"origem.txt\", \"x\")\ntry {\n    os.move(\"origem.txt\", \"pasta_que_nao_existe/novo\\nnome.txt\")\n"
  "} catch (OSError e) {\n    post(e)\n}\npost(os.readFile(\"origem.txt\"))\n",
  "o caminho tem 2 linhas (34 caracteres): e texto, nao nome de arquivo — comeca com "
  "'pasta_que_nao_existe/novo\\nnome.txt' (linha 4)\nx", NULL, 0 },
{ "caminho sem quebra de linha: a frase do sistema, como sempre",
  "import os\ntry {\n    os.readFile(\"sumiu.txt\")\n} catch (FileNotFoundError e) {\n    post(e)\n}\n",
  "[Errno 2] No such file or directory: 'sumiu.txt' (linha 3)", NULL, 0, NULL, 0, "linux" },

/* ── byte NUL no caminho: recusado ANTES de tocar o disco (2026-10-08) ──────
 * O texto da Jinga guarda o \0 e o C corta nele: `os.readFile("nul_a\x00x")`
 * lia `nul_a` e `os.writeFile("nul_b\x00.txt", ...)` gravava em `nul_b`,
 * calados. Nenhum sistema aceita \0 em nome de arquivo: e ValueError, com a
 * posicao (contada como o indice do texto) e o caminho com o \x00 visivel. */
{ "byte NUL no caminho de leitura: ValueError, e o arquivo do prefixo nao e lido",
  "import os\nos.writeFile(\"nul_a\", \"conteudo de a\")\ntry {\n    post(os.readFile(\"nul_a\\x00qualquer coisa\"))\n"
  "} catch (ValueError e) {\n    post(e)\n}\n",
  "o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — "
  "'nul_a\\x00qualquer coisa' (linha 4)", NULL, 0 },
{ "byte NUL no caminho de escrita: ValueError, e nada e gravado no prefixo",
  "import os\ntry {\n    os.writeFile(\"nul_b\\x00.txt\", \"gravei\")\n} catch (ValueError e) {\n    post(e)\n}\n"
  "post(os.exists(\"nul_b\"))\n",
  "o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — "
  "'nul_b\\x00.txt' (linha 3)\nFalse", NULL, 0 },
{ "byte NUL no open: ValueError antes de abrir",
  "Object f = open(\"x\\x00y.txt\", \"w\")\n",
  "", "ValueError: o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'x\\x00y.txt'", 1 },
{ "byte NUL no destino do rename: a frase cita o destino, e a origem fica",
  "import os\nos.writeFile(\"origem.txt\", \"x\")\ntry {\n    os.rename(\"origem.txt\", \"novo\\x00.txt\")\n"
  "} catch (ValueError e) {\n    post(e)\n}\npost(os.readFile(\"origem.txt\"), os.exists(\"novo\"))\n",
  "o destino tem o byte nulo \\x00 na posicao 4: nenhum nome de arquivo tem esse caractere — "
  "'novo\\x00.txt' (linha 4)\nx False", NULL, 0 },
{ "byte NUL nos outros caminhos do os: cada um recusa, e nada muda no disco",
  "import os\nimport sys\nos.writeFile(\"nul_a\", \"a\")\nos.mkdir(\"pasta_a\")\n"
  "try { post(os.exists(\"nul_a\\x00x\")) } catch (ValueError e) { post(\"exists\", e) }\n"
  "try { os.mkdir(\"pasta_a\\x00/b\") } catch (ValueError e) { post(\"mkdir\", e) }\n"
  "try { os.rmdir(\"pasta_a\\x00\") } catch (ValueError e) { post(\"rmdir\", e) }\n"
  "try { post(os.ls(\"pasta_a\\x00\")) } catch (ValueError e) { post(\"ls\", e) }\n"
  "try { os.copy(\"nul_a\\x00\", \"c.txt\") } catch (ValueError e) { post(\"copy\", e) }\n"
  "try { os.move(\"nul_a\", \"m\\x00.txt\") } catch (ValueError e) { post(\"move\", e) }\n"
  "try { post(os.size(\"nul_a\\x00\")) } catch (ValueError e) { post(\"size\", e) }\n"
  "try { os.chdir(\"pasta_a\\x00\") } catch (ValueError e) { post(\"chdir\", e) }\n"
  "try { post(os.pathFile(\"nul_a\\x00\")) } catch (ValueError e) { post(\"pathFile\", e) }\n"
  "try { Object lf = os.loadFile(\"nul_a\\x00\") } catch (ValueError e) { post(\"loadFile\", e) }\n"
  "try { post(sys.RelativePath(\"nul_a\\x00\")) } catch (ValueError e) { post(\"RelativePath\", e) }\n"
  "try { os.writeFile(\"ação\\x00.txt\", \"x\") } catch (ValueError e) { post(\"acento\", e) }\n"
  "try { os.writeFile(\"uma_pasta_com_nome_bem_comprido_mesmo/arquivo\\x00.txt\", \"x\") } "
  "catch (ValueError e) { post(\"longo\", e) }\n"
  "post(os.exists(\"nul_a\"), os.isdir(\"pasta_a\"), os.exists(\"m\"), os.exists(\"c.txt\"))\n",
  "exists o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00x' (linha 5)\n"
  "mkdir o caminho tem o byte nulo \\x00 na posicao 7: nenhum nome de arquivo tem esse caractere — 'pasta_a\\x00/b' (linha 6)\n"
  "rmdir o caminho tem o byte nulo \\x00 na posicao 7: nenhum nome de arquivo tem esse caractere — 'pasta_a\\x00' (linha 7)\n"
  "ls o caminho tem o byte nulo \\x00 na posicao 7: nenhum nome de arquivo tem esse caractere — 'pasta_a\\x00' (linha 8)\n"
  "copy o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 9)\n"
  "move o destino tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'm\\x00.txt' (linha 10)\n"
  "size o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 11)\n"
  "chdir o caminho tem o byte nulo \\x00 na posicao 7: nenhum nome de arquivo tem esse caractere — 'pasta_a\\x00' (linha 12)\n"
  "pathFile o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 13)\n"
  "loadFile o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 14)\n"
  "RelativePath o nome tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 15)\n"
  "acento o caminho tem o byte nulo \\x00 na posicao 4: nenhum nome de arquivo tem esse caractere — 'ação\\x00.txt' (linha 16)\n"
  "longo o caminho tem o byte nulo \\x00 na posicao 45: nenhum nome de arquivo tem esse caractere — "
  "'...mprido_mesmo/arquivo\\x00.txt' (linha 17)\n"
  "True True False False", NULL, 0 },
{ "byte NUL em comando, argumento de programa e nome de variavel de ambiente",
  "import os\n"
  "try { os.run([\"ls\", \"nul_a\\x00b\"]) } catch (ValueError e) { post(\"run lista\", e) }\n"
  "try { os.run(\"ls nul_a\\x00b\") } catch (ValueError e) { post(\"run texto\", e) }\n"
  "try { os.cmd(\"ls nul_a\\x00b\") } catch (ValueError e) { post(\"cmd\", e) }\n"
  "try { post(os.getenv(\"PATH\\x00X\")) } catch (ValueError e) { post(\"getenv\", e) }\n"
  "try { post(os.environ(\"PATH\\x00X\")) } catch (ValueError e) { post(\"environ\", e) }\n",
  "run lista o item 1 tem o byte nulo \\x00 na posicao 5: nenhum argumento de programa tem esse caractere — "
  "'nul_a\\x00b' (linha 2)\n"
  "run texto o comando tem o byte nulo \\x00 na posicao 8: nenhum argumento de programa tem esse caractere — "
  "'ls nul_a\\x00b' (linha 3)\n"
  "cmd o comando tem o byte nulo \\x00 na posicao 8: nenhum argumento de programa tem esse caractere — "
  "'ls nul_a\\x00b' (linha 4)\n"
  "getenv o nome tem o byte nulo \\x00 na posicao 4: nenhum nome de variavel de ambiente tem esse caractere — "
  "'PATH\\x00X' (linha 5)\n"
  "environ o nome tem o byte nulo \\x00 na posicao 4: nenhum nome de variavel de ambiente tem esse caractere — "
  "'PATH\\x00X' (linha 6)", NULL, 0 },
{ "byte NUL no destino dos metodos do PoolFile (carregado e aberto)",
  "import os\nos.writeFile(\"nul_a\", \"a\")\nObject f = os.loadFile(\"nul_a\", mode=\"rb\")\n"
  "try { f.save(\"s\\x00.txt\") } catch (ValueError e) { post(\"save\", e) }\n"
  "try { f.copy(\"c\\x00.txt\") } catch (ValueError e) { post(\"copy\", e) }\n"
  "try { f.move(\"m\\x00.txt\") } catch (ValueError e) { post(\"move\", e) }\n"
  "Object h = open(\"nul_a\", \"r\")\n"
  "try { h.save(\"h\\x00.txt\") } catch (ValueError e) { post(\"open save\", e) }\n"
  "h.close()\n"
  "post(os.exists(\"nul_a\"), os.exists(\"s\"), os.exists(\"c\"), os.exists(\"m\"), os.exists(\"h\"))\n",
  "save o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 's\\x00.txt' (linha 4)\n"
  "copy o destino tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'c\\x00.txt' (linha 5)\n"
  "move o destino tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'm\\x00.txt' (linha 6)\n"
  "open save o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'h\\x00.txt' (linha 8)\n"
  "True False False False False", NULL, 0 },
{ "byte NUL no arquivo do banco e do .env",
  "import os\nimport dotenv\nimport sqlite3\nimport psodbc\n"
  "try { dotenv.load(\"e\\x00.env\") } catch (ValueError e) { post(\"dotenv\", e) }\n"
  "try { Object b = sqlite3.connect(\"b\\x00.db\") } catch (ValueError e) { post(\"sqlite3\", e) }\n"
  "try { Object c = psodbc.connect(driver=\"sqlite\", base=\"c\\x00.db\") } catch (ValueError e) { post(\"base\", e) }\n"
  "try { Object d = psodbc.connect(driver=\"sqlite\", database=\"d\\x00.db\") } catch (ValueError e) { post(\"database\", e) }\n"
  "try { Object u = psodbc.connect(url=\"sqlite:///u\\x00.db\") } catch (ValueError e) { post(\"url\", e) }\n"
  "try { Object q = psodbc.query(\"q\\x00.db\") } catch (ValueError e) { post(\"query\", e) }\n"
  "post(os.exists(\"b\"), os.exists(\"c\"), os.exists(\"d\"), os.exists(\"u\"), os.exists(\"q\"))\n",
  "dotenv o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'e\\x00.env' (linha 5)\n"
  "sqlite3 o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'b\\x00.db' (linha 6)\n"
  "base o caminho do base= tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'c\\x00.db' (linha 7)\n"
  "database o caminho do database= tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'d\\x00.db' (linha 8)\n"
  "url o caminho do url= tem o byte nulo \\x00 na posicao 11: nenhum nome de arquivo tem esse caractere — "
  "'sqlite:///u\\x00.db' (linha 9)\n"
  "query o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'q\\x00.db' (linha 10)\n"
  "False False False False False", NULL, 0 },
{ "byte NUL no arquivo do QR",
  "import qrcode\n"
  "try { Object q = qrcode.gen(\"x\", save=\"q\\x00.png\") } catch (ValueError e) { post(\"gen save\", e) }\n"
  "try { Object q2 = qrcode.gen(\"x\", name=\"n\\x00.png\") } catch (ValueError e) { post(\"gen name\", e) }\n"
  "try { Object q3 = qrcode.make(\"x\", name=\"k\\x00.png\") } catch (ValueError e) { post(\"make name\", e) }\n"
  "Object q4 = qrcode.gen(\"x\")\n"
  "try { q4.save(\"w\\x00.png\") } catch (ValueError e) { post(\"QRPoolFile.save\", e) }\n"
  "Object q5 = qrcode.make(\"x\")\n"
  "try { q5.save(\"i\\x00.png\") } catch (ValueError e) { post(\"QRImage.save\", e) }\n"
  "Object qb = qrcode.QRCode()\nqb.add_data(\"x\")\n"
  "try { Object im = qb.make_image(name=\"z\\x00.png\") } catch (ValueError e) { post(\"make_image\", e) }\n",
  "gen save o caminho do save= tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'q\\x00.png' (linha 2)\n"
  "gen name o nome tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'n\\x00.png' (linha 3)\n"
  "make name o nome tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — 'k\\x00.png' (linha 4)\n"
  "QRPoolFile.save o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'w\\x00.png' (linha 6)\n"
  "QRImage.save o caminho tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'i\\x00.png' (linha 8)\n"
  "make_image o nome tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'z\\x00.png' (linha 11)", NULL, 0 },
{ "byte NUL no anexo, no render, no request e na configuracao do Jinker",
  "import mail\nimport request\nfrom jinker import Jinker, render\n"
  "try { Object m = mail.MailMessage(); m.attach(\"nul_a\\x00\") } catch (ValueError e) { post(\"attach\", e) }\n"
  "try { Object r = render(\"nul_a\\x00\") } catch (ValueError e) { post(\"render\", e) }\n"
  "try { Object r2 = render(\"pasta\", \"x\\x00.html\") } catch (ValueError e) { post(\"render 2\", e) }\n"
  "try { Object rq = request.get(\"http://127.0.0.1:9/\", save=\"r\\x00.bin\") } catch (ValueError e) { post(\"save\", e) }\n"
  "try { Object rf = request.post(\"http://127.0.0.1:9/\", file={\"arq\": \"nul_a\\x00\"}) } "
  "catch (ValueError e) { post(\"file\", e) }\n"
  "try { Object j = Jinker(\"x\", static_folder=\"pub\\x00lico\") } catch (ValueError e) { post(\"static_folder\", e) }\n"
  "try { Object j2 = Jinker(\"x\", oauth={\"tls\": True, \"cert\": \"c\\x00.pem\", \"key\": \"k.pem\"}) } "
  "catch (ValueError e) { post(\"cert\", e) }\n"
  "try { Object j3 = Jinker(\"x\", oauth={\"tls\": True, \"cert\": \"c.pem\", \"key\": \"k\\x00.pem\"}) } "
  "catch (ValueError e) { post(\"key\", e) }\n",
  "attach o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 4)\n"
  "render o caminho tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — 'nul_a\\x00' (linha 5)\n"
  "render 2 o arquivo tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'x\\x00.html' (linha 6)\n"
  "save o caminho do save= tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'r\\x00.bin' (linha 7)\n"
  "file o caminho do file= tem o byte nulo \\x00 na posicao 5: nenhum nome de arquivo tem esse caractere — "
  "'nul_a\\x00' (linha 8)\n"
  "static_folder o caminho do static_folder= tem o byte nulo \\x00 na posicao 3: nenhum nome de arquivo tem esse "
  "caractere — 'pub\\x00lico' (linha 9)\n"
  "cert o caminho do cert tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'c\\x00.pem' (linha 10)\n"
  "key o caminho do key tem o byte nulo \\x00 na posicao 1: nenhum nome de arquivo tem esse caractere — "
  "'k\\x00.pem' (linha 11)", NULL, 0 },
{ "byte NUL no caminho do soquete local (AF_UNIX)",
  "import sockets\nObject s = sockets.socket(sockets.AF_UNIX, sockets.SOCK_STREAM)\n"
  "try { s.bind(\"sk\\x00\") } catch (ValueError e) { post(\"bind\", e) }\ns.close()\n",
  "bind o caminho tem o byte nulo \\x00 na posicao 2: nenhum nome de arquivo tem esse caractere — 'sk\\x00' (linha 3)",
  NULL, 0, NULL, 0, "linux" },
/* ── caminho comprido: inteiro até o limite do sistema (2026-10-08) ─────────
 * Buffers fixos cortavam o caminho calados e o sistema agia noutro arquivo:
 * o `open()` de 592 bytes guardava 511 (`size` 0, `path()` cortado,
 * `delete()` True sem apagar), o `os.mkdir` de 2100 bytes respondia ok sem
 * criar a pasta. Acima do limite do sistema (4095 bytes) é o erro dele. */
{ "caminho de 592 bytes no open: size, name, path e delete no arquivo certo",
  "import os\nstr d2 = \"a\" * 200 + \"/\" + \"b\" * 200\nos.mkdir(d2)\n"
  "str p = d2 + \"/\" + \"c\" * 190\nos.writeFile(p, \"longo\")\n"
  "Object h = open(p, \"r\")\nh.close()\n"
  "post(h.size, len(h.name), h.path().endswith(p))\n"
  "post(h.delete(), os.exists(p))\n",
  "5 190 True\nTrue False", NULL, 0, NULL, 0, "linux" },
{ "pasta de 2100 bytes: mkdir cria, ls lista, cwd responde, rmdir apaga",
  "import os\nstr fundo = (\"m\" * 200 + \"/\") * 10 + \"n\" * 90\nos.mkdir(fundo)\n"
  "os.writeFile(fundo + \"/f.txt\", \"x\")\npost(os.isdir(fundo), os.ls(fundo))\n"
  "str antes = os.cwd()\nos.chdir(fundo)\npost(os.cwd().endswith(fundo))\nos.chdir(antes)\n"
  "os.rmdir(\"m\" * 200, True)\npost(os.exists(\"m\" * 200))\n",
  "True [{'name': 'f.txt', 'type': 'file', 'size': 1}]\nTrue\nFalse", NULL, 0, NULL, 0, "linux" },
{ "caminho acima do limite do sistema: o erro dele, e nada criado",
  "import os\nstr enorme = (\"e\" * 200 + \"/\") * 21\n"
  "try { os.mkdir(enorme) } catch (OSError e) { post(\"mkdir\", e[0:35]) }\n"
  "try { os.writeFile(enorme + \"x.txt\", \"x\") } catch (OSError e) { post(\"writeFile\", e[0:35]) }\n"
  "try { Object g = open(enorme + \"x.txt\", \"w\") } catch (OSError e) { post(\"open\", e[0:35]) }\n"
  "try { post(os.ls(enorme)) } catch (OSError e) { post(\"ls\", e[0:35]) }\n"
  "post(os.exists(\"e\" * 200))\n",
  "mkdir [Errno 36] File name too long: 'eee\nwriteFile [Errno 36] File name too long: 'eee\n"
  "open [Errno 36] File name too long: 'eee\nls [Errno 36] File name too long: 'eee\nFalse",
  NULL, 0, NULL, 0, "linux" },
{ "soquete local com caminho maior que o endereco: o erro, e nenhum arquivo cortado",
  "import os\nimport sockets\nObject s = sockets.socket(sockets.AF_UNIX, sockets.SOCK_STREAM)\n"
  "try { s.bind(\"s\" * 200) } catch (OSError e) { post(\"bind\", e[0:35]) }\ns.close()\n"
  "post(os.exists(\"s\" * 107))\n",
  "bind [Errno 36] File name too long: 'sss\nFalse", NULL, 0, NULL, 0, "linux" },
{ "render(pasta, arquivo) nao sai pra pasta irma de mesmo prefixo",
  "import os\nfrom jinker import render\nos.mkdir(\"pub\")\nos.writeFile(\"pub/ok.html\", \"ok\")\n"
  "os.mkdir(\"pub_x\")\nos.writeFile(\"pub_x/segredo.html\", \"SEGREDO\")\n"
  "post(render(\"pub\", \"ok.html\").status_code, render(\"pub\", \"../pub_x/segredo.html\").status_code)\n",
  "200 404", NULL, 0 },
{ "byte NUL no import entre aspas: erro antes de rodar, na linha do import",
  "post(\"antes\")\nimport \"lib\\x00.pr\"\npost(\"depois\")\n",
  "", "SyntaxError: o caminho do modulo tem o byte nulo \\x00 na posicao 3: nenhum nome de arquivo tem esse caractere — "
  "'lib\\x00.pr'\n  em ", 2 },

/* ── json: o teto de profundidade é contrato, nos DOIS sentidos ──────────── */
{ "json ida e volta",
  "import json\n"
  "post(json.stringify({\"a\": [1, 2], \"b\": Null}))\n"
  "post(json.parse(\"{\\\"a\\\": [1, 2], \\\"b\\\": null}\"))\n",
  /* A primeira linha e JSON e mantem `null` minusculo — e a especificacao do
   * formato. A segunda e o `post` da LINGUAGEM, que imprime `Null`. Este caso
   * e o que trava a distincao: se alguem uniformizar os dois, ele reprova. */
  "{\"a\": [1, 2], \"b\": null}\n{'a': [1, 2], 'b': Null}", NULL, 0 },
{ "json aninhado demais e recusado na leitura",
  "import json\n"
  "post(json.parse(\"[\" * 200 + \"]\" * 200))\n",
  "", "aninhado demais", 1 },
{ "json invalido levanta",
  "import json\n"
  "try {\n"
  "    json.parse(\"{nao e json}\")\n"
  "    post(\"passou calado\")\n"
  "}\n"
  "catch (e) {\n"
  "    post(\"recusou\")\n"
  "}\n",
  "recusou", NULL, 0 },

/* ── regex: compilado, e o teto de backtracking ──────────────────────────── */
{ "regex compile, fullmatch e findall",
  "import regex\n"
  "p = regex.compile(\"[0-9]+\")\n"
  /* `fullmatch` devolve BOOL, nao objeto de match. Este caso comparava
   * `bool != null` e passava porque `false == null` era True — passava por
   * ACIDENTE, e so apareceu quando Null virou igual so a Null. Agora confere
   * o booleano direto, que e o contrato de verdade. */
  "post(p.fullmatch(\"123\"), p.fullmatch(\"12a\"), p.findall(\"a1b22c333\"))\n",
  "True False ['1', '22', '333']", NULL, 0 },
{ "regex sub e split",
  "import regex\n"
  "post(regex.sub(\"[0-9]+\", \"#\", \"a1b22\"), regex.split(\",\", \"a,b,c\"))\n",
  "a#b# ['a', 'b', 'c']", NULL, 0 },
{ "regex com backtracking explosivo para, nao trava",
  "import regex\n"
  "post(regex.match(\"(a+)+$\", \"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa!\"))\n",
  "", "RuntimeError: regex: backtracking demais", 1 },

/* ── as mensagens sao as do CPython, e os caminhos CONCORDAM ─────────────────
 *
 * Estes casos nao guardam a saida de ontem: cada um trava uma INVARIANTE que
 * ja foi violada de verdade. O que eles cobram:
 *
 *   1. o erro acusa o tipo que o usuario ESCREVEU (nao o que a VM coagiu);
 *   2. tipo de excecao novo e capturavel pelo nome;
 *   3. caminhos diferentes do mesmo erro dao a MESMA resposta.
 *
 * O item 3 e o que mais reincidiu: o `range` discordava de si mesmo entre o
 * builtin e o `for each`; o `KeyError` tinha tres redacoes; o desempacotamento
 * com estrela e sem estrela usavam tipos de excecao diferentes. */

{ "o operador acusa o tipo ESCRITO, nao o coagido",
  /* `true - "a"` respondia `int - str`. O bool vira int antes da mensagem, e
   * quem lia procurava um int que nao existe no codigo. */
  "try {\n"
  "    post(True - [\"a\"][0])\n"
  "} catch (e) {\n"
  "    post(\"bool\" in str(e))\n"
  "}\n", "True", NULL, 0 },

{ "comparar lista aninhada culpa o par de DENTRO",
  /* dizia \"tipos incompativeis\" das duas LISTAS, que se comparam muito bem */
  "try {\n"
  "    post([1] < [\"a\"])\n"
  "} catch (e) {\n"
  "    post(\"'int' and 'str'\" in str(e))\n"
  "}\n", "True", NULL, 0 },

/* Nome que o arquivo NUNCA liga e erro antes de rodar. O que sobra pra
 * rodando e o global lido antes de nascer — o arquivo o liga, so que depois. */
{ "NameError e capturavel pelo nome",
  "funct le() {\n"
  "    return depois\n"
  "}\n"
  "try {\n"
  "    post(le())\n"
  "} catch (NameError e) {\n"
  "    post(str(e).startswith(\"name 'depois' is not defined\"))\n"
  "}\n"
  "depois = 1\n",
  "True", NULL, 0 },

{ "AttributeError e capturavel pelo nome",
  /* receptor de tipo que so se sabe rodando: com o literal o erro sai antes */
  "import json\n"
  "x = json.parse(\"\\\"abc\\\"\")\n"
  "try {\n"
  "    post(x.nao_existe_mesmo())\n"
  "} catch (AttributeError e) {\n"
  "    post(\"'str' object has no method 'nao_existe_mesmo'\" in str(e))\n"
  "}\n",
  "True", NULL, 0 },

{ "OverflowError e capturavel pelo nome",
  "try {\n"
  "    post(int(flo(\"inf\")))\n"
  "} catch (OverflowError e) {\n"
  "    post(\"cannot convert flo infinity to integer\" in str(e))\n"
  "}\n", "True", NULL, 0 },

{ "os TRES caminhos de chave ausente dao a mesma resposta",
  /* `d[\"z\"]`, `d.z` e `d.pop(\"z\")`: um dia foram tres redacoes diferentes */
  "d = { \"a\": 1 }\n"
  "vistos = []\n"
  "try { post(d[\"z\"]) } catch (e) { addEnd(vistos, str(e).split(\" (\")[0]) }\n"
  "try { post(d.z) } catch (e) { addEnd(vistos, str(e).split(\" (\")[0]) }\n"
  "try { post(d.pop(\"z\")) } catch (e) { addEnd(vistos, str(e).split(\" (\")[0]) }\n"
  "post(len(vistos), vistos[0] == vistos[1] and vistos[1] == vistos[2], vistos[0])\n",
  "3 True 'z'", NULL, 0 },

{ "range com passo 0 e o MESMO erro no builtin e no for each",
  /* saia TypeError num caminho e ValueError no outro */
  "a = \"\"\n"
  "b = \"\"\n"
  "try { post(range(1, 5, 0)) } catch (ValueError e) { a = \"V\" }\n"
  "try { for each i in range(1, 5, 0) { post(i) } } catch (ValueError e) { b = \"V\" }\n"
  "post(a + b)\n", "VV", NULL, 0 },

{ "desempacotar com e sem estrela levanta o MESMO tipo",
  /* sem estrela ja era ValueError; com estrela ficou OutputUnexpectedValues */
  "a = \"\"\n"
  "b = \"\"\n"
  "try { x, y = [1] } catch (ValueError e) { a = \"V\" }\n"
  "try { p, q, *r = [1] } catch (ValueError e) { b = \"V\" }\n"
  "post(a + b)\n", "VV", NULL, 0 },

{ "faltar argumento lista TODOS os que faltam",
  /* citava so o primeiro: quem esquecia tres consertava um por vez */
  /* chamada por um nome de tipo desconhecido: com `f(1)` direto o erro sai
   * antes de rodar, e o que se prova aqui e a frase do binding rodando */
  "funct f(x, y, z) {\n"
  "    return x\n"
  "}\n"
  "g = [f][0]\n"
  "try {\n"
  "    g(1)\n"
  "} catch (e) {\n"
  "    post(\"'y' and 'z'\" in str(e))\n"
  "}\n",
  "True", NULL, 0 },

{ "erro de aridade diz QUANTOS vieram",
  /* \"espera 1 ou 2 argumentos\" obrigava a contar na mao justamente quem
   * acabou de errar a conta. O CPython tem duas redacoes pra isto; a
   * escolhida e a que 97 dos 131 nomes medidos usam. */
  "try {\n"
  "    Object r = round; post(r(1, 2, 3))\n"
  "} catch (e) {\n"
  "    post(\"(3 given)\" in str(e))\n"
  "}\n", "True", NULL, 0 },

{ "erro de json diz onde",
  "import json\n"
  "try {\n"
  "    post(json.parse(\"{\\\"a\\\":1 \\\"b\\\":2}\"))\n"
  "} catch (ValueError e) {\n"
  "    post(\"line 1 column 8 (char 7)\" in str(e))\n"
  "}\n", "True", NULL, 0 },

{ "from X import Y ausente e ImportError; X.Y ausente e AttributeError",
  /* O Python separa os dois, e a separacao e util: `from` fala de IMPORTAR um
   * nome, `.` fala de ACESSAR um membro. Aqui exigiu opcode proprio
   * (OP_IMPORT_FROM) — sem ele a VM ve a mesma busca nos dois casos e nao tem
   * como saber qual erro levantar. */
  "import json\n"
  "m = [json][0]\n"
  "a = \"\"\n"
  "b = \"\"\n"
  "try { post(m.naotem_zz) } catch (AttributeError e) { a = \"A\" }\n"
  "post(a)\n",
  "A", NULL, 0 },
{ "from X import Y ausente cita o modulo",
  "from json import naotem_zz\n",
  "", "ImportError: cannot import name 'naotem_zz' from 'json' (unknown location)", 2 },
{ "modulo ausente diz o nome, no texto do CPython",
  "import naoexiste_zz_kd\n",
  "", "No module named 'naoexiste_zz_kd'", 1 },

/* I19: os apelidos sairam. Canonicos: request, qrcode, psodbc, sqlite3.
 * Modulo que nao existe responde como qualquer outro que nao existe — nao ha
 * caso especial pra apelido morto. A manpu (e o apelido `mp`) saiu inteira
 * no 19.0.0 (decisao dele): `import manpu` tambem e modulo que nao existe. */
{ "os apelidos sairam, e a manpu tambem",
  "import os\n"
  "import sys\n"
  "n = 0\n"
  "for each m in [\"db\", \"qr\", \"mp\", \"requests\", \"sqlite\", \"manpu\"] {\n"
  "    r = os.run([sys.executable, \"-e\", \"import \" + m], True)\n"
  "    if \"No module named\" in r { n = n + 1 }\n"
  "}\n"
  "post(n)\n", "6", NULL, 0 },
{ "os quatro canonicos continuam",
  "import request\nimport qrcode\nimport psodbc\nimport sqlite3\n"
  "post(\"ok\")\n", "ok", NULL, 0 },

{ "o nome do tipo na mensagem e o que o type() devolve",
  /* nao adianta copiar o CPython e dizer 'float'/'tuple'/'NoneType': esses
   * tipos nao existem aqui, e citar um deles seria mentira nova */
  "n = 0\n"
  "try { post(1.0 / 0) } catch (e) { if \"flo\" in str(e) { n = n + 1 } }\n"
  "try { post((1,2)[9]) } catch (e) { if \"tup\" in str(e) { n = n + 1 } }\n"
  "try { post([Null][0] + 1) } catch (e) { if \"Null\" in str(e) { n = n + 1 } }\n"
  "post(n)\n", "3", NULL, 0 },

/* ── L4a DO PLANO DAS CONTRADICOES: nativas de modulo, aridade e tipo ──────
 * (2026-09-12) Strings medidas no binario. */
/* date.hora testava args[i] e imprimia o tipo de args[0]: acusava o int que
 * estava certo e escondia o argumento errado. */
{ "date.hora acusa o argumento errado, nao o primeiro",
  "import date\ndate.hora(1, \"abc\")\n", "", "TypeError: 'str' object cannot be interpreted as an integer", 1 },
{ "date.hora acusa o terceiro quando e ele",
  "import date\ndate.hora(1, 2, [3])\n", "", "TypeError: 'list' object cannot be interpreted as an integer", 1 },
/* toint converte bytes PARA int; dizia "cannot convert 'str' object to bytes". */
{ "bytes.toint diz que pede bytes, nao que converte pra bytes",
  "import bytes\nbytes.toint(\"abc\")\n", "", "TypeError: toint() argument 1 must be byte, not str", 2 },
{ "bytes.concat diz o tipo recebido",
  "import bytes\nbytes.concat(\"abc\")\n", "", "TypeError: concat() argument 1 must be list or tup, not str", 2 },
{ "bytes.join recusa dict dizendo o que aceita",
  "import bytes\nbytes.new(\"-\").join({\"a\": 1})\n", "", "TypeError: join() argument 1 must be list, tup, str or bytes, not dict", 2 },
{ "writelines diz o que pede",
  "f = open(\"wl.txt\", \"w\")\nf.writelines(\"abc\")\n", "", "TypeError: writelines() argument 1 must be list or tup, not str", 2 },
/* request.* assinava o VERBO HTTP ("GET() argument 1 ..."), funcao que nao
 * existe na linguagem. */
{ "request.get assina get(), nao GET()",
  "import request\nrequest.get(123)\n", "", "TypeError: get() argument 1 must be str, not int", 2 },
{ "request.get sem argumento assina get()",
  "import request\nrequest.get()\n", "", "TypeError: get() takes at least 1 argument (0 given)", 2 },
{ "request.head assina head()",
  "import request\nrequest.head(123)\n", "", "TypeError: head() argument 1 must be str, not int", 2 },
/* Sem argumento nao existe args[0]: app.route() lia lixo do slot e saia
 * "argument 1 must be str, not str". */
{ "route() sem argumento e erro de aridade, nao 'not str'",
  "import jinker\napp = jinker.Jinker()\napp.route()\n", "", "TypeError: route() takes at least 1 argument (0 given)", 2 },
{ "get() sem argumento assina get",
  "import jinker\napp = jinker.Jinker()\napp.get()\n", "", "TypeError: get() takes at least 1 argument (0 given)", 2 },

/* ── cors(app, ...): o primeiro argumento e o SERVIDOR, e pode ser mais de um ──
 * A lista era posicional "options,origins,permiser": `cors(http, origins=...)`
 * punha o app em `options` (nao e lista: ignorado) e configurava NADA, calado.
 * Agora os posicionais sao os apps (`*apps` no C), e a config vale por app. */
{ "cors sem o servidor e TypeError que diz a forma",
  "from jinker import cors\ncors(origins=[\"https://x\"])\n",
  "", "TypeError: cors() precisa do servidor como primeiro argumento: cors(app, origins=[...])", 1 },
{ "cors com algo que nao e Jinker no lugar do servidor",
  "from jinker import Jinker, cors\napp = Jinker()\ncors(1, origins=[\"https://x\"])\n",
  "", "TypeError: cors() argument 1 must be Jinker, not int", 1 },
{ "cors(a, b, ...) configura os dois servidores; cors.options()/origins() refletem a chamada",
  "from jinker import Jinker, cors\na = Jinker(\"a\")\nb = Jinker(\"b\")\n"
  "cors(a, b, options=[\"GET\"], origins=[\"https://x\"])\npost(cors.options(), cors.origins())\n",
  "['GET'] ['https://x']", NULL, 0 },
{ "cors(app) so com o servidor: os padroes",
  "from jinker import Jinker, cors\napp = Jinker()\ncors(app)\npost(cors.options(), cors.origins())\n",
  "['GET', 'POST', 'PUT', 'PATCH', 'DELETE'] []", NULL, 0 },
{ "cors: nomeado desconhecido continua sendo erro",
  "from jinker import Jinker, cors\napp = Jinker()\ncors(app, metodos=[\"GET\"])\n",
  "", "TypeError: 'metodos' is an invalid keyword argument for cors()", 1 },
/* writeFile aceita 3 (path, content, encoding) e dizia "exactly 2"; ela e
 * readFile deixavam o argumento sobrando passar calado. */
{ "os.writeFile com 1 argumento diz 'at least 2', nao 'exactly 2'",
  "import os\nos.writeFile(\"f.txt\")\n", "", "TypeError: writeFile() takes at least 2 arguments (1 given)", 2 },
{ "os.writeFile recusa argumento sobrando",
  "import os\nos.writeFile(\"f.txt\", \"a\", \"utf-8\", \"SOBRA\")\n", "", "TypeError: writeFile() takes at most 3 arguments (4 given)", 2 },
{ "os.writeFile com encoding segue aceito",
  "import os\nos.writeFile(\"wf3.txt\", \"acao\", \"latin-1\")\npost(os.readFile(\"wf3.txt\", \"latin-1\"))\n", "acao", NULL, 0 },
{ "os.readFile recusa argumento sobrando",
  "import os\nos.writeFile(\"f.txt\", \"a\")\npost(os.readFile(\"f.txt\", \"utf-8\", \"SOBRA\"))\n", "", "TypeError: readFile() takes at most 2 arguments (3 given)", 2 },
/* os.run tinha `char *vetor[64]`: lista com 63+ itens saia como erro de
 * ARIDADE ("takes at most 2 arguments (2 given)") e a string truncava calada
 * em 62 palavras / 4096 bytes. O vetor cresce; nenhum teto. */
{ "os.run aceita lista com mais de 62 itens",
  "import os\nl = [\"echo\"]\nfor each i in range(70) { l.append(str(i)) }\npost(os.run(l, True).strip().split(\" \").len())\n", "70", NULL, 0 },
{ "os.run em string nao trunca em 62 palavras nem em 4096 bytes",
  "import os\ns = \"echo\"\nfor each i in range(3000) { s = s + \" x\" }\npost(os.run(s, True).strip().split(\" \").len())\n", "3000", NULL, 0 },

/* ── relogio com fracao ──────────────────────────────────────────────────
 *
 * `date.timestamp()` e int em SEGUNDOS: nao dava pra medir 350 ms, nem fazer
 * "levou 1s 240ms", debounce ou prazo proprio. O tipo dele nao mudou (isso
 * quebraria codigo escrito); os dois membros novos e que tem a fracao. */
{ "date.monotonic mede duracao com fracao",
  "import date\n"
  "a = date.monotonic()\n"
  "sleep(0.35)\n"
  "d = date.monotonic() - a\n"
  "post(type(a), d >= 0.3 and d < 0.9)\n", "flo True", NULL, 0 },
{ "date.monotonic so anda pra frente",
  "import date\n"
  "a = date.monotonic()\n"
  "b = date.monotonic()\n"
  "post(b >= a)\n", "True", NULL, 0 },
{ "date.timestamp_ms e o mesmo relogio do timestamp, em milissegundos",
  "import date\n"
  "s = date.timestamp()\n"
  "ms = date.timestamp_ms()\n"
  "post(type(ms), ms // 1000 - s <= 1 and ms // 1000 - s >= -1)\n", "int True", NULL, 0 },

/* ── `os.run(args, capture="live")`: o processo VIVO ──────────────────────
 *
 * Do relatorio do backend da IDE (2026-09-22): com os dois modos de antes nao
 * dava pra escrever no stdin do filho, ler a saida ENQUANTO ele roda, saber o
 * codigo de saida nem matar — e terminal integrado era impossivel. */
{ "run live: escreve no filho, le a saida e pega o codigo",
  "import os\n"
  "p = os.run([\"cat\"], capture=\"live\")\n"
  "p.write(\"oi\\n\")\n"
  "p.close()\n"
  "post(p.read(100).strip())\n"
  "post(p.wait())\n", "oi\n0", NULL, 0 },
{ "run live: o tipo do objeto",
  "import os\np = os.run([\"cat\"], capture=\"live\")\npost(type(p))\np.close()\np.wait()\n",
  "Process", NULL, 0 },
{ "run live: readline devolve linha a linha enquanto o filho roda",
  "import os\n"
  "p = os.run([\"sh\", \"-c\", \"echo a; sleep 0.2; echo b\"], capture=\"live\")\n"
  "post(p.readline().strip())\n"
  "post(p.readline().strip())\n"
  "post(p.wait())\n", "a\nb\n0", NULL, 0 },
{ "run live: o stderr vem separado do stdout",
  "import os\n"
  "p = os.run([\"sh\", \"-c\", \"echo out; echo err 1>&2\"], capture=\"live\")\n"
  "post(p.read(100).strip())\n"
  "post(p.read_err(100).strip())\n"
  "p.wait()\n", "out\nerr", NULL, 0 },
{ "run live: codigo de saida no wait e no returncode",
  "import os\n"
  "p = os.run([\"cat\"], capture=\"live\")\n"
  "post(p.returncode)\n"
  "p.close()\n"
  "post(p.wait())\n"
  "post(p.returncode)\n", "Null\n0\n0", NULL, 0 },
{ "run live: kill mata e o codigo diz o sinal",
  "import os\n"
  "p = os.run([\"sleep\", \"30\"], capture=\"live\")\n"
  "p.kill()\n"
  "post(p.wait())\n", "-15", NULL, 0 },
{ "run live: o pid e o do filho",
  "import os\n"
  "p = os.run([\"sleep\", \"0.2\"], capture=\"live\")\n"
  "post(p.pid > 0)\n"
  "post(p.wait())\n", "True\n0", NULL, 0 },
/* os-1: o `returncode` confere o filho na hora em que e lido, sem esperar o
 * `wait()`: ficava Null depois que o filho acabava, e o `str()` dizia
 * `rodando`. Cada laco tem teto de 5 s, pra o caso nao prender a suite se o
 * defeito voltar. */
{ "os-1: o returncode diz o codigo sem o wait, e o wait depois da o mesmo",
  "import os\n"
  "Object p = os.run([\"sh\", \"-c\", \"exit 3\"], capture=\"live\")\n"
  "int i = 0\n"
  "while p.returncode == Null and i < 5000 {\n"
  "    sleep(0.001)\n"
  "    i++\n"
  "}\n"
  "post(p.returncode, p.wait(), p.returncode)\n"
  "post(str(p).endswith(\"returncode=3>\"))\n", "3 3 3\nTrue", NULL, 0 },
{ "os-1: enquanto o filho roda, o returncode e Null e o str diz rodando",
  "import os\n"
  "Object p = os.run([\"cat\"], capture=\"live\")\n"
  "post(p.returncode, str(p).endswith(\" rodando>\"))\n"
  "p.close()\n"
  "post(p.wait())\n", "Null True\n0", NULL, 0 },
{ "os-1: morto pelo kill, o returncode da -15 sem o wait",
  "import os\n"
  "Object p = os.run([\"sleep\", \"30\"], capture=\"live\")\n"
  "p.kill()\n"
  "int i = 0\n"
  "while p.returncode == Null and i < 5000 {\n"
  "    sleep(0.001)\n"
  "    i++\n"
  "}\n"
  "post(p.returncode, p.kill(0))\n", "-15 False", NULL, 0 },
{ "os-1: o wait de uma tarefa e o returncode lido ao mesmo tempo dao o mesmo codigo",
  "import os\n"
  "Object p = os.run([\"sleep\", \"0.2\"], capture=\"live\")\n"
  "async int funct espera(Object x) {\n"
  "    return x.wait()\n"
  "}\n"
  "Object t = espera(p)\n"
  "int i = 0\n"
  "while p.returncode == Null and i < 5000 {\n"
  "    sleep(0.001)\n"
  "    i++\n"
  "}\n"
  "post(p.returncode, await t)\n", "0 0", NULL, 0 },
/* Com `pty=True` o filho acha que esta num terminal: `input()`, cor e
 * programa interativo passam a funcionar — e o que o terminal integrado pede.
 * O canal do terminal nao e so o texto do filho: no Windows o pseudoconsole
 * abre a sessao com os pedidos dele ao terminal (modo de teclado, foco) e
 * repinta a tela com sequencias de cursor em volta do texto. Por isso os
 * casos leem ATE O FIM ("" = o terminal fechou) e procuram uma marca que so o
 * filho escreve. Sem terminal, o `test -t 0` falha, a marca nao sai e o
 * codigo e 1; sem o canal unico, a marca do stderr nao chega no `read`. */
{ "run live com pty: o filho ve um terminal",
  "import os\n"
  "p = os.run([\"sh\", \"-c\", \"test -t 0 && echo tem-terminal\"], capture=\"live\", pty=True)\n"
  "s = \"\"\n"
  "parte = p.read(100)\n"
  "while parte != \"\" {\n"
  "    s = s + parte\n"
  "    parte = p.read(100)\n"
  "}\n"
  "post(\"tem-terminal\" in s)\n"
  "post(p.wait())\n", "True\n0", NULL, 0 },
{ "run live com pty: o stderr chega junto, como num terminal",
  "import os\n"
  "p = os.run([\"sh\", \"-c\", \"echo pelo-stderr 1>&2\"], capture=\"live\", pty=True)\n"
  "s = \"\"\n"
  "parte = p.read(100)\n"
  "while parte != \"\" {\n"
  "    s = s + parte\n"
  "    parte = p.read(100)\n"
  "}\n"
  "post(\"pelo-stderr\" in s)\n"
  "post(p.read_err(10) == \"\")\n"
  "p.wait()\n", "True\nTrue", NULL, 0 },
/* O `os.cmd` passa a linha pro shell do sistema (`/bin/sh -c` ou `cmd.exe /d
 * /s /c`). A linha usa o que os DOIS entendem: aspas duplas e `>`/`2>&1`. A
 * saída do `echo` do cmd.exe traz `\r\n`, que o `strip` tira. */
{ "os.cmd roda a linha no shell do sistema: aspas duplas e redirecionamento",
  "import os\n"
  "import sys\n"
  "os.cmd(\"echo oi> o.txt\")\n"
  "post(os.readFile(\"o.txt\").strip())\n"
  "post(os.cmd(\"\\\"\" + sys.executable + \"\\\" -e \\\"post(1+1)\\\"\", True))\n"
  "os.cmd(\"\\\"\" + sys.executable + \"\\\" -e \\\"post(3)\\\" > r.txt 2>&1\")\n"
  "post(os.readFile(\"r.txt\").strip())\n",
  "oi\n2\n3", NULL, 0 },
{ "run com pty exige capture live ou True",
  "import os\nos.run([\"echo\", \"oi\"], capture=False, pty=True)\n", "",
  "ValueError: run(): pty=True precisa de capture=\"live\" ou capture=True (ninguem leria o terminal)", 1 },
/* Um caractere de 4 bytes cortado entre duas leituras nao pode sair pela
 * metade. O `read` espera o resto da sequencia chegar: devolver "" com o
 * processo ainda escrevendo diria "acabou" no meio da palavra. */
{ "run live: caractere de 4 bytes cortado entre dois read nao sai pela metade",
  "import os\n"
  "p = os.run([\"sh\", \"-c\", \"printf '\\\\360\\\\240'; sleep 0.3; printf '\\\\256\\\\267'\"], capture=\"live\")\n"
  "a = p.read(10)\n"
  "b = p.read(10)\n"
  "post(len(a))\n"
  "post(len(b))\n"
  "post(a + b)\n"
  "p.wait()\n", "1\n0\n\xf0\xa0\xae\xb7", NULL, 0 },
{ "run live: using fecha os canais no fim do bloco",
  "import os\n"
  "using os.run([\"cat\"], capture=\"live\") as p {\n"
  "    p.write(\"x\\n\")\n"
  "    p.close()\n"
  "    post(p.read(10).strip())\n"
  "}\n"
  "post(\"fim\")\n", "x\nfim", NULL, 0 },
/* Defeitos que vinham junto com o fork de antes. */
/* O bit do SIGPIPE (sinal 13) e o de valor 1 no QUARTO digito hexadecimal da
 * direita pra esquerda da mascara `SigIgn`. A mascara INTEIRA nao serve de
 * afirmacao: quem rodou a suite pode ter ignorado outro sinal (o `nohup`
 * ignora o SIGHUP), e isso desce por heranca sem ter nada a ver com o motor. */
/* Observados pelo que o filho FAZ, e não pelo /proc (que só o Linux tem): com
 * o SIGPIPE de volta ao padrão, o `yes` morre pelo sinal quando o `head`
 * fecha o cano (código 141 = 128 + 13); herdando o "ignorar", ele sai com
 * erro (1).
 * Os descritores: uma TESTEMUNHA, o número de um socket aberto no motor, não
 * pode existir no filho, e o 2 (herdado de propósito) tem que existir — é o
 * que prova que o `test -e /dev/fd/N` enxerga herança naquele sistema. Contar
 * as linhas do `ls /dev/fd` media o `ls`: no macOS ele abre um descritor a
 * mais (o da pasta de volta) e dava 5 com o motor limpo. O socket é o
 * terceiro aberto, pra não cair no 3, que o filho reusa pro cano do exec. */
{ "processo filho nao herda o SIGPIPE ignorado do motor",
  "import os\n"
  "p = os.run([\"sh\", \"-c\", \"(yes; echo $? >&2) | head -n 1 > /dev/null\"], capture=\"live\")\n"
  "p.wait()\n"
  "post(p.read_err().strip())\n", "141", NULL, 0 },
{ "processo filho nao herda os descritores abertos do motor",
  "import os\n"
  "import sockets\n"
  "a = sockets.socket()\n"
  "b = sockets.socket()\n"
  "s = sockets.socket()\n"
  "n = str(s.fileno())\n"
  "post(os.run([\"sh\", \"-c\", \"test -e /dev/fd/2 && echo 2:herdou; test -e /dev/fd/\" + n + \" && echo socket:herdou || echo socket:limpo\"], capture=True).strip())\n"
  "a.close()\n"
  "b.close()\n"
  "s.close()\n", "2:herdou\nsocket:limpo", NULL, 0 },

/* ── L4c DO PLANO DAS CONTRADICOES: servicos, tabelas, metadata ──────────
 * (2026-09-12) Strings medidas no binario. */
/* body/search sem conexao mandavam chamar .select(), que por si so falha. */
{ "MailReader.body sem conexao nomeia o passo certo",
  "import mail\nm = mail.MailReader()\nm.body(\"1\")\n", "",
  "RuntimeError: erro de execução: chame .conn() e .login() antes de .body()", 1 },
{ "MailReader.search sem conexao nomeia o passo certo",
  "import mail\nm = mail.MailReader()\nm.search(\"ALL\")\n", "",
  "RuntimeError: erro de execução: chame .conn() e .login() antes de .search()", 1 },
/* json: profundidade e RecursionError nos dois lados (escrever e ler); saia
 * TypeError porque so vm->erro era escrito. */
{ "json.stringify aninhado demais e RecursionError",
  "import json\nv = [1]\nfor each i in range(79) { v = [v] }\ntry { json.stringify(v) } catch (RecursionError e) { post(\"pegou:\", e) }\n",
  "pegou: json aninhado demais (linha 4)", NULL, 0 },
{ "json.parse aninhado demais e RecursionError",
  "import json\ntry { json.parse(\"[\" * 200 + \"]\" * 200) } catch (RecursionError e) { post(\"pegou:\", e) }\n",
  "pegou: json aninhado demais (linha 2)", NULL, 0 },
/* assert(cond, mensagem=) — o nome publicado pela tabela — transformava
 * condicao verdadeira em falha ("veio True, esperava Null"). */
{ "assert honra mensagem= pelo nome publicado",
  "post(assert(True, mensagem=\"tudo certo\"))\npost(assert(1, esperado=1))\n"
  "try { assert(False, mensagem=\"deu ruim\") } catch (AssertionError e) { post(\"pegou:\", e) }\n"
  "try { assert(1, esperado=2, mensagem=\"nota\") } catch (AssertionError e) { post(\"pegou:\", e) }\n"
  "try { assert(1, 2, \"nota\") } catch (AssertionError e) { post(\"pegou:\", e) }\n",
  "True\nTrue\npegou: deu ruim (linha 3)\npegou: nota — veio 1, esperava 2 (linha 4)\npegou: nota — veio 1, esperava 2 (linha 5)", NULL, 0 },
/* save(caminho=Null): a tabela declara o default Null e o metodo o recusava. */
{ "save(caminho=Null) e o mesmo que save() no arquivo e no PoolFile",
  "import os\nos.writeFile(\"sv.txt\", \"conteudo\")\nf = open(\"sv.txt\", \"r\")\npost(f.save(caminho=Null))\n"
  "p = os.loadFile(\"sv.txt\", \"rb\")\npost(p.save(caminho=Null))\n",
  "./sv.txt\n<PoolFile 'sv.txt' (8 bytes)>", NULL, 0 },
/* sendto: o codigo lia o endereco do ULTIMO argumento; a ordem publicada
 * pela tabela (data, address, flags) — posicional ou por nome — era recusada. */
{ "sendto segue a ordem da tabela, posicional e por nome",
  "import sockets\nu1 = sockets.socket(sockets.AF_INET, sockets.SOCK_DGRAM)\nu1.bind((\"127.0.0.1\", 0))\nporta = u1.getsockname()[1]\n"
  "u2 = sockets.socket(sockets.AF_INET, sockets.SOCK_DGRAM)\n"
  "post(u2.sendto(\"posicional\", (\"127.0.0.1\", porta), 0))\npost(u1.recv(64).decode())\n"
  "post(u2.sendto(data=\"nomeado\", address=(\"127.0.0.1\", porta), flags=0))\npost(u1.recv(64).decode())\n"
  "post(u2.sendto(\"sem flags\", (\"127.0.0.1\", porta)))\npost(u1.recv(64).decode())\nu1.close(); u2.close()\n",
  "10\nposicional\n7\nnomeado\n9\nsem flags", NULL, 0 },
{ "sendto: flags que nao e int e TypeError",
  "import sockets\nu2 = sockets.socket(sockets.AF_INET, sockets.SOCK_DGRAM)\nu2.sendto(\"x\", (\"127.0.0.1\", 9), \"flags\")\n",
  "", "TypeError: 'str' object cannot be interpreted as an integer", 1 },
/* O WebSocket da jinker saiu no 19.0.0 (decisao dele): `app.socket` e
 * `app.channel` sao membros que nao existem, com a frase de qualquer membro
 * que nao existe, antes de rodar e rodando, na mesma linha. O decorador passa
 * pelo checador como qualquer chamada (motor-33). O cliente
 * (`request.ws_connect`) continua, testado no `teste/jinker_roda.pr`. */
{ "WebSocket da jinker saiu: app.channel(...) antes de rodar",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\napp.channel(forAll=\"x\")\n",
  "", "AttributeError: 'Jinker' object has no method 'channel'", 2 },
{ "WebSocket da jinker saiu: @app.socket(...) antes de rodar",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n@app.socket(\"/ws\")\nfunct ws() {\n    return \"x\"\n}\n",
  "", "AttributeError: 'Jinker' object has no method 'socket'", 2 },
{ "WebSocket da jinker saiu: rodando (pelo Object), a mesma frase na mesma linha",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\nObject a = app\n"
  "try { a.channel(forAll=\"x\") } catch (AttributeError e) { post(e) }\n"
  "try { post(a.socket) } catch (AttributeError e) { post(e) }\n",
  "'Jinker' object has no method 'channel' (linha 4)\n'Jinker' object has no attribute 'socket' (linha 5)", NULL, 0 },
{ "WebSocket da jinker saiu: @a.socket(...) rodando (pelo Object), na linha do decorador",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\nObject a = app\n@a.socket(\"/ws\")\nfunct ws() {\n    return \"x\"\n}\n",
  "", "AttributeError: 'Jinker' object has no method 'socket'", 1 },
/* motor-6: o `request` da jinker só existe DENTRO de um handler de rota (ou
 * do middleware). A VM o injeta no slot global quando o servidor sobe, e a
 * doc diz "disponível automaticamente dentro de qualquer rota". Fora da rota
 * o `--check` aprovava e rodando dava `NameError: name 'request' is not
 * defined`. */
{ "motor-6: o request fora de uma rota e NameError antes de rodar",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\nid = request.path_param(\"id\")\npost(id)\n",
  "", "NameError: name 'request' is not defined", 2 },
{ "motor-6: o request dentro da rota passa no --check",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n\n@app.route(\"/x\")\nstr funct h() {\n    return request.path_param(\"id\")\n}\n",
  "", NULL, 0 },
{ "motor-6: o request no @app.get e no middleware passa no --check",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n\n@app.get(\"/x\")\nstr funct h() {\n    return request.method\n}\n\n@app.middleware()\nvoid funct mw() {\n    post(request.method)\n}\n",
  "", NULL, 0 },
{ "motor-6: a funct fora da rota que usa request e recusada, a de dentro nao",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n\nstr funct fora() {\n    return request.method\n}\n\n@app.route(\"/x\")\nstr funct h() {\n    return \"ok\"\n}\n",
  "", "NameError: name 'request' is not defined", 2 },
{ "motor-6: o from jinker import request continua ligando o nome",
  "from jinker import request\npost(request.text())\n",
  "Null", NULL, 0 },
/* motor-7: o checador nao conferia os MEMBROS do `request` da rota. O tipo
 * dele e o `RequestProxy` do `--metadata`, e o `tp_de` passou a devolve-lo
 * dentro do handler (motor-6). A frase e a mesma que o motor da rodando. */
{ "motor-7: o metodo que o request nao tem e recusado antes de rodar",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n\n@app.route(\"/x\")\nstr funct h() {\n    return request.get_query(\"a\")\n}\n",
  "", "'RequestProxy' object has no method 'get_query'", 2 },
{ "motor-7: a propriedade que o request nao tem e recusada antes de rodar",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n\n@app.route(\"/x\")\nstr funct h() {\n    return request.nao_existe\n}\n",
  "", "'RequestProxy' object has no attribute 'nao_existe'", 2 },
{ "motor-7: os membros que o request tem passam no --check",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\n\n@app.route(\"/x\")\nstr funct h() {\n    str a = request.get(\"a\")\n    str b = request.method\n    str c = request.path_param(\"id\")\n    return a + b + c\n}\n",
  "", NULL, 0 },
/* motor-11: os tipos que ficavam de fora da tabela medida. O `--check`
 * aceitava qualquer quantidade e o motor recusava rodando. Os que nascem sem
 * servidor entraram na tabela (DbConnection, DbCursor); o `jinker.cors` e um
 * VALOR de modulo que se chama, e o medidor passou a incluir os `value`; e o
 * `get_json`/`text` do `request` passaram a conferir a aridade no motor. */
{ "motor-11: o jinker.cors(0) e recusado antes de rodar, como rodando",
  "import jinker\nObject c = jinker.cors(0)\n",
  "", "cors() argument 1 must be Jinker, not int", 2 },
{ "motor-11: o jinker.cors(app) passa no --check",
  "import jinker\nJinker app = jinker.Jinker()\nObject c = jinker.cors(app)\n",
  "", NULL, 0 },
/* motor-12: chamar o que nao se chama. A propriedade chamada como metodo
 * dava `PoolFile.name() takes no keyword arguments`, como se fosse metodo sem
 * parametro, e rodando dava `'str' object is not callable`. A constante de
 * modulo chamada ja era recusada pelo motor-11. */
{ "motor-12: a propriedade chamada como metodo e recusada antes de rodar",
  "import os\nos.writeFile(\"x.txt\", \"conteudo\")\nPoolFile f = os.loadFile(\"x.txt\", mode=\"rb\")\nstr n = f.name()\n",
  "", "'str' object is not callable", 2 },
{ "motor-12: o metodo de verdade continua passando no --check",
  "import os\nos.writeFile(\"x.txt\", \"conteudo\")\nPoolFile f = os.loadFile(\"x.txt\", mode=\"rb\")\nbyte b = f.bytes()\n",
  "", NULL, 0 },
{ "motor-12: a constante de modulo chamada e recusada antes de rodar",
  "import sockets\nint x = sockets.AF_INET(0)\n",
  "", "'int' object is not callable", 2 },
/* motor-43: o `PoolFile` era DOIS tipos com o mesmo nome. O `open()` devolvia
 * um handle com read/write/close, e o `os.loadFile(mode="rb")` o arquivo
 * carregado em memoria, com name/size/bytes. Os dois respondiam `PoolFile` no
 * `type()`, e o `--metadata` publicava a UNIAO — o `--check` aprovava
 * `loadFile(...).read()` e o motor recusava rodando. Decisao do Kleber
 * (2026-11-11): "um tipo so, com todos os metodos". */
{ "motor-43: o PoolFile do loadFile tambem le, como o do open",
  "import os\nos.writeFile(\"x.txt\", \"linha1\\nlinha2\\n\")\nPoolFile f = os.loadFile(\"x.txt\", mode=\"rb\")\npost(f.readline().strip())\npost(len(f.readlines()))\nPoolFile g = os.loadFile(\"x.txt\", mode=\"rb\")\npost(len(g.read()))\n",
  "b'linha1'\n1\n14", NULL, 0 },
{ "motor-43: o PoolFile do loadFile escreve e o save grava o que foi escrito",
  "import os\nos.writeFile(\"y.txt\", \"abc\")\nPoolFile f = os.loadFile(\"y.txt\", mode=\"rb\")\nf.write(\"def\")\npost(f.bytes())\nf.save(\"z.txt\")\npost(os.readFile(\"z.txt\"))\n",
  "b'abcdef'\nabcdef", NULL, 0 },
{ "motor-43: o PoolFile do open tambem tem bytes e name",
  "import os\nos.writeFile(\"w.txt\", \"conteudo\")\nObject a = open(\"w.txt\", \"r\")\npost(type(a), a.name, a.bytes())\na.close()\n",
  "PoolFile w.txt b'conteudo'", NULL, 0 },
/* motor-13: o tipo do `app.route(...)` tinha dois nomes. O `--metadata`
 * publica `RouteRegistrar` (e a doc tem docs/jinker/RouteRegistrar/), e o
 * motor e o checador chamavam de `_RouteRegistrar`. */
{ "motor-13: o RouteRegistrar declarado e aceito, com o nome da doc",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\nRouteRegistrar r = app.route(\"/x\")\n",
  "", NULL, 0 },
{ "motor-13: o membro que o RouteRegistrar nao tem e recusado antes de rodar",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\napp.route(\"/x\").p2_nao_existe()\n",
  "", "'RouteRegistrar' object has no method 'p2_nao_existe'", 2 },
{ "motor-13: o retorno do register e Null, e o --check sabe",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\nvoid funct f() { return }\nint x = app.route(\"/x\").register(f)\n",
  "", "variável x esperava int, recebeu Null", 2 },
{ "motor-11: a aridade do DbCursor.execute e conferida antes de rodar",
  "import psodbc\nDbConnection c = psodbc.connect(driver=\"sqlite\", base=\":memory:\")\nDbCursor cur = c.cursor()\ncur.execute()\n",
  "", "execute() takes at least 1 argument (0 given)", 2 },
/* jinker-14: os argumentos do `app(...)` e do `cors(...)`. A porta 70000
 * escutava na 4464 e o terminal dizia 70000; `port="8080"` subia na 2000;
 * `workers` fora de 1..256 virava 1 ou 256; o texto no lugar da lista de
 * origens era ignorado, e o servidor ficava aberto a toda origem. Nada
 * aqui chega a abrir porta: todo erro sai antes. */
{ "jinker-14: os argumentos do app(...) fora do tipo ou da faixa",
  "from jinker import Jinker\nJinker app = Jinker(__name__)\nObject rodar = app\n"
  "try { rodar(port=\"8080\") } catch (TypeError e) { post(e) }\n"
  "try { rodar(port=70000) } catch (OverflowError e) { post(e) }\n"
  "try { rodar(port=-1) } catch (OverflowError e) { post(e) }\n"
  "try { rodar(workers=0) } catch (ValueError e) { post(e) }\n"
  "try { rodar(workers=1000) } catch (ValueError e) { post(e) }\n"
  "try { rodar(debug=1) } catch (TypeError e) { post(e) }\n"
  "try { rodar(host=5) } catch (TypeError e) { post(e) }\n"
  "try { rodar(True, \"127.0.0.1\", 2000, False, 1, 9) } catch (TypeError e) { post(e) }\n"
  "try { rodar(x=1) } catch (TypeError e) { post(e) }\n",
  "app() argument 'port' must be int, not str (linha 4)\n"
  "app(): port must be 0-65535 (linha 5)\n"
  "app(): port must be 0-65535 (linha 6)\n"
  "app(): workers fora da faixa 1..256: 0 (linha 7)\n"
  "app(): workers fora da faixa 1..256: 1000 (linha 8)\n"
  "app() argument 'debug' must be bool, not int (linha 9)\n"
  "app() argument 'host' must be str, not int (linha 10)\n"
  "app() takes at most 5 arguments (6 given) (linha 11)\n"
  "'x' is an invalid keyword argument for app() (linha 12)", NULL, 0 },
{ "jinker-14: os argumentos do cors(...) e os itens das listas",
  "from jinker import Jinker, cors\nJinker app = Jinker(__name__)\n"
  "try { cors(app, origins=\"https://x.com\") } catch (TypeError e) { post(e) }\n"
  "try { cors(app, origins=[\"https://x.com\", 1]) } catch (TypeError e) { post(e) }\n"
  "try { cors(app, options=[\"GET\", Null]) } catch (TypeError e) { post(e) }\n"
  "try { cors(app, local=Null) } catch (TypeError e) { post(e) }\n"
  "cors(app, origins=(\"https://y.com\", \"https://z.com\"))\npost(cors.origins())\n",
  "cors() argument 'origins' must be list, tup or Null, not str (linha 3)\n"
  "cors() argument 'origins' item 1 must be str, not int (linha 4)\n"
  "cors() argument 'options' item 1 must be str, not Null (linha 5)\n"
  "cors() argument 'local' must be bool, not Null (linha 6)\n"
  "['https://y.com', 'https://z.com']", NULL, 0 },
/* jinker-12: o status do `json(data, status)` e do `send(texto, status)`
 * segue a regra do `.status()`: o texto era ignorado calado, e 99999 saia
 * em `HTTP/1.1 99999 Server Error`, que o cliente recusa. `Null` nao mexe.
 * E o nan e ValueError, como no json.stringify (a jinker dizia TypeError). */
{ "jinker-12: o status do json() e do send() pela regra do status()",
  "from jinker import JinkerResponse\n"
  "try { JinkerResponse().json({\"a\": 1}, \"201\") } catch (TypeError e) { post(e) }\n"
  "try { JinkerResponse().json({\"a\": 1}, 99999) } catch (ValueError e) { post(e) }\n"
  "try { JinkerResponse().send(\"x\", 42) } catch (ValueError e) { post(e) }\n"
  "JinkerResponse r = JinkerResponse().status(418)\n"
  "post(r.json({\"a\": 1}).status_code)\npost(r.json({\"a\": 1}, Null).status_code)\n"
  "post(r.send(\"x\", 201).status_code)\n"
  "try { JinkerResponse().json({\"n\": flo(\"nan\")}) } catch (ValueError e) { post(e) }\n",
  "'str' object cannot be interpreted as an integer (linha 2)\n"
  "json(): codigo HTTP fora da faixa 100..999: 99999 (linha 3)\n"
  "send(): codigo HTTP fora da faixa 100..999: 42 (linha 4)\n"
  "418\n418\n201\n"
  "Out of range float values are not JSON compliant: nan (linha 9)", NULL, 0 },
/* ── L5 DO PLANO DAS CONTRADICOES: qrcode (2026-09-12) ─────────────────────
 * A frase citava sempre 2953 (o teto de L) em qualquer nivel; em H o corte
 * real e menos da metade. Agora diz o teto do nivel pedido. Strings medidas. */
{ "QR: teto do nivel L na frase",
  "import qrcode\nq = qrcode.QRCode(error_correction=qrcode.ERROR_CORRECT_L)\nq.add_data(\"x\" * 2954)\nq.make()\n",
  "", "dados grandes demais pro QR (max 2953 bytes no nivel L)", 1 },
{ "QR: teto do nivel M na frase",
  "import qrcode\nq = qrcode.QRCode(error_correction=qrcode.ERROR_CORRECT_M)\nq.add_data(\"x\" * 2332)\nq.make()\n",
  "", "dados grandes demais pro QR (max 2331 bytes no nivel M)", 1 },
{ "QR: teto do nivel Q na frase",
  "import qrcode\nq = qrcode.QRCode(error_correction=qrcode.ERROR_CORRECT_Q)\nq.add_data(\"x\" * 1664)\nq.make()\n",
  "", "dados grandes demais pro QR (max 1663 bytes no nivel Q)", 1 },
{ "QR: teto do nivel H na frase",
  "import qrcode\nq = qrcode.QRCode(error_correction=qrcode.ERROR_CORRECT_H)\nq.add_data(\"x\" * 1274)\nq.make()\n",
  "", "dados grandes demais pro QR (max 1273 bytes no nivel H)", 1 },
{ "QR: 2953 bytes em L ainda cabem",
  "import qrcode\nq = qrcode.QRCode(error_correction=qrcode.ERROR_CORRECT_L)\nq.add_data(\"x\" * 2953)\nq.make()\npost(\"coube\")\n",
  "coube", NULL, 0 },
/* O caso do dono: assinatura de um PNG REAL (gerado pelo motor) lida em "rb"
 * e comparada com o literal b"..." — era `name 'b' is not defined`. */
{ "byte: assinatura de PNG real lida em rb bate com o literal",
  "import qrcode\nqrcode.make(\"oi\").save(\"q.png\")\nusing open(\"q.png\", \"rb\") as f {\n    sig = f.read(8)\n    post(sig == b\"\\x89PNG\\r\\n\\x1a\\n\", sig)\n}\n",
  "True b'\\x89PNG\\r\\n\\x1a\\n'", NULL, 0 },

/* ── Plano 6, lote 8 (2026-10-14): libs ────────────────────────────────────
 * O regex que o `re` sabe conferir está em casos_regex_re.c (gerado, com o
 * Python de oráculo); aqui o que não cabe lá. As frases e posições do json
 * são as do Python 3.15 (conferidas); a regra do Parsing é a decisão dele
 * (milhar no formato BR, "não" é False). */
{ "lote 8: regex de padrao linear longo (CSV de 3 mil campos, literal de 6 mil) casa sem teto fixo",
  "import regex\nstr csv = \"ab,\" * 3000 + \"fim\"\npost(regex.match(\"(\?:[a-z]+,)*[a-z]+\", csv))\npost(regex.search(regex.escape(\"ab\" * 3100), \"zz\" + \"ab\" * 3100 + \"zz\"))\n",
  "True\nTrue", NULL, 0 },
{ "lote 8: json.stringify de nan/inf e ValueError; chave Null/True/numero vira texto",
  "import json\nfor each v in [flo(\"nan\"), [flo(\"inf\")], {\"a\": -flo(\"inf\")}] {\n    try {\n        post(json.stringify(v))\n    } catch (ValueError e) {\n        post(e)\n    }\n}\npost(json.stringify({Null: 1, True: 2, 3: \"x\"}))\n",
  "Out of range float values are not JSON compliant: nan (linha 4)\nOut of range float values are not JSON compliant: inf (linha 4)\nOut of range float values are not JSON compliant: -inf (linha 4)\n{\"null\": 1, \"true\": 2, \"3\": \"x\"}", NULL, 0 },
{ "lote 8: json.parse conta caractere na posicao e acusa a virgula sobrando como o Python 3.13+",
  "import json\nfor each s in [\"{\\\"ação\\\": \\\"não\\\" \\\"x\\\": 1}\", \"[1, ]\", \"{\\\"a\\\": 1 , }\", \"[1,,2]\", \"[\\\"ç\\\", x]\"] {\n    try {\n        json.parse(s)\n    } catch (ValueError e) {\n        post(e)\n    }\n}\n",
  "Expecting ',' delimiter: line 1 column 16 (char 15) (linha 4)\nIllegal trailing comma before end of array: line 1 column 3 (char 2) (linha 4)\nIllegal trailing comma before end of object: line 1 column 9 (char 8) (linha 4)\nExpecting value: line 1 column 4 (char 3) (linha 4)\nExpecting value: line 1 column 7 (char 6) (linha 4)", NULL, 0 },
{ "lote 8: os.loadFile devolve PoolFile por padrao; mode r e o texto e json/csv parseiam",
  "import os\nos.writeFile(\"nota.txt\", \"nota\")\nos.writeFile(\"v.csv\", \"a,b\\n1,2\\n\\n3,4\\n\\n\")\nos.writeFile(\"config.json\", \"{\\\"versao\\\": 3}\")\nPoolFile t = os.loadFile(\"nota.txt\")\nstr tx = t.decode()\nlist l = os.loadFile(\"v.csv\")\nstr a = os.loadFile(\"config.json\", mode=\"r\")\ndict c = os.loadFile(\"config.json\")\npost(tx, len(l), l)\npost(a, c)\ntry {\n    str p = os.loadFile(\"nota.txt\")\n} catch (Exception e) {\n    post(e)\n}\n",
  "nota 2 [{'a': '1', 'b': '2'}, {'a': '3', 'b': '4'}]\n{\"versao\": 3} {'versao': 3}\nvariável p esperava str, recebeu PoolFile (linha 13)", NULL, 0 },
/* motor-8: o `mode` e conferido ANTES de tocar no disco, como o `open` do
 * Python. O `os_procura` resolvia o caminho primeiro e falhava com ENOENT, e
 * `os.loadFile("nao_existe.txt", mode="xyz")` dava FileNotFoundError — a
 * pagina do `loadFile` mostra o ValueError sem criar arquivo nenhum. */
{ "motor-8: o mode invalido e ValueError mesmo com o arquivo que nao existe",
  "import os\ntry { os.loadFile(\"nao_existe.txt\", mode=\"xyz\") } catch (e) { post(type(e), e) }\n",
  "str loadFile: 'xyz' nao e um mode valido — use 'r' ou 'rb' (linha 2)", NULL, 0 },
{ "motor-8: o mode valido com o arquivo que nao existe continua FileNotFoundError",
  "import os\ntry { os.loadFile(\"nao_existe.txt\", mode=\"r\") } catch (e) { post(type(e), e) }\n",
  "str [Errno 2] No such file or directory: 'nao_existe.txt' (linha 2)", NULL, 0 },
/* os-4: a virgula no fim da ultima linha abre um campo, vazio, tambem sem a
 * quebra de linha no fim do arquivo (o csv.DictReader do Python 3.15 da o
 * mesmo). Sem a quebra, o campo sumia: `1,` dava null, e o vazio a mais nao
 * ia pra chave null. */
{ "os-4: o campo vazio do fim do CSV sem a quebra de linha no fim",
  "import os\nos.writeFile(\"f1.csv\", \"a,b\\n1,\")\nos.writeFile(\"f2.csv\", \"a,b\\n1,2,\")\n"
  "os.writeFile(\"f3.csv\", \"a\\n,\")\nos.writeFile(\"f4.csv\", \"a,b\\r\\n1,\")\n"
  "for each n in [\"f1.csv\", \"f2.csv\", \"f3.csv\", \"f4.csv\"] {\n    post(os.loadFile(n))\n}\n",
  "[{'a': '1', 'b': ''}]\n[{'a': '1', 'b': '2', Null: ['']}]\n[{'a': '', Null: ['']}]\n[{'a': '1', 'b': ''}]", NULL, 0 },
{ "os-4: com a quebra de linha no fim, o CSV da o mesmo",
  "import os\nos.writeFile(\"f1.csv\", \"a,b\\n1,\\n\")\nos.writeFile(\"f2.csv\", \"a,b\\n1,2,\\n\")\n"
  "os.writeFile(\"f3.csv\", \"a\\n,\\n\")\nos.writeFile(\"f4.csv\", \"a,b\\r\\n1,\\r\\n\")\n"
  "for each n in [\"f1.csv\", \"f2.csv\", \"f3.csv\", \"f4.csv\"] {\n    post(os.loadFile(n))\n}\n",
  "[{'a': '1', 'b': ''}]\n[{'a': '1', 'b': '2', Null: ['']}]\n[{'a': '', Null: ['']}]\n[{'a': '1', 'b': ''}]", NULL, 0 },
{ "lote 8: os.readFile sem encoding confere o UTF-8",
  "import os\nos.writeFile(\"l1.txt\", \"café\", encoding=\"latin-1\")\ntry {\n    str x = os.readFile(\"l1.txt\")\n} catch (UnicodeDecodeError e) {\n    post(e)\n}\npost(os.readFile(\"l1.txt\", encoding=\"latin-1\"))\n",
  "'utf-8' codec can't decode byte 0xe9 in position 3: unexpected end of data (linha 4)\ncafé", NULL, 0 },
/* os-2 e motor-35: o trecho invalido MAXIMO, como o decodificador do Python
 * (a "U+FFFD Substitution of Maximal Subparts" do Unicode, 3.9). A frase
 * cita a faixa quando o trecho tem mais de um byte (citava so o primeiro), e
 * o `replace` poe um U+FFFD por trecho (punha um por byte). */
{ "os-2: o readFile cita a faixa do trecho invalido",
  "import os\nimport bytes\nos.writeFile(\"u1.txt\", bytes.fromhex(\"e28228\"))\n"
  "os.writeFile(\"u2.txt\", bytes.fromhex(\"41f09f98\"))\n"
  "for each n in [\"u1.txt\", \"u2.txt\"] {\n    try {\n        str t = os.readFile(n)\n"
  "    } catch (UnicodeDecodeError e) {\n        post(e)\n    }\n}\n",
  "'utf-8' codec can't decode bytes in position 0-1: invalid continuation byte (linha 7)\n"
  "'utf-8' codec can't decode bytes in position 1-3: unexpected end of data (linha 7)", NULL, 0 },
{ "os-2: o decode estrito cita a faixa, e o trecho de um byte continua o byte",
  "import bytes\nfor each h in [\"e28228\", \"41e282\", \"f09f9841\", \"ff\"] {\n    try {\n"
  "        bytes.fromhex(h).decode(\"utf-8\")\n    } catch (UnicodeDecodeError e) {\n        post(e)\n    }\n}\n",
  "'utf-8' codec can't decode bytes in position 0-1: invalid continuation byte (linha 4)\n"
  "'utf-8' codec can't decode bytes in position 1-2: unexpected end of data (linha 4)\n"
  "'utf-8' codec can't decode bytes in position 0-2: invalid continuation byte (linha 4)\n"
  "'utf-8' codec can't decode byte 0xff in position 0: invalid start byte (linha 4)", NULL, 0 },
{ "motor-35: o replace poe um U+FFFD por trecho invalido, e o ignore tira o trecho",
  "import bytes\nfor each h in [\"e28228\", \"f09f98\", \"8080\", \"e282e282ac\", \"80\"] {\n"
  "    post(h, bytes.fromhex(h).decode(\"utf-8\", \"replace\").encode(\"utf-8\").hex())\n}\n"
  "post(bytes.fromhex(\"e28228\").decode(\"utf-8\", \"ignore\"), bytes.fromhex(\"f09f9841\").decode(\"utf-8\", \"ignore\"))\n",
  "e28228 efbfbd28\nf09f98 efbfbd\n8080 efbfbdefbfbd\ne282e282ac efbfbde282ac\n80 efbfbd\n( A", NULL, 0 },
/* o `mkfifo` com `capture=True`, que espera: sem capture o `run` dispara e
 * volta com o PID (a doc do run), e o `readFile` corria contra o `mkfifo` —
 * na VPS perdia 2 de 3 vezes */
{ "lote 8: os.readFile le FIFO ate o fim, e nao pelo tamanho",
  "import os\nos.run([\"mkfifo\", \"canal\"], capture=True)\nObject w = os.run([\"sh\", \"-c\", \"printf 'linha1\\\\nlinha2\\\\n' > canal\"], capture=\"live\")\nstr t = os.readFile(\"canal\")\npost(len(t), t.split(\"\\n\"))\npost(w.wait())\n",
  "14 ['linha1', 'linha2', '']\n0", NULL, 0, NULL, 0, "unix" },
{ "lote 8: os.mkdir com barra no fim, exist_ok sobre arquivo e erro, rmdir force sem teto de 32",
  "import os\nos.mkdir(\"d/m1/\")\npost(os.isdir(\"d/m1\"))\nos.mkdir(\"d/m1/\", exist_ok=True)\nos.writeFile(\"d/nota.txt\", \"x\")\ntry {\n    os.mkdir(\"d/nota.txt\", exist_ok=True)\n} catch (FileExistsError e) {\n    post(e)\n}\nstr c = \"arv\"\nint i = 0\nwhile (i < 40) {\n    c = c + \"/n\" + str(i)\n    i++\n}\nos.mkdir(c)\nos.writeFile(c + \"/folha.txt\", \"x\")\nos.writeFile(\"arv/n0/outra.txt\", \"y\")\nos.rmdir(\"arv\", True)\npost(os.exists(\"arv\"))\n",
  "True\n[Errno 17] File exists: 'd/nota.txt' (linha 7)\nFalse", NULL, 0 },
/* os-5 e os-3: o os.mkdir faz o que o os.makedirs do Python faz. O `.` no
 * fim volta sem erro quando a pasta de cima acabou de ser criada (dava
 * File exists depois de criar), e a pasta do meio que nao da pra criar e o
 * erro, com o caminho ate ela (citava o caminho inteiro). */
{ "os-5: o mkdir de `b/f/.` cria b/f sem erro, e com b/f existindo e File exists",
  "import os\nos.mkdir(\"b/f/.\")\nos.mkdir(\"c/d/./.\")\npost(os.isdir(\"b/f\"), os.isdir(\"c/d\"))\n"
  "try {\n    os.mkdir(\"b/f/.\")\n} catch (FileExistsError e) {\n    post(e)\n}\n"
  "os.mkdir(\"b/f/.\", exist_ok=True)\nos.mkdir(\"e/./g\")\npost(os.isdir(\"e/g\"))\n",
  "True True\n[Errno 17] File exists: 'b/f/.' (linha 6)\nTrue", NULL, 0 },
{ "os-3: a pasta do meio que nao da pra criar e o erro, com o caminho ate ela",
  "import os\nos.writeFile(\"f\", \"x\")\nfor each c in [\"f/g/h\", \"f/./a\", \"f/g\"] {\n    try {\n"
  "        os.mkdir(c, exist_ok=True)\n    } catch (NotADirectoryError e) {\n        post(e)\n    }\n}\n"
  "post(os.exists(\"f/g\"))\n",
  "[Errno 20] Not a directory: 'f/g' (linha 5)\n[Errno 20] Not a directory: 'f/.' (linha 5)\n"
  "[Errno 20] Not a directory: 'f/g' (linha 5)\nFalse", NULL, 0 },
/* O os.code saiu no 20.0.0 (decisao dele): abria o primeiro editor do PATH
 * (code, cursor, zed, nano ou vim) e deixava ele rodando solto. Agora e um
 * membro que nao existe, com a frase de qualquer membro que nao existe, antes
 * de rodar e rodando, na mesma linha. */
{ "os.code saiu: antes de rodar",
  "import os\nos.code()\n",
  "", "AttributeError: module 'os' has no attribute 'code'", 2 },
{ "os.code saiu: rodando (pelo Object), a mesma frase na mesma linha",
  "import os\nObject m = os\ntry { m.code(\".\") } catch (AttributeError e) { post(e) }\n"
  "try { post(m.code) } catch (AttributeError e) { post(e) }\n",
  "module 'os' has no attribute 'code' (linha 3)\nmodule 'os' has no attribute 'code' (linha 4)", NULL, 0 },
{ "lote 8: os.run com texto divide pela regra do shlex",
  "import os\nimport sys\nstr eu = \"'\" + sys.executable + \"'\"\npost(os.run(eu + \" -e \\\"import sys; post(sys.argv[1:])\\\" --titulo=\\\"dois nomes\\\" a\\\"b c\\\"d \\\"\\\" x\\\\ y 'a\\\\b'\", capture=True).strip())\nfor each cmd in [\"printf \\\"aberta\", \"printf x\\\\\"] {\n    try {\n        os.run(cmd, capture=True)\n    } catch (ValueError e) {\n        post(e)\n    }\n}\n",
  "['--titulo=dois nomes', 'ab cd', '', 'x y', 'a\\\\b']\nNo closing quotation (linha 7)\nNo escaped character (linha 7)", NULL, 0, NULL, 0, "unix" },
{ "lote 8: dotenv sem teto de linha, e o environ ve o .env como o getenv",
  "import os\nfrom dotenv import load\nos.writeFile(\"longo.env\", \"CHAVE_XYZ=\" + \"A\" * 5000 + \"==\\nDEPOIS_XYZ=ok\\n\")\ndict d = load(\"longo.env\")\nfor each k in d.keys() {\n    post(k, len(d[k]))\n}\nos.writeFile(\".env\", \"SEGREDO_L8=abc\\r\\n\")\npost(os.environ(\"SEGREDO_L8\"), os.getenv(\"SEGREDO_L8\"))\n",
  "CHAVE_XYZ 5002\nDEPOIS_XYZ 2\nabc abc", NULL, 0 },
{ "lote 8: Parsing com sinal, regra BR de milhar, inteiro grande, expoente, sem teto e o boolean do nao",
  "import Parsing\npost(Parsing.integer(\"-5\"), Parsing.integer(\"R$ 19,90\"), Parsing.integer(\"12.7\"), Parsing.integer(\"R$ 1.234\"), Parsing.integer(\"127.abc\"))\npost(Parsing.integer(\"99999999999999999999\"), Parsing.integer(True), Parsing.integer(flo(\"inf\")), Parsing.integer(\"1e5\"))\npost(Parsing.floating(\"-19,90\"), Parsing.floating(\"1e5\"), Parsing.floating(\"1.299,90\"), Parsing.floating(\"1.234\"), Parsing.floating(\"3.14\"))\nstr longo = \"palavra \" * 300\npost(len(Parsing.string(longo)), Parsing.integer(\" \" * 300 + \"42\"), Parsing.floating(\"R$\" + \" \" * 300 + \"19,90\"))\npost(Parsing.string(\"R$ 1.299,90\", to flo), Parsing.boolean(\"não\"), Parsing.boolean(\"NÃO\"), Parsing.boolean(\" off \"), Parsing.boolean(\"sim\"))\npost(type(Parsing.TransientValue([1, 2], to list)), Parsing.JSONformatt(\"123\"), Parsing.JSONformatt(\"[1]\"))\n",
  "-5 19 12 1234 127\n99999999999999999999 1 0 100000\n-19.9 100000.0 1299.9 1234.0 3.14\n2399 42 19.9\n1299.9 False False False True\nstr {} [1]", NULL, 0 },
/* motor-27: o Parsing.string junta os brancos pela regua da linguagem, a do
 * split() e do isspace (cp_eh_branco), andando por caractere; so via o
 * espaco, o tab, o \n e o \r. Os separadores U+001C a U+001F ficam no
 * texto, como no split() (o Python os conta como branco; a linguagem, nao). */
{ "motor-27: o Parsing.string junta cada branco da linguagem, como o split()",
  "import Parsing\nlist r = []\n"
  "for each c in [12288, 133, 11, 12, 160, 8232, 8233, 5760, 8192, 8239, 8287] {\n"
  "    str s = \" a\" + chr(c) + chr(c) + \"b \" + chr(c)\n"
  "    r.append(Parsing.string(s) == \"a b\" and Parsing.string(s) == \" \".join(s.split()))\n"
  "}\npost(r)\n",
  "[True, True, True, True, True, True, True, True, True, True, True]", NULL, 0 },
{ "motor-27: corridas misturadas de branco viram um espaco so",
  "import Parsing\npost(\"[\" + Parsing.string(\" \\t\\U00003000a\\x85\\xa0\\x0b b\\U00002028\\U00002028c\\r\\n\") + \"]\")\n",
  "[a b c]", NULL, 0 },
{ "motor-27: os separadores U+001C a U+001F ficam no texto, como no split()",
  "import Parsing\nstr s = \"a\\x1cb  \\x1dc\\x1e\\x1f\"\n"
  "post(Parsing.string(s) == \"a\\x1cb \\x1dc\\x1e\\x1f\", Parsing.string(s) == \" \".join(s.split()))\n",
  "True True", NULL, 0 },
{ "motor-27: de controle, o espaco, o tab e as quebras de linha",
  "import Parsing\npost(\"[\" + Parsing.string(\" a\\tb\\nc\\r\\nd  \") + \"]\", \"[\" + Parsing.string(\"\") + \"]\")\n",
  "[a b c d] []", NULL, 0 },
{ "lote 8: apelido JSON usado como modulo e NameError antes de rodar",
  "import json\nlist l = JSON.parse(\"[1]\")\npost(l)\n",
  "", "NameError: name 'JSON' is not defined", 2 },
{ "lote 8: apelido String usado como valor e NameError antes de rodar",
  "post(String.upper(\"a\"))\n",
  "", "NameError: name 'String' is not defined", 2 },
/* funcoes novas (2026-12-23): substr, is_eof, glob, html, send(content_type) e request.query */
{ "str.substr: inicio/tamanho em code point, negativo e Null",
  "post(\"abcdef\".substr(1, 3))\npost(\"abcdef\".substr(-2))\npost(\"abcdef\".substr(2))\n"
  "post(\"caf\xc3\xa9\".substr(3, 1))\npost(\"ab\".substr(0, -1))\npost(\"abc\".substr(99))\n"
  "try { post(\"abc\".substr(\"x\")) } catch (TypeError e) { post(e) }\n",
  "bcd\nef\ncdef\n\xc3\xa9\n\n\nsubstr() argument 1 must be int, not str (linha 7)", NULL, 0 },
{ "sys.stdin.is_eof: True depois de ler tudo (stdin fechado)",
  "import sys\npost(sys.stdin.read())\npost(sys.stdin.is_eof())\n",
  "Null\nTrue", NULL, 0 },
{ "os.glob: padrao casa e devolve ordenado; sem casa -> []",
  "import os\nos.writeFile(\"g1.txt\", \"1\")\nos.writeFile(\"g2.txt\", \"2\")\n"
  "post(os.glob(\"g?.txt\"))\npost(os.glob(\"naoexiste_*.txt\"))\n"
  "try { post(os.glob(1)) } catch (TypeError e) { post(e) }\n",
  "['g1.txt', 'g2.txt']\n[]\nglob() argument 1 must be str, not int (linha 6)", NULL, 0 },
{ "JinkerResponse.html e send(content_type): tipo do corpo",
  "from jinker import JinkerResponse\n"
  "post(JinkerResponse().html(\"<h1>x</h1>\").status_code)\n"
  "post(JinkerResponse().send(\"a,b\", 200, \"text/csv\").status_code)\n"
  "try { JinkerResponse().send(\"x\", 200, 1) } catch (TypeError e) { post(e) }\n"
  "try { JinkerResponse().send(\"x\", 200, \"\") } catch (ValueError e) { post(e) }\n",
  "200\n200\nsend() argument 3 must be str, not int (linha 4)\nsend(): content_type vazio (linha 5)", NULL, 0 },
{ "request.query: fora de handler -> Null; chave nao-str -> TypeError",
  "from jinker import request\n"
  "post(request.query())\npost(request.query(\"q\"))\n"
  "try { post(request.query(1)) } catch (TypeError e) { post(e) }\n",
  "Null\nNull\nquery() argument 1 must be str, not int (linha 4)", NULL, 0 },
};

const int NC_LIBS = N_CASOS(CASOS_LIBS);
