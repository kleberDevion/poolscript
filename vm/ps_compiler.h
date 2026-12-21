/*
 * Compilador AST → bytecode da Jinga, em C puro.
 *
 * Fronteira de acoplamento: o compilador NÃO conhece `Value`, `Obj` nem o
 * GC da VM. Ele emite constantes numa forma neutra (`PSConst`), e é a VM que
 * as converte em valores gerenciados ao carregar. Sem isso o compilador
 * precisaria alocar objetos sob o coletor antes de existir uma VM — e
 * strings de constante nasceriam como lixo coletável no meio da compilação.
 *
 * A tabela de protótipos já sai PLANA do compilador: `MAKE_FUNCTION` carrega
 * índice de protótipo, não índice de constante.
 */
#ifndef PS_COMPILER_H
#define PS_COMPILER_H

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "ps_ast.h"
#include "ps_lexer.h"
#include "ps_caminho.h"   /* PS_CAMINHO_MAX: o arquivo do erro de outro módulo */
#include "ps_parser.h"

/* Parâmetros FIXOS por funct (o `self` conta; `*args` e `**kwarg` não). O
 * binding da chamada marca cada um num vetor desse tamanho, então o limite é
 * da DECLARAÇÃO: o compilador recusa ali, e a chamada nunca vê mais que isso. */
#define PS_MAX_PARAMS 256

/* No argumento do GET_MEMBER e do LOAD_BASE_MEMBRO: o membro vai ser CHAMADO
 * (`x.m(...)`). O resto do argumento é o índice da constante com o nome. É o
 * que deixa o erro de membro ausente dizer "method" numa chamada e "attribute"
 * numa leitura — a mesma frase pras duas mandava procurar um campo quando o
 * código chama um método. */
#define PS_ARG_CHAMADO 0x40000000

/* Constante numa forma que não depende do runtime. */
typedef enum { K_NULL = 0, K_BOOL, K_INT, K_FLO, K_STR, K_BIGINT, K_BYTES } PSConstKind;

typedef struct {
    PSConstKind kind;
    union {
        int64_t i;      /* K_INT, K_BOOL */
        double  d;      /* K_FLO */
        char   *s;      /* K_STR/K_BIGINT/K_BYTES: dono (com o tamanho antes) */
    };
} PSConst;

/* Os textos de constante levam o tamanho de 4 bytes antes do ponteiro (o
 * struct fica 16 bytes em vez de 24: num arquivo com 1 milhão de functs são
 * 2-3 constantes pequenas por proto). O ponteiro continua sendo o do texto,
 * então `ps_const_slen` lê o cabeçalho e o dono solta por `ps_const_str_free`. */
static inline char *ps_const_str_novo(const char *s, int32_t n)
{
    int32_t *b = (int32_t *)malloc((size_t)n + 1 + sizeof(int32_t));
    if (!b) return NULL;
    b[0] = n;
    char *p = (char *)(b + 1);
    if (n > 0 && s) memcpy(p, s, (size_t)n);
    p[n] = '\0';
    return p;
}

static inline int32_t ps_const_slen(const PSConst *k)
{
    int32_t n = 0;
    if (k && (k->kind == K_STR || k->kind == K_BIGINT || k->kind == K_BYTES) && k->s)
        memcpy(&n, k->s - sizeof(int32_t), sizeof(n));
    return n;
}

static inline void ps_const_str_free(char *s)
{
    if (s) free(s - sizeof(int32_t));
}

/* Uma variável capturada por uma funct ANINHADA. `em_local` diz de onde ela
 * vem quando o closure é montado: 1 = célula que está num slot local do frame
 * de fora, 0 = célula que o closure de fora já tinha (captura em cadeia,
 * quando o aninhamento tem mais de um nível). */
typedef struct {
    int32_t em_local;
    int32_t idx;
} PSUpval;

/* Uma variável local, com a FAIXA de bytecode em que ela existe.
 *
 * Não dá pra guardar só um vetor `nome[slot]`: `nlocals` é marca d'água e os
 * slots são REAPROVEITADOS entre blocos — o slot 2 é `x` dentro de um `if` e
 * `y` no `for` seguinte. Um vetor plano mostraria o nome errado no debugger.
 * Com a faixa, quem inspeciona um frame parado no `ip` sabe exatamente quais
 * nomes estão vivos ali. */
typedef struct {
    char    *nome;
    int32_t  slot;
    int32_t  ip_ini;    /* primeira palavra de code em que o nome vale */
    int32_t  ip_fim;    /* primeira palavra em que já NÃO vale (-1 = aberta) */
} PSVarDbg;

/* Um trecho de código de um proto que pertence ao corpo de uma classe (ver
 * `PSProto.faixas_classe`). */
typedef struct {
    int32_t ip_ini;     /* primeira palavra de code do trecho */
    int32_t ip_fim;     /* primeira palavra que já não é dele */
    int32_t classe;     /* índice do descritor da classe */
} PSFaixaClasse;

/* Um membro que a classe DECLARA: método, campo do corpo, campo declarado num
 * método (`private str nome = n`) e o `__init__` gerado dos campos. É a
 * declaração que decide o acesso: a primeira classe, na ordem de busca de
 * membro, que declara o nome diz se ele é `private` e se é `static`. */
#define PS_MEMB_PRIVADO   1   /* `private` */
#define PS_MEMB_ESTATICO  2   /* campo `static`: mora na classe, não no objeto */
/* campo de instância do corpo SEM valor (`int x`): só o construtor gerado da
 * classe dele o grava — é o que a frase do campo ausente explica */
#define PS_MEMB_SEM_VALOR 4
/* O fim da frase "'X' object has no attribute 'x'" quando o campo foi
 * declarado sem valor e nada o gravou: a MESMA no `--check` e rodando, montada
 * nos dois em duas etapas com o mesmo teto. Os `%s`: o campo, a classe que o
 * declara e o campo. */
#define PS_FRASE_SEM_VALOR ": o campo %s de %s foi declarado sem valor e nada o gravou " \
                           "(de um valor na declaracao ou grave self.%s no __init__)"
#define PS_FRASE_SEM_VALOR_CAP 200
typedef struct {
    char   *nome;
    int32_t marcas;     /* PS_MEMB_* */
    char   *tipo;       /* tipo escrito do campo `static` (NULL = sem tipo) */
} PSMembroDecl;

typedef struct {
    /* Agrupado por tamanho (8, 4, 2, 1): os campos estavam misturados e
     * havia 8 bytes de buraco entre os ponteiros e os inteiros. */
    char    *nome;
    int32_t *code;      /* pares [opcode, arg] */
    int32_t *linhas;    /* linha do fonte de cada INSTRUÇÃO (ncode/2 entradas:
                         * a da palavra `ip` é `linhas[ip / 2]`) — pro erro de
                         * runtime dizer ONDE aconteceu */
    int32_t *colunas;   /* coluna do fonte de cada instrução (idem) — pro
                         * cursor `^^^` cair na posição certa */
    PSConst *consts;
    /* Nome de cada parâmetro, na ordem. Só existe pra resolver argumento
     * nomeado em runtime — o call site não sabe qual função vai chamar. */
    char   **param_nomes;
    /* Tipo declarado de cada parâmetro (`funct f(str nome)`), na mesma ordem.
     * NULL na posição = parâmetro sem tipo; NULL no vetor = nenhum tem. É só
     * CHECAGEM em runtime: a linguagem não converte argumento nenhum. */
    char   **param_tipos;
    /* Variáveis de fora que esta funct captura (closure). Vazio na maioria
     * das functs: só uma funct DECLARADA DENTRO de outra tem upvalue. */
    PSUpval *upvals;
    char   **upval_nomes;   /* nome de cada upvalue — só pra mensagem de erro */
    /* Tabela de variáveis locais com faixa de vida — só o debugger usa. */
    PSVarDbg *vars;
    /* Trechos deste proto que são corpo de uma classe e rodam aqui, na
     * unidade de fora: o inicializador de campo `static` e a expressão do
     * decorador de método. Cada faixa [ip_ini, ip_fim) diz a classe. */
    PSFaixaClasse *faixas_classe;
    /* Bloco único com os vetores/textos do proto (ver `proto_coalesce`):
     * quando não NULL, os ponteiros acima apontam para dentro dele e ele é
     * solto de uma vez só. Módulos e protos gigantes ficam no caminho antigo
     * (NULL). */
    void          *bloco;

    int32_t  ncode;
    /* Profundidade máxima da pilha de valores que o código alcança, medida do
     * início do frame: um passo sobre o código pronto
     * (`ps_pilha_max_do_codigo`), com o efeito de cada opcode (a coluna
     * `tira`/`deixa` de `ps_opcodes.def`) e fila de trabalho pelos alvos de
     * salto. É a cota exata de toda entrada de frame na VM. */
    int32_t  pilha_max;
    int32_t  pilha_max_ip;  /* a instrução que chega a `pilha_max`: onde o erro de cota aponta */
    int32_t  nconsts;
    int32_t  nlocals;
    /* `funct f(a, *args, **kwarg)`: o slot local que recebe a tup dos
     * posicionais excedentes e o do dict dos nomeados sem parâmetro. -1 =
     * a funct não tem. Ficam FORA de `nparams`/`param_nomes`: `args=1` na
     * chamada não casa com o parâmetro, cai no dict como qualquer nome. */
    int32_t  slot_vararg;
    int32_t  slot_kwarg;
    int32_t  nupvals;
    int32_t   nvars;
    /* A classe (índice do descritor em `classes`) em cujo corpo este código
     * foi ESCRITO: método, `__init__` gerado, e a lambda e a funct aninhada
     * dentro deles. -1 = fora de classe. É o "de dentro" do `private`: quem
     * acessa é o código escrito na classe, não o proto que está rodando. */
    int32_t   classe;
    int32_t        nfaixas_classe;

    uint16_t nparams;     /* só os parâmetros FIXOS (sem `*args`/`**kwarg`) */
    uint16_t ndefaults;   /* quantos parâmetros finais têm valor padrão */
    uint8_t  eh_gerador;  /* contém `yield` — chamar cria gerador, não frame */
    uint8_t  eh_async;    /* `async funct` — chamar cria fibra+future, não roda inline */
    /* `@static`: chamável direto na Entity (`Classe.metodo()`), sem instância.
     * Sem esta marca a VM tinha que ADIVINHAR pelo 1º parâmetro chamar-se
     * `self` — e aí `Classe.metodoNormal()` passava batido, dropava o self em
     * silêncio e o erro saía no parâmetro seguinte. */
    uint8_t  eh_static;
    /* `nonnull funct`: o gerador confere o Null passado já na chamada (o
     * prólogo, que tem o CHECK_NONNULL, só roda no 1º pedido) */
    uint8_t  eh_nonnull;
} PSProto;

/* Descritor de Entity produzido pela compilação. Os PAIS não entram aqui:
 * eles são resolvidos em runtime (podem ser declarados depois), então o
 * MAKE_CLASS os recebe pela pilha. */
typedef struct {
    char    *nome;
    char   **met_nomes;
    int32_t *met_protos;
    int32_t  nmetodos;
    int32_t  npais;
    /* Os membros que a classe declara, um por nome, com as marcas private e
     * static (ver PSMembroDecl). A VM barra o `private` de fora da classe e
     * grava o `static` na classe dona por qualquer grafia. */
    PSMembroDecl *membros;
    int32_t       nmembros;
    /* A classe em cujo corpo esta foi declarada (classe dentro de método de
     * outra), ou -1. O código desta também é "de dentro" daquela. */
    int32_t  fora;
    /* O proto dos campos com valor padrão (`self.campo = padrão`), que a VM
     * roda em toda instância antes do `__init__`; -1 = a classe não tem. */
    int32_t  campos_proto;
    /* `private class Nome {` — a classe INTEIRA não é exportada no import. */
    int32_t  classe_privada;
    /* Campos de instância com tipo escrito — `nome: str` no corpo e `private
     * str nome = x` dentro de um método —, nome e tipo em paralelo. A VM
     * confere toda escrita neles (OP_SET_MEMBER). */
    char   **tip_nomes;
    char   **tip_tipos;
    int32_t  ntip;
} PSClassDef;

/* Literal de parâmetro do campo de model (`in=[…]`, `not_in=[…]`): o tipo
 * do campo diz qual membro vale (`s` em str, `i` em int/bool, `d` em flo). */
typedef struct {
    int32_t tipo;
    int64_t i;
    double  d;
    char   *s;
} PSModelLit;

/* Campo de `model`, na forma neutra do compilador. Além do tipo e do
 * `length`, os parâmetros que validam o DADO: `regex` (str), `in`/`not_in`
 * (valores permitidos/proibidos), `min`/`max` (int, flo), `optional`
 * (pode faltar ou ser Null), `of` (tipo de cada item de uma list) e o
 * tipo que é OUTRO model (estrutura aninhada). Tudo literal, decidido na
 * compilação. */
typedef struct {
    char   *nome;
    int32_t tipo;         /* TIPO_* da VM; -1 = outro model (`tipo_model`) */
    char   *tipo_model;   /* nome do model aninhado, quando tipo == -1 */
    int32_t length;       /* -1 = sem limite (str: caracteres; int: dígitos; list: itens) */
    char   *regex;        /* NULL = sem padrão */
    PSModelLit *in;       int32_t n_in;
    PSModelLit *not_in;   int32_t n_not_in;
    int     tem_min, tem_max;
    double  min, max;
    int     optional;
    int32_t of_tipo;      /* -1 = sem `of`; TIPO_* do item; -2 = model (`of_model`) */
    char   *of_model;
} PSModelCampoDef;

typedef struct {
    char            *nome;
    PSModelCampoDef *campos;
    int32_t          ncampos;
} PSModelDef;

/* Membro de `enum`, na forma neutra do compilador. O VALOR explícito não fica
 * aqui: é expressão, compilada e empilhada antes do MAKE_ENUM. `tem_valor`
 * diz se este membro empilha um valor (explícito) ou é auto-numerado. */
typedef struct {
    char   *nome;
    int32_t tem_valor;   /* 1 = valor explícito na pilha; 0 = auto */
} PSEnumMembroDef;

typedef struct {
    char            *nome;
    PSEnumMembroDef *membros;
    int32_t          nmembros;
} PSEnumDef;

/* Um erro da tipagem estática, com a posição. `classe` é o nome do erro como a
 * VM o daria rodando: AttributedValueError (tipo), TypeError (aridade da
 * chamada), AttributeError (membro que o tipo não tem). */
typedef struct {
    char    msg[256];
    char    classe[32];
    int32_t linha;
    int32_t col;
    /* Onde o nó acusado TERMINA (logo depois do último caractere); 0 = não
     * medido. O `--check` publica como `l2`/`c2`. */
    int32_t linha_fim;
    int32_t col_fim;
    /* Erro que na verdade está em OUTRO arquivo — o módulo importado que não
     * compila, acusado na linha do `import`: o arquivo e a linha de dentro
     * dele, pro quadro mostrar onde o defeito está (vazio = este arquivo). */
    char    arquivo[PS_CAMINHO_MAX];
    int32_t linha_arq;
    int32_t col_arq;
    /* O NOME que o quadro do outro arquivo aponta (`'f' e private`): o
     * cursor vai em cima dele na linha, e nao na palavra-chave. */
    char    nome_arq[64];
} PSErroTipo;

/* Assinatura de uma funct de topo, sem a AST inteira. Os textos e o vetor
 * `params` vivem na arena `keep` do módulo; `a` de um parâmetro da AST só
 * interessava como marca "tem default", então não é copiado. */
typedef struct {
    const char *nome;
    const char *tipo;
    /* i2 (0 = fixo, 1 = *args, 2 = **kwarg) e tem_default ficam no vetor de
     * duas flags por parâmetro logo depois deste array, dentro do mesmo
     * bloco da assinatura: o struct de 24 bytes vira 16 + 2. */
} PSParamSig;

typedef struct {
    const char *nome;
    const char *ret;         /* tipo escrito canônico, ou NULL */
    PSParamSig *params;
    int32_t     nparams;
    int32_t     line, col;   /* casa a declaração nas duas releituras */
    uint8_t     is_async;
    uint8_t     tem_yield;
    uint8_t     decorado;
    uint8_t     is_private;
} PSFuncSig;

typedef struct {
    PSProto *protos;    /* índice 0 = módulo */
    int32_t  nprotos;

    char   **globais;   /* nome de cada global, indexado */
    int32_t  nglobais;

    PSClassDef *classes;
    int32_t     nclasses;

    PSModelDef *models;
    int32_t     nmodels;

    PSEnumDef  *enums;
    int32_t     nenums;

    /* Nomes de MODULO marcados `private` — funct, class, model, enum,
     * variavel, desempacotamento: nao saem no `import`, no `from ... import`
     * nem no `*`. `priv_linhas`/`priv_cols` (paralelos) guardam ONDE cada um
     * foi declarado: o traceback do acesso negado mostra a declaracao. */
    char   **priv_globais;
    int32_t *priv_linhas;
    int32_t *priv_cols;
    int32_t  npriv_globais;

    /* O que o `import` deste arquivo enxerga: os nomes que ele liga no nível
     * do arquivo — funct, Entity, enum, model, variável, o que ele importou
     * (inclusive por `*`) e o que uma funct grava com `global x` —, sem
     * `private` e sem nome interno. É a regra de `from m import x`, de `m.x`
     * e de `from m import *`, num lugar só: o escopo que o próprio compilador
     * já calcula. O nome que a VM pré-liga no módulo (builtin, exceção,
     * `__name__`) só entra se o arquivo o redefinir. */
    char   **exportados;
    int32_t  nexportados;

    /* 1 = algum `*` do topo NÃO foi resolvido (o módulo não foi achado, não
     * compila, ou a cadeia de `*` é funda demais pra expandir). A lista de
     * `exportados` então está INCOMPLETA: quem expande este arquivo tem que
     * recusar em vez de entregar uma lista que perdeu nomes em silêncio. */
    int      estrela_incompleta;

    int      ok;
    char     erro[256];
    int32_t  erro_linha;
    int32_t  erro_col;
    /* 1 = o PROGRAMA está errado (SyntaxError); 0 = o compilador é que ainda
     * não emite este nó (NotImplementedError). Sem isto todo erro de compilação
     * saía como "NotImplementedError", inclusive `base()` fora de lugar — o
     * nome do erro não tinha nada a ver com o problema.
     * 2 = erro da TIPAGEM ESTÁTICA: a lista inteira está em `erros_tipo` (o
     * primeiro também em `erro`), e o programa não chega a rodar. */
    int      erro_do_programa;
    PSErroTipo *erros_tipo;
    int32_t     nerros_tipo;

    /* Functs públicas de topo, na ordem do fonte. O array é do programa; as
     * assinaturas e seus textos pertencem à arena `keep`. */
    PSFuncSig **func_sigs;
    int32_t     nfunc_sigs;
    /* Textos dos nomes de `globais` (soltos de uma vez em ps_compila_free). */
    PSArena     globais_arena;
} PSPrograma;

/* `import *` é resolvido NA COMPILAÇÃO: o compilador pergunta quais nomes o
 * módulo exporta e compila como se a lista tivesse sido escrita
 * (`from m import a, b, c`). Escopo de bloco, sombra do
 * `for each`, tipo declarado e reexportação saem da maquinaria de sempre.
 *
 * `nomes_de` recebe o módulo codificado como no OP_IMPORT_MOD e devolve 1 com
 * os nomes (vetor e strings em malloc; o compilador libera), 2 quando a lista
 * veio INCOMPLETA (um ciclo de `*` cortou a expansão: o resto dos nomes só
 * existe rodando, então o checador estático não pode dar nome como
 * inexistente), 3 quando o módulo NÃO EXISTE e quem pergunta é o `--check` (o
 * compilador acusa `ImportError: No module named` na linha do import), ou 0
 * quando não compila, está em ciclo, ou não foi achado mas quem pergunta vai
 * RODAR — aí o `*` fica pro runtime dar o ImportError/SyntaxError de sempre na
 * linha do import. */
/* Um módulo `.pr` importado, como o checador estático o enxerga: a AST (as
 * assinaturas das functs e classes, pra conferir chamada e membro antes de
 * rodar), o que ele exporta (`m.x` que não existe é AttributeError antes de
 * rodar) e se a lista veio cortada por um ciclo de `*` (aí nome ausente não
 * é erro). Tudo é do resolvedor e vale até o fim do processo. */
typedef struct {
    PSNode      *programa;
    const char  *caminho;        /* absoluto — vai na mensagem do ImportError */
    char       **exportados;
    int32_t      nexportados;
    /* Assinaturas compactas das functs públicas de topo. O array passa do
     * programa ao cache do módulo; os nós de Entity/model/enum continuam em
     * `programa`. */
    PSFuncSig  **func_sigs;
    int32_t      nfunc_sigs;
    int          incompleto;
    /* O módulo foi achado mas NÃO compila (sintaxe ou tipo): a classe e a
     * frase do primeiro erro, as mesmas que o import daria rodando. */
    int          falhou;
    char         erro_classe[32];
    char         erro_msg[256];
    char         erro_arquivo[PS_CAMINHO_MAX];   /* onde o erro está de verdade (pode ser mais fundo) */
    int32_t      erro_linha;
    int32_t      erro_col;
} PSModuloAst;

typedef struct {
    int  (*nomes_de)(void *ctx, const char *modulo, char ***nomes, int32_t *n);
    /* O módulo `.pr` que `modulo` (codificado como no `nomes_de`) nomeia: 1 com
     * a AST e os exportados; 2 quando foi achado mas não compila (`falhou`,
     * com o erro — o checador acusa na linha do import); 3 quando NÃO EXISTE e
     * quem pergunta é o `--check` (o checador acusa `No module named`); 0
     * quando é nativo, está em ciclo, ou não foi achado mas quem pergunta vai
     * RODAR (o checador fica cego pra ele, e o runtime dá o erro de sempre).
     * Regra 5 da tipagem estática: chamada a funct/método de `.pr` importado
     * tem aridade, nomes e tipos conferidos antes de rodar. */
    int  (*modulo_de)(void *ctx, const char *modulo, const PSModuloAst **out);
    void  *ctx;
} PSResolvedor;

/* Compila a AST. Sempre devolve algo que precisa de ps_compila_free,
 * inclusive em erro. Sem resolvedor (`--check`), o `*` compila na forma não
 * resolvida. */
PSPrograma *ps_compila(PSNode *programa);
PSPrograma *ps_compila_com(PSNode *programa, const PSResolvedor *resolve);
void        ps_compila_free(PSPrograma *p);

/* Compila DIRETO DO FONTE, sem a árvore do arquivo inteiro na memória: o
 * arquivo é lido uma declaração de topo por vez, duas vezes (colher os
 * cabeçalhos; gerar o código). É o mesmo resultado de lexer + parser +
 * `ps_compila_com`, com a memória de UMA declaração em vez da do arquivo.
 *
 * `fc` recebe a lista do lexer (`ok`, `erro`, `avisos`, `erros`; sem os
 * tokens) e o resultado do parser (`ok`, `erro`, `erros`, e em `programa` a
 * árvore PODADA: os cabeçalhos que outro arquivo consulta ao importar este —
 * é o que o cache de módulos guarda). Os dois são de quem chamou:
 * `ps_lexer_free` e `ps_parse_free`. Com erro de sintaxe (lexer ou parser)
 * devolve NULL e não compila; sem memória, NULL com os dois campos NULL.
 * `recupera` é o do parser: com ele, todos os erros de sintaxe, não só o
 * primeiro (sem a segunda passada de sincronia: pra lista definitiva com
 * grupo sem par, `ps_parse_fonte`). */
typedef struct {
    PSTokenList   *lexer;
    PSParseResult *parse;
} PSFonteCompilado;
PSPrograma *ps_compila_fonte(const char *fonte, size_t len, int recupera,
                             const PSResolvedor *resolve, PSFonteCompilado *fc);

/* Nome legível do opcode — usado no desmonte e no teste diferencial. */
const char *ps_op_nome(int32_t op);
/* O bytecode de cada proto, uma instrução por linha (`jinga --bytecode`). */
void ps_desmonta(const PSPrograma *prog, FILE *saida);

/* O módulo de um nó de import, codificado como o OP_IMPORT_MOD e a expansão
 * do `*` o recebem (`.a.b`, ou \x01 + literal entre aspas). `encoded` tem 512
 * bytes. Exposto pro `-o` embutir os módulos que o programa alcança,
 * resolvendo-os com o MESMO nome que o import vai usar rodando. */
void ps_import_modulo_codificado(const PSNode *n, char *encoded);

#endif /* PS_COMPILER_H */
