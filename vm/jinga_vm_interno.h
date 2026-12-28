/*
 * vm/jinga_vm_interno.h — o que cruza a fronteira do núcleo da VM.
 *
 * Pelo PLANO-VM-MODULAR.md (Fase 1): a VM inteira era um TU só, com tudo
 * `static`. Para um arquivo novo (o depurador, um driver) chamar as funções
 * do núcleo, os tipos, macros e protótipos que ATRAVESSAM a fronteira moram
 * aqui. Regra do plano: só entra o que um arquivo novo realmente chama —
 * nada de "pode vir a precisar", senão o header vira lixeira.
 *
 * Fase 1 é MOVIMENTO: este conteúdo veio de jinga_vm.c sem uma linha de
 * lógica mudada. A ordem dos tipos é a mesma; os comentários são os deles.
 */
#ifndef PS_JINGA_VM_INTERNO_H
#define PS_JINGA_VM_INTERNO_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <stdlib.h>
#include <sqlite3.h>

/* Fase 2: o header agora descreve TIPOS que carregam handles de fora (o
 * Proto aponta PSUpval/PSVarDbg/PSMembroDecl; os objetos, PSRegex, mpz_t,
 * sqlite3 e os clientes de mail/banco/jinker). Quem inclui o header primeiro
 * — o vm_debug.c — não tem como saber o que o núcleo trazia antes; então os
 * cabeçalhos vêm com o tipo que depende deles. */
#include "ps_so.h"
#include "ps_compiler.h"
#include "h_mail.h"
#include "h_db.h"
#include "h_mongo.h"
#include "helpers/ps_helper.h"
#include "h_regex.h"
#include "ps_gmp_min.h"

#include "ps_caminho.h"

/* ── objetos gerenciados pelo GC ────────────────────────────────────────── */
/* Tupla compartilha o layout de PSList (só muda a etiqueta): a
 * diferença é semântica — imutável e impressa com parênteses. */
typedef enum {
    OBJ_STRING, OBJ_LIST, OBJ_TUPLE, OBJ_DICT,
    OBJ_CLASS,     /* a Entity em si — chamável para instanciar */
    OBJ_INSTANCE,  /* objeto criado por ela */
    OBJ_BOUND,     /* método já ligado a uma instância (`o.m`) */
    OBJ_METODO_NAT,/* método nativo ligado a um valor (`"ab".upper`) */
    OBJ_MODULO,    /* namespace nativo (`import json`) */
    OBJ_NATIVA,    /* função nativa solta — `json.parse` guardado em variável */
    OBJ_MODEL,     /* `model U { ... }` — esquema que valida dict por `==` */
    OBJ_ENUM,      /* `enum Cor { ... }` — namespace de constantes (Cor.RED) */
    OBJ_GERADOR,   /* funct com`yield` — frame suspenso, retomável */
    OBJ_ARQUIVO,   /* handle de `open()` — fechado pelo `using` */
    OBJ_MODULO_PS, /* `.pr` importado — namespace sobre as globais dele */
    OBJ_BYTES,     /* sequência de bytes crus — `"x".encode()` */
    OBJ_SQLCONN,   /* conexão sqlite3 aberta */
    OBJ_SQLCUR,    /* cursor sqlite3 — carrega o resultset pendente */
    OBJ_MAILSRV,   /* mail.MailServer — conexão SMTP */
    OBJ_MAILMSG,   /* mail.MailMessage — construtor MIME */
    OBJ_MAILRD,    /* mail.MailReader — conexão IMAP */
    OBJ_RESPONSE,  /* request.Response — status + headers + corpo */
    OBJ_QRFILE,    /* qrcode.gen em memória (QRPoolFile) */
    OBJ_DBCONN,    /* psodbc DbConnection */
    OBJ_DBCUR,     /* psodbc DbCursor */
    OBJ_MONGOCONN, /* psodbc MongoConnection */
    OBJ_MONGOCOL,  /* psodbc MongoCollection */
    OBJ_POOLFILE,  /* arquivo binário já carregado (`os.loadFile`) */
    OBJ_JINKER,    /* jinker.Jinker — o app HTTP */
    OBJ_JCORS,     /* jinker.cors — config global (singleton) */
    OBJ_JREG,      /* registrar descartável de @app.route/.middleware */
    OBJ_JRESP,     /* JinkerResponse */
    OBJ_JREQ,      /* a requisição corrente (interno — o proxy lê daqui) */
    OBJ_JPROXY,    /* `request` — proxy da requisição corrente (singleton) */
    OBJ_JUPLOAD,   /* PoolFileUpload — arquivo de multipart em memória */
    OBJ_WSCONN,    /* request.ws_connect — cliente WebSocket */
    OBJ_QRBUILD,   /* qrcode.QRCode — builder com add_data/make/make_image */
    OBJ_QRIMAGE,   /* retorno do make/make_image — save/resize/to_file */
    OBJ_BIGINT,    /* inteiro de precisão arbitrária (GMP mpz) — promovido no overflow */
    OBJ_FUTURO,    /* `async funct` — resultado pendente de uma fibra */
    OBJ_SOCKET,    /* lib sockets — socket cru (TCP/UDP/UNIX) */
    OBJ_PROCESSO,  /* os.run(..., capture="live") — o processo filho VIVO */
    OBJ_REGEX,     /* regex.compile() — padrao ja compilado (re.Pattern) */
    OBJ_CELULA,    /* caixa de uma variável capturada por funct aninhada */
    OBJ_CLOSURE,   /* funct aninhada + as células que ela capturou */
    OBJ__COUNT     /* sentinela: nº de tipos — tamanho da tabela de GC */
} ObjType;


/* Declarado cedo: o Frame e o gerador guardam um ponteiro pra closure, e os
 * dois nascem antes da definição completa (lá embaixo, junto do GC). */
typedef struct PSClosure_ PSClosure;

typedef struct Obj {
    ObjType      type;
    unsigned char marked;
    struct Obj  *next;      /* lista ligada de tudo que foi alocado */
} Obj;

/* ── o modelo de valores ────────────────────────────────────────────────── */
typedef enum {
    V_NULL = 0,
    V_BOOL,
    V_INT,     /* int64_t nativo — sem alocação */
    V_FLOAT,   /* double nativo  — sem alocação */
    V_FUNC,    /* índice de protótipo */
    V_NATIVE,  /* builtin implementado em C (post, len, ...) */
    V_UNSET,   /* slot local nunca escrito — distingue "sem valor" de Null */
    V_TIPO,    /* referência de tipo (`str`, `int`…) — imediato, sem alocar */
    V_OBJ      /* objeto próprio, sob o GC: string, list, dict */
} VType;

typedef struct Value_ Value;
typedef struct VM_ VM;
typedef int (*FnNativa)(VM *vm, Value *args, int n, Value *out);

struct Value_ {
    VType t;
    union {
        int64_t   i;
        double    d;
        int       b;
        int       proto;
        int       nativa;   /* índice na tabela de builtins */
        Obj      *obj;
    } as;
};

/* ── estruturas de dados nativas ────────────────────────────────────────── */
typedef struct {
    Obj      obj;
    int32_t  len;
    uint32_t hash;          /* 0 = ainda não calculado; peça por `str_hash` */
    /* A string é imutável, então o que se conta uma vez vale pra sempre:
     * `ncp1` = caracteres (codepoints) + 1, 0 = ainda não contado (peça por
     * `str_ncp`); `cache_cp`/`cache_byte` = a última posição
     * caractere→byte resolvida (`str_byte_de`), pra `s[i]` em laço andar a
     * partir dela. Antes cada `s[i]` contava a string inteira e depois
     * andava do zero: 20 mil `x[i]` numa str de 1 M caracteres não terminavam. */
    uint32_t ncp1;
    int32_t  cache_cp, cache_byte;
    char     chars[];       /* membro flexível: string vive junto do cabeçalho,
                             * numa alocação só em vez de duas */
} PSString;

typedef struct {
    Obj      obj;
    int32_t  len;
    int32_t  cap;
    Value   *itens;
} PSList;

/* Entrada do array DENSO do dict, em ordem de inserção.
 * `estado`: 1 ocupado, 0 removido (buraco que só some no rehash). */
typedef struct {
    Value        chave;
    Value        valor;
    unsigned char estado;
} Entrada;

/* Entity: nome, cadeia de pais e tabela de métodos.
 * A busca de método sobe pelos pais da esquerda pra direita (MRO simples),
 * igual `find_method` do interpretador. */
typedef struct PSClass_ {
    Obj      obj;
    char    *nome;
    struct PSClass_ **pais;
    int32_t  npais;
    char   **met_nomes;
    int32_t *met_protos;
    int32_t  nmetodos;
    /* Os membros que a classe DECLARA, com as marcas private e static: a
     * tabela é do descritor (`VM.classes[def]`, que vive até o fim da VM) e
     * aqui é só emprestada — a classe declarada dentro de funct nasce a cada
     * chamada e não copia nada. */
    const PSMembroDecl *membros;
    int32_t  nmembros;
    int32_t  def;          /* o descritor (índice em `VM.classes`): o "de dentro" do private */
    /* Alguma classe da hierarquia (esta ou um ancestral) declara um private?
     * Sem nenhum, o acesso a membro não confere nada. */
    int32_t  tem_priv;
    /* ...e um campo `static`? Sem nenhum, a escrita `obj.x = v` não procura
     * dono de static: vai direto no objeto. */
    int32_t  tem_estatico;
    /* Os campos com valor padrão desta classe: o proto que os grava no
     * objeto (funct, ou closure na classe declarada dentro de funct); Null =
     * a classe não tem. `tem_campos_padrao`: esta ou um ancestral tem — a
     * instanciação roda os da cadeia antes do `__init__`. */
    Value    campos_val;
    int32_t  tem_campos_padrao;
    int32_t  classe_privada;   /* `private class` — não exportada no import */
    /* Campos `static`: pertencem à CLASSE, não à instância. Avaliados uma vez,
     * na declaração; lidos como `Classe.x`, e por nome solto dentro do corpo
     * da classe e dos métodos dela. V_NULL enquanto a classe não tem nenhum —
     * é um dict pra não inventar uma segunda tabela nome→valor. */
    Value    estaticos;
    /* A tabela de métodos nome → VALOR (paralela a `met_nomes`): nasce com a
     * funct declarada de cada método e recebe o que um DECORADOR devolveu
     * (`@log funct m(self)` com `log` devolvendo um wrapper). É o valor que o
     * acesso `inst.m` liga ao receptor. O proto declarado fica em `met_protos`:
     * é ele que diz se o método é `static` e que o `private` reconhece como
     * "de dentro". */
    Value   *met_valores;
    /* A instância que os REGISTRADORES dos métodos desta classe recebem
     * (`@app.post(...) funct h(self)` registra `h` ligado a ela). Uma por
     * classe, criada na primeira vez que um registrador precisa. */
    Value    inst_decor;
    /* Campos com tipo escrito (`nome: str`, `private str nome = x`), nome e
     * tipo em paralelo: o OP_SET_MEMBER confere TODA escrita neles — pelo
     * `__init__` gerado, por `self.nome = v` e por `obj.nome = v` de fora,
     * inclusive quando o compilador não sabe de que classe é o `obj`. */
    char   **tip_nomes;
    char   **tip_tipos;
    int32_t  ntip;
} PSClass;

typedef struct {
    Obj      obj;
    PSClass *classe;
    struct PSDict_ *campos;   /* os `self.x` */
} PSInstance;

/* Método ligado: o receptor e o VALOR do método, lido da tabela da classe no
 * acesso `inst.m`. Chamar põe o receptor no slot zero do chamado — o `self`
 * da funct declarada, ou o 1º argumento do que um decorador pôs no lugar. */
typedef struct {
    Obj      obj;
    Value    instancia;
    Value    metodo;
} PSBound;
/* lib `sockets`: o objeto socket cru (TCP/UDP/UNIX). Métodos
 * bind/listen/accept/connect/send/recv/..., endereço = tup
 * (host, porta), recv devolve bytes. I/O bloqueante cede via fib_offload. */
typedef struct {
    Obj    obj;
    int    fd;         /* -1 = fechado ou detach() */
    int    familia, tipo, proto;
    double timeout;    /* segundos; < 0 = bloqueante (Null, default) */
} PSSocket;
/* `os.run(args, capture="live")`: o processo filho VIVO. Escreve no stdin
 * dele, lê a saída ENQUANTO ele roda, espera o código e mata.
 *
 * Com `pty=True` o filho roda num terminal de verdade: `fd_out` é o mestre do
 * pty (leitura E escrita), `fd_err` é -1 — terminal tem um canal só, então o
 * stderr do filho chega junto com o stdout, como no terminal do usuário. */
typedef struct {
    Obj    obj;
    int    pid;
    int    fd_in, fd_out, fd_err;   /* -1 = fechado */
    int    eh_pty;
    int    terminou;                /* 1 depois que o waitpid recolheu */
    int    codigo;                  /* código de saída, ou -sinal */
    /* O que já veio do filho e ainda não foi entregue. `readline` precisa
     * guardar o resto da leitura, e um caractere UTF-8 cortado no meio de duas
     * leituras fica aqui até completar — sair pela metade viraria lixo. */
    char  *buf;    int nbuf, capbuf;
    char  *buferr; int nbuferr, capbuferr;
#if defined(PS_SO_WINDOWS)
    /* o handle do processo (e do pseudoconsole): no Windows é por ele que se
     * espera e mata, não pelo pid. Com pty, `fd_in` e `fd_out` são dois canos
     * (a entrada e a saída do console), não o mestre único do Linux. */
    PsWProc w;
#endif
} PSProcesso;
/* Confere, sem esperar, se o filho acabou (definida junto do `wait()`, mais
 * abaixo): o `returncode` e o `str()` do objeto leem por ela.
 * PS_VM_CORPO: só o dono (jinga_vm.c) declara/define. O vm_debug.c inclui
 * este header só pelos tipos, e um `static` que ele nunca define vira
 * `-Wunused-function`. */
#if defined(PS_VM_CORPO)
static void proc_confere(PSProcesso *p);
#endif
/* `regex.compile(padrao)`: o padrao COMPILADO uma vez e reusado — o mesmo
 * PSRegex que as funcoes do modulo compilam e jogam fora a cada chamada. */
typedef struct {
    Obj      obj;
    PSRegex *rx;
    char    *pat;      /* o texto do padrao (campo `.pattern`) */
    int32_t  npat;
} PSRegexObj;

/* `"ab".upper` — método nativo já preso ao valor de origem.
 *
 * Existe como objeto (em vez de o GET_MEMBER chamar direto) porque
 * `f = texto.upper` é código válido: o método tem que poder circular como
 * valor antes de ser chamado, igual a um método de Entity. */
typedef struct {
    Obj      obj;
    Value    alvo;
    int16_t  tabela;   /* T_MET_* — qual tabela de métodos */
    int16_t  idx;      /* posição dentro dela */
} PSMetodoNat;

enum { T_MET_STR = 0, T_MET_LIST, T_MET_DICT, T_MET_ARQ,
       T_MET_BYTES, T_MET_PFILE, T_MET_SQLCONN, T_MET_SQLCUR,
       T_MET_MAILSRV, T_MET_MAILMSG, T_MET_MAILRD, T_MET_RESP, T_MET_QRFILE,
       T_MET_DBCONN, T_MET_DBCUR, T_MET_MONGOCONN, T_MET_MONGOCOL,
       T_MET_JINKER, T_MET_JCORS, T_MET_JREG, T_MET_JRESP, T_MET_JPROXY,
       T_MET_JUPLOAD, T_MET_WSCONN,
       T_MET_QRBUILD, T_MET_QRIMAGE,
       T_MET_SOCKET, T_MET_PROCESSO, T_MET_REGEX, T_MET_TUPLA };

/* Módulo nativo: um nome e uma tabela de membros. Não tem estado, então o
 * objeto guarda só o índice do descritor — dois `import json` no mesmo
 * programa apontam pro mesmo lugar. */
typedef struct {
    Obj      obj;
    int32_t  idx;      /* posição em MODULOS */
} PSModulo;

/* Campo de um `model`: nome, tipo (TIPO_*; -1 = outro model, `tipo_model`),
 * limite de comprimento e os parâmetros que validam o DADO — o `regex` já
 * COMPILADO (uma vez, quando o descritor entra na VM; cada requisição só
 * casa), `in`/`not_in` (literais), `min`/`max`, `optional`, `of` (o tipo de
 * cada item de uma list; -2 = model, `of_model`). */
typedef struct {
    char   *nome;
    int32_t tipo;
    char   *tipo_model;
    int32_t length;    /* -1 = sem limite */
    char   *regex;
    PSRegex *rx;
    PSModelLit *in;      int32_t n_in;
    PSModelLit *not_in;  int32_t n_not_in;
    int     tem_min, tem_max;
    double  min, max;
    int     optional;
    int32_t of_tipo;
    char   *of_model;
} PSModelCampo;

typedef struct {
    Obj           obj;
    char         *nome;
    PSModelCampo *campos;
    int32_t       ncampos;
    void         *dono;      /* a VM que tem a tabela de models (pro aninhado, por nome) */
} PSModel;

/* `enum Cor { RED, GREEN }` — namespace de constantes. `nome` e `nomes`
 * apontam pros descritores do VM (vivem até o fim); `valores` é por-instância
 * (malloc), computado no MAKE_ENUM e liberado no free. GC marca cada valor. */
typedef struct {
    Obj      obj;
    char    *nome;      /* aponta pro descritor (vm->enum_nomes[i]) */
    int32_t  n;
    char   **nomes;     /* aponta pro descritor (vm->enum_membro_nomes[i]) */
    Value   *valores;   /* por-instância */
} PSEnum;

/* Gerador: um frame CONGELADO.
 *
 * Guarda cópia própria dos locais e da pilha de valores em vez de apontar
 * pros pools da VM — entre dois `next` o interpretador roda qualquer outra
 * coisa, e os pools já teriam sido reusados. Retomar é copiar de volta,
 * rodar até o próximo `yield`, e copiar de novo pra cá.
 *
 * A cópia custa O(nlocais + profundidade), o que é barato perto de manter um
 * pool por gerador vivo. */
typedef enum { GER_NOVO = 0, GER_SUSPENSO, GER_FIM } EstadoGer;

typedef struct {
    Obj       obj;
    int32_t   proto;
    int32_t   ip;          /* onde retomar */
    Value    *locais;
    int32_t   nlocais;
    Value    *pilha;
    int32_t   npilha;
    EstadoGer estado;
    int       rodando;     /* pega `for each x in g` reentrando no mesmo g */
    /* `try` aberto no momento do yield. Guardado com sp/locals_top/fp
     * RELATIVOS à base do frame: a retomada quase sempre acontece em outra
     * posição dos pools, e valor absoluto apontaria pro lugar errado. */
    struct Handler_ *handlers;
    int       nh;
    int       cap_handlers;
    /* Closure da funct geradora, quando ela captura variável de fora — sem
     * isto o `yield` dentro de funct aninhada perderia as células. */
    PSClosure *cl;
    /* 1 = criado no cabeçalho de um `for each` que é dono dele (ITER_DONO):
     * o laço o fecha quando sai antes do fim (break, return, erro). */
    int       dono;
    /* posição em `vm->ger_abertos` (o suspenso com `try`/`using` aberto, que
     * o fim do programa fecha), ou -1 */
    int32_t   idx_aberto;
} PSGerador;

/* Módulo carregado de um `.pr`.
 *
 * Não copia valor nenhum: guarda a FAIXA de globais que o módulo ocupa dentro
 * do array da VM, mais os nomes na mesma ordem. `mod.nome` é uma busca no
 * vetor de nomes e um índice somado — e uma funct definida no módulo
 * continua vendo as globais dele porque nunca saiu de lá. */
typedef struct {
    Obj      obj;
    char    *nome;
    char    *caminho;    /* arquivo de origem — citado no ImportError
                          * de `from mod import x` */
    int32_t  base;       /* primeira global do módulo em vm->globals */
    int32_t  n;
    char   **nomes;      /* nome de cada global, na ordem */
    unsigned char *priv; /* 1 = `private` no modulo: nao sai por import (paralelo a nomes) */
    int32_t *priv_linha; /* onde o `private` foi declarado (paralelo a nomes; 0 = nao sabe) */
    int32_t *priv_col;
    unsigned char *exporta; /* 1 = o arquivo liga o nome (PSPrograma.exportados), paralelo a nomes */
} PSModuloPS;

/* Inteiro de precisão arbitrária (GMP). Só existe quando um int64 estoura;
 * resultado que volta a caber em int64 é rebaixado pra V_INT. */
typedef struct { Obj obj; mpz_t v; } PSBigInt;
#define EH_BIGINT(x)   ((x).t == V_OBJ && (x).as.obj->type == OBJ_BIGINT)
#define COMO_BIGINT(x) ((PSBigInt *)(x).as.obj)

/* Arquivo binário já lido pra memória. Diferente do `PSArquivo`, que é um
 * handle aberto: aqui o conteúdo inteiro já está carregado, e o objeto expõe
 * mover/copiar/apagar em cima do caminho. */
typedef struct {
    Obj    obj;
    char  *caminho;
    char  *nome;
    char  *ext;
    Value  conteudo;      /* OBJ_BYTES */
    int64_t tamanho;
    /* O cursor do `read`/`readline` e a marca do `close` (motor-43): o
     * `PoolFile` é UM tipo só, e o carregado em memória também lê e escreve. */
    int64_t pos;
    int     fechado;
} PSPoolFile;

/* Conexão sqlite3. O `fechado` existe pela mesma razão do PSArquivo: close()
 * duas vezes (usuário e `using`) não pode fechar o mesmo handle de novo. */
typedef struct {
    Obj      obj;
    sqlite3 *db;
    int      fechado;
} PSSqlConn;

/* Cursor sqlite3. O `stmt` é o resultset pendente de um SELECT — os fetch*
 * andam nele. DML executa inteiro no próprio execute() e deixa stmt NULL. */
typedef struct {
    Obj           obj;
    Value         conn;       /* OBJ_SQLCONN — marcado pelo GC */
    sqlite3_stmt *stmt;
    int64_t       rowcount;
    int64_t       lastrowid;
} PSSqlCur;

/* mail.MailServer — a conexão SMTP viva mais o usuário logado (pro From
 * padrão do send). O `PSMailConn` é opaco (ps_mail.h). */
typedef struct {
    Obj         obj;
    PSMailConn *conn;
    char       *user;
} PSMailSrv;

/* mail.MailReader — conexão IMAP. `teve_select` decide se o close manda
 * CLOSE antes do LOGOUT. */
typedef struct {
    Obj         obj;
    PSMailConn *conn;
    int         teve_select;
} PSMailMsg_reader;

/* mail.MailMessage — acumula headers (From/To/Subject, na ordem que o usuário
 * definiu) e partes (corpo e anexos). O MIME só é montado no send/as_string,
 * então a ordem de construção é preservada. */
typedef struct {
    char *nome, *valor;
} MailCab;
typedef struct {
    int    anexo;        /* 0 = corpo, 1 = anexo */
    char  *ct;           /* corpo: "text/plain"/"text/html"; anexo: filename */
    char  *dados;
    size_t ndados;
} MailParte;
typedef struct {
    Obj        obj;
    MailCab   *cabs;
    int        ncabs, cap_cabs;
    MailParte *partes;
    int        npartes, cap_partes;
} PSMailMsg;

/* request.Response — o resultado de get/post/etc. Guarda tudo como Value
 * pra o GC varrer: `headers` é dict, `url` é string, `corpo` é bytes.
 *
 * O CORPO NÃO É BUFFERIZADO PELO MOTOR. Ele desce da rede direto pro
 * `arquivo` abaixo, pedaço a pedaço, e `corpo` nasce UNSET. Só vira bytes na
 * memória se o programa PEDIR (`.content`, `.text`, `.json()`…), e aí a
 * escolha é de quem chamou, não do motor.
 *
 * Antes o corpo era acumulado inteiro e depois COPIADO pra uma string da
 * linguagem: baixar 237 MB custava 480 MB de RSS, porque existia duas vezes, e
 * arquivo maior que a memória não baixava de jeito nenhum. `.size` e `.save()`
 * hoje nem tocam na memória — leem o tamanho e movem o arquivo.
 *
 * SEM `save=` NÃO EXISTE CAMINHO. O corpo mora num arquivo ANÔNIMO do próprio
 * processo (`tmpfile()`), sem nome em pasta nenhuma: não há o que aparecer num
 * `os.ls`, nem o que sobrar se o processo morrer por sinal. `arquivo` só é
 * preenchido quando o programa pediu para guardar (`save=`, `.save()`). */
typedef struct {
    Obj    obj;
    long   status;
    Value  headers;   /* OBJ_DICT */
    Value  url;       /* OBJ_STRING */
    Value  corpo;     /* OBJ_BYTES — UNSET enquanto ninguém pediu */
    char  *arquivo;   /* NOME do corpo em disco — só o do `save=` (malloc);
                       * NULL = o corpo está no arquivo anônimo, ou não há */
    FILE  *anon;      /* o `tmpfile()` do motor (NULL = sem corpo anônimo) */
    int    temporario;/* 1 = arquivo do motor (`.save()`) que sai ao coletar */
    size_t nbytes;    /* tamanho do corpo, sem precisar lê-lo */
    /* Quem criou o arquivo. O jinker faz `fork()` e o filho herda o heap: sem
     * isto, um Response do pai seria finalizado no filho e o `unlink` apagaria
     * o arquivo do pai. Só o processo dono apaga. */
    pid_t  dono;
} PSResponse;

/* psodbc: conexão e cursor unificados (sqlite/postgres/mysql/mssql). O cursor
 * bufferiza o result de um SELECT e os fetch* leem dele com `pos`. */
/* `ocupada`: uma consulta por conexão por vez. O handle do driver (`conn`)
 * não aguenta duas consultas simultâneas, e o `PSDbRes` do cursor era
 * entregue a uma thread enquanto outra fibra podia liberá-lo com um segundo
 * `execute()` — free em cima de memória que a thread ainda enchia. A segunda
 * fibra agora ESPERA a primeira devolver a conexão (ver `met_dbcur_execute`). */
typedef struct { Obj obj; PSDbConn *conn; int fechado; int drv; int em_transacao; int ocupada; } PSDbConexao;
/* `fechado`: depois de `close()` o cursor não volta a servir. Sem essa marca,
 * `cur.close()` liberava o resultado e um `execute()` seguinte simplesmente
 * preparava outro e funcionava — o `close()` não fechava nada. Cursor fechado
 * tem que dar erro ("Cannot operate on a closed cursor"). */
typedef struct { Obj obj; Value conexao; PSDbRes res; int pos; int drv; int fechado; } PSDbCursor;
typedef struct { Obj obj; PSMongo *m; int fechado; } PSMongoConn;
typedef struct { Obj obj; Value conexao; char *nome; } PSMongoCol;

/* qrcode.gen sem save= — o PNG em memória. `nome`/`ext` viram os campos, e
 * `conteudo` (OBJ_BYTES) é o PNG. */
typedef struct {
    Obj    obj;
    char  *nome, *ext;
    Value  conteudo;   /* OBJ_BYTES (PNG) */
    int64_t tamanho;
} PSQRFile;

/* ── jinker — servidor HTTP ─────────────────────────────────────────────── */
/* Os campos Value (handlers, dicts) são marcados pelo GC via o objeto dono —
 * regra da casa: nada de Value vivo só em variável C durante o loop. */

typedef struct {
    char  *path;
    char **metodos; int nmetodos;   /* já em maiúsculas */
    char **auth;    int nauth;      /* origens permitidas; 0 = sem restrição */
    Value  handler;                 /* a funct crua */
    Value  middleware;              /* V_NULL quando não há */
    Value  model;                   /* valida o corpo antes do handler; V_NULL = não valida */
} JkRota;

/* watchers do epoll: o data.ptr de cada fd registrado aponta pra algo cujo
 * PRIMEIRO campo é `int tipo`, pra dispatch. O do HTTP (HttpConn) fica junto
 * do loop. g_jk_epfd é o epoll do worker. */
enum { EPW_HTTP = 1, EPW_LHTTP, EPW_FIBWAIT,
       /* conexão que morreu no MEIO da volta: o objeto ainda existe, mas
        * ninguém mais o atende. Ver `ep_morre` abaixo. Por último, pra não
        * mexer no valor numérico de nenhum outro. */
       EPW_MORTO,
       /* a I/O que o PROGRAMA PRINCIPAL mandou pro pool terminou (ver
        * `sched_roda`): ele esperava por ela dirigindo as tarefas */
       EPW_PRINCIPAL };
extern int ps_vm_jk_epfd;
typedef struct { int tipo; struct Fiber *f; } EpFibW;   /* fibra esperando um fd (offload) */


/* PoolIp — rate limit por IP (janela 60 s) e ban em dias */
typedef struct { char ip[64]; double *ts; int n, cap; } JkIpHit;
typedef struct { char ip[64]; double ate; } JkIpBan;

typedef struct {
    Obj    obj;
    char  *nome;
    JkRota *rotas; int nrotas, cap_rotas;
    Value  mw_handler;              /* @app.middleware(): o handler guardado. A
                                     * rota com `middleware=app.middleware` resolve
                                     * pra ele (jk_chama_handler roda e a resposta
                                     * dele barra a requisição); é raiz de GC. */
    /* `cors(app, ...)`: a config de métodos/origens DESTE servidor (PSJCors);
     * Null = nunca configurado = sem restrição. Raiz de GC. */
    Value  cors;
    int    debug;
    char  *static_folder, *static_url;
    char  *route_prefix;    /* prefixo de TODAS as rotas: "/api" ou NULL */
    /* oauth */
    int    poolip_on; int64_t ip_rate, ip_bloq;   /* int64: o `long` do Windows tem 32 bits */
    int    usa_tls; char *cert; char *key;   /* key= separado (Let's Encrypt: privkey.pem) */
    char  *servidor;        /* `servidor=` da pré-requisição: o Server das respostas (NULL = não sai) */
    /* runtime */
    JkIpHit *hits; int nhits, cap_hits;
    JkIpBan *bans; int nbans, cap_bans;
} PSJinker;

/* cors — config global; uma instância por VM (vm->jk_cors) */
typedef struct {
    Obj    obj;
    char **metodos; int nmetodos;
    char **origens; int norigens;
    int    local;    /* 1 = origem local passa por fora da lista e pedido sem
                      * Origin passa (padrão); 0 = `cors(app, ..., local=False)`,
                      * modo estrito: SÓ a lista vale */
} PSJCors;

/* registrar descartável do decorador */
enum { JREG_ROUTE = 0, JREG_MIDDLEWARE };
typedef struct {
    Obj    obj;
    Value  app;
    int    kind;
    char  *path;
    char **metodos; int nmetodos;
    char **auth;    int nauth;
    Value  middleware;
    /* `@app.route("/x", model=Usuario)` — o corpo é validado ANTES do handler
     * e, torto, vira 422 dizendo o campo. A linguagem já tem `model` com
     * validação no `==`; isto só liga o que existe na porta de entrada. */
    Value  model;
} PSJReg;

typedef struct {
    Obj    obj;
    int    status;
    Value  corpo;       /* OBJ_STRING ou OBJ_BYTES (render binário) */
    char   ctype[128];
    Value  headers;     /* dict extra ou V_NULL */
    /* `Set-Cookie` é o único cabeçalho que se REPETE numa resposta: um por
     * cookie. Num dict ele não cabe — a segunda chamada sobrescreveria a
     * primeira e o segundo cookie sumiria calado. Por isso lista. */
    Value  cookies;     /* lista de linhas "nome=valor; ..." ou V_NULL */
} PSJResp;

/* a requisição corrente — interna; o proxy (`request`) lê daqui */
typedef struct {
    Obj    obj;
    char   metodo[16];  /* "GET"... */
    char  *path;
    Value  headers;     /* dict */
    Value  corpo;       /* OBJ_BYTES */
    Value  query;       /* dict str -> str|lista */
    Value  params;      /* dict dos path params */
} PSJReq;

typedef struct { Obj obj; } PSJProxy;

typedef struct {
    Obj    obj;
    char  *nome, *ctype, *ext;
    Value  dados;       /* OBJ_BYTES */
} PSJUpload;

/* request.ws_connect — cliente WebSocket. Sem thread: o `on_message` é
 * drenado nas operações da conexão (send/close), não em background. */
typedef struct PSWsConn_ {
    Obj    obj;
    PhJkConn *conn;          /* NULL = desconectado */
    char  *url;
    Value  on_msg;           /* callback ou V_NULL */
} PSWsConn;

/* qrcode.QRCode — o builder. Acumula add_data; a matriz e o
 * PNG são gerados na hora do make_image/save (o wrapper delega pra lib no
 * mesmo ponto). `version` é aceito e ignorado: fit=True re-seleciona. */
typedef struct {
    Obj   obj;
    char *dados; int ndados;
    char  nivel;
    int   box, border;
} PSQRBuild;

/* QRImage — parâmetros pra (re)gerar o PNG; resize só troca tw/th. */
typedef struct {
    Obj   obj;
    char *dados; int ndados;
    char  nivel;
    int   box, border;
    char *cor, *fundo, *nome;
    int   tw, th;          /* 0 = tamanho natural */
} PSQRImage;

/* Handle de arquivo. `fechado` em vez de zerar o FILE*: `f.close()` chamado
 * duas vezes (usuário e `using`) não pode fechar o mesmo descritor de novo. */
typedef struct {
    Obj   obj;
    FILE *f;
    int   fechado;
    int   binario;
    /* o nome inteiro, até o limite do sistema: com 512, o `open()` de um
     * caminho maior guardava só o começo, e `delete`/`size`/`path` agiam
     * noutro arquivo */
    char  caminho[PS_CAMINHO_MAX];
} PSArquivo;

/* Função nativa como VALOR (`f = json.parse`). Os builtins de topo cabem num
 * índice porque a tabela é fixa; membro de módulo não, por isso o ponteiro. */
typedef struct {
    Obj         obj;
    const char *nome;
    int (*fn)(VM *, Value *, int, Value *);
    const char *params;   /* nomes dos parâmetros, pra chamada nomeada */
} PSNativa;

/* Dict COMPACTO: um array denso em ordem de inserção
 * mais uma tabela de índices que resolve o hash.
 *
 * A tabela hash pura (que estava aqui antes) guarda as entradas na ordem do
 * hash, e a linguagem perde a ordem de inserção — `post({"b":1,"a":2})` saía
 * com as chaves trocadas em relação ao interpretador. Ordem de inserção não é
 * detalhe estético: é o que faz a saída de um `.pr` ser reproduzível.
 *
 * `indices[slot]` guarda a POSIÇÃO no array denso, ou VAZIO/LAPIDE. */
#define DICT_VAZIO  (-1)
#define DICT_LAPIDE (-2)

typedef struct PSDict_ {
    Obj      obj;
    int32_t  count;      /* entradas vivas */
    int32_t  usados;     /* posições ocupadas no denso (vivas + removidas) */
    int32_t  cap;        /* capacidade do array denso */
    int32_t  icap;       /* tamanho da tabela de índices (potência de 2) */
    int32_t *indices;
    Entrada *entradas;
} PSDict;

#define MK_NULL()    ((Value){ .t = V_NULL,   .as.i = 0 })
#define MK_BOOL(x)   ((Value){ .t = V_BOOL,   .as.b = (x) })
#define MK_INT(x)    ((Value){ .t = V_INT,    .as.i = (x) })
#define MK_FLOAT(x)  ((Value){ .t = V_FLOAT,  .as.d = (x) })
#define MK_FUNC(x)   ((Value){ .t = V_FUNC,   .as.proto = (x) })
#define MK_NATIVE(x) ((Value){ .t = V_NATIVE, .as.nativa = (x) })
#define MK_UNSET()   ((Value){ .t = V_UNSET,  .as.i = 0 })
#define MK_TIPO(x)   ((Value){ .t = V_TIPO,   .as.i = (x) })

/* ── OS TIPOS NOMEÁVEIS, num lugar só ────────────────────────────────────────
 *
 * A ordem é o valor gravado no bytecode, então mexer nela invalida bytecode já
 * gerado — só acrescentar no fim.
 *
 * POR QUE ISTO É UMA TABELA E NÃO CINCO SWITCHES. O mesmo conhecimento estava
 * escrito em cinco lugares: este enum, o array de nomes (casado por POSIÇÃO),
 * o `model_nome_tipo` (que repetia os nomes num switch), o `valor_eh_tipo` (a
 * pertinência) e o switch de campo de model. Acrescentar um tipo exigia
 * lembrar dos cinco, e esquecer um não dava erro de compilação — dava
 * comportamento incoerente em runtime. Foi exatamente o que aconteceu com o
 * bignum: `type(x)` respondia `"int"` e `int x = <bignum>` recusava o MESMO
 * valor, porque quem nomeia e quem testa eram dois códigos diferentes.
 *
 * Agora cada tipo é UMA LINHA: código, nome e o teste de pertinência. Quem
 * precisa do nome chama `tipo_nome()`, quem precisa do teste chama
 * `valor_eh_tipo()`, e os dois leem daqui. */
/* O enum sai da tabela única `ps_tipos.def`: a ordem ali é o código gravado no
 * bytecode. `long` é inteiro de QUALQUER tamanho (`int` promete 64 bits e por
 * isso recusa bignum); `byte` é o tipo do valor de `b"..."` — o MÓDULO segue
 * chamando `bytes`. */
enum {
#define PS_TIPO(suf, nome, aceita, decl, expr, count, model) TIPO_##suf,
#define PS_APELIDO(grafia, suf)
#include "ps_tipos.def"
#undef PS_TIPO
#undef PS_APELIDO
    TIPO__N
};
/* As exceções também são valores `V_TIPO`, com o índice DESLOCADO: `ValueError`
 * é `MK_TIPO(TIPO_EXC_BASE + k)`, k = posição em `EXCECOES[]`. Reaproveita
 * impressão, `==`, hash e `type()` dos tipos; `tipo_nome` resolve o nome e
 * `tipo_eh_excecao` separa os dois mundos onde importa (`is`, `raise`,
 * chamada). Nunca colide com `TIPOS[]`, que tem uma dúzia de entradas. */
#define TIPO_EXC_BASE 1000
/* Fase 5: a tabela das exceções e o teste de pertinência moram em
 * vm/vm_excecoes.c; o tipo e o array atravessam a fronteira. */
typedef struct { const char *nome; const char *pai; } ExcLinha;
extern const ExcLinha EXCECOES[33];
#define N_EXCECOES ((int64_t)(sizeof(EXCECOES) / sizeof(EXCECOES[0])))
#if defined(PS_VM_CORPO)

/* O nome de um tipo pelo código, e o teste de pertinência. A tabela que
 * responde os dois fica mais abaixo, junto — aqui só as declarações, porque a
 * impressão de valor, as mensagens de erro e o campo de model precisam delas
 * antes. */
static const char *tipo_nome(int64_t t);
static int valor_eh_tipo(const Value *v, int64_t tipo);
static int model_campo_aceita(int32_t tipo, const Value *v);
#endif /* PS_VM_CORPO */
#define MK_OBJ(x)    ((Value){ .t = V_OBJ,    .as.obj = (Obj*)(x) })

#define EH_STRING(v) ((v).t == V_OBJ && (v).as.obj->type == OBJ_STRING)
#define EH_LIST(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_LIST)
#define EH_TUPLA(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_TUPLE)
#define EH_SEQ(v)    (EH_LIST(v) || EH_TUPLA(v))
#define EH_DICT(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_DICT)
#define EH_CLASS(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_CLASS)
#define EH_INST(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_INSTANCE)
#define EH_BOUND(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_BOUND)
#define EH_CLOSURE(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_CLOSURE)
#define COMO_CLOSURE(v) ((PSClosure*)(v).as.obj)
#define EH_CELULA(v) ((v).t == V_OBJ && (v).as.obj->type == OBJ_CELULA)
#define COMO_CELULA(v) ((PSCelula*)(v).as.obj)
/* "isto é uma funct da linguagem?" — V_FUNC (sem captura) ou closure. */
#define EH_FUNCT(v) ((v).t == V_FUNC || EH_CLOSURE(v))
#define PROTO_DE(v)  ((v).t == V_FUNC ? (v).as.proto : COMO_CLOSURE(v)->proto)
#define COMO_CLASS(v)  ((PSClass*)(v).as.obj)
#define COMO_INST(v)   ((PSInstance*)(v).as.obj)
#define COMO_BOUND(v)  ((PSBound*)(v).as.obj)
#define EH_METNAT(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_METODO_NAT)
#define EH_MODULO(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_MODULO)
#define EH_NATIVA(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_NATIVA)
#define COMO_MODULO(v) ((PSModulo*)(v).as.obj)
#define COMO_NATIVA(v) ((PSNativa*)(v).as.obj)
#define EH_MODEL(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_MODEL)
#define EH_ENUM(v)     ((v).t == V_OBJ && (v).as.obj->type == OBJ_ENUM)
#define COMO_MODEL(v)  ((PSModel*)(v).as.obj)
#define EH_GERADOR(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_GERADOR)
#define COMO_GER(v)    ((PSGerador*)(v).as.obj)
#define EH_FUTURO(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_FUTURO)
#define COMO_FUTURO(v) ((PSFuturo*)(v).as.obj)
#define EH_SOCKET(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_SOCKET)
#define EH_REGEX(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_REGEX)
#define COMO_REGEX(v)  ((PSRegexObj *)(v).as.obj)
#define COMO_SOCKET(v) ((PSSocket*)(v).as.obj)
#define EH_PROCESSO(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_PROCESSO)
#define COMO_PROCESSO(v) ((PSProcesso*)(v).as.obj)
#define EH_ARQUIVO(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_ARQUIVO)
#define COMO_ARQ(v)    ((PSArquivo*)(v).as.obj)
#define EH_MODPS(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_MODULO_PS)
#define COMO_MODPS(v)  ((PSModuloPS*)(v).as.obj)
/* Bytes reusam o layout da string: mesma alocação, mesmo GC, mesma
 * comparação. O que muda é o TIPO — e por isso `"ab" == "ab".encode()` é
 * falso. */
#define EH_BYTES(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_BYTES)
#define COMO_BYTES(v)  ((PSString*)(v).as.obj)
#define EH_PFILE(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_POOLFILE)
#define COMO_PFILE(v)  ((PSPoolFile*)(v).as.obj)
#define EH_SQLCONN(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_SQLCONN)
#define COMO_SQLCONN(v) ((PSSqlConn*)(v).as.obj)
#define EH_SQLCUR(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_SQLCUR)
#define COMO_SQLCUR(v) ((PSSqlCur*)(v).as.obj)
#define EH_MAILSRV(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_MAILSRV)
#define COMO_MAILSRV(v) ((PSMailSrv*)(v).as.obj)
#define EH_MAILMSG(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_MAILMSG)
#define COMO_MAILMSG(v) ((PSMailMsg*)(v).as.obj)
#define EH_MAILRD(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_MAILRD)
#define COMO_MAILRD(v) ((PSMailMsg_reader*)(v).as.obj)
#define EH_RESP(v)     ((v).t == V_OBJ && (v).as.obj->type == OBJ_RESPONSE)
#define COMO_RESP(v)   ((PSResponse*)(v).as.obj)
#define EH_QRFILE(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_QRFILE)
#define COMO_QRFILE(v) ((PSQRFile*)(v).as.obj)
#define EH_DBCONN(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_DBCONN)
#define COMO_DBCONN(v) ((PSDbConexao*)(v).as.obj)
#define EH_DBCUR(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_DBCUR)
#define COMO_DBCUR(v)  ((PSDbCursor*)(v).as.obj)
#define EH_MONGOCONN(v) ((v).t == V_OBJ && (v).as.obj->type == OBJ_MONGOCONN)
#define COMO_MONGOCONN(v) ((PSMongoConn*)(v).as.obj)
#define EH_MONGOCOL(v) ((v).t == V_OBJ && (v).as.obj->type == OBJ_MONGOCOL)
#define COMO_MONGOCOL(v) ((PSMongoCol*)(v).as.obj)
#define EH_JINKER(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_JINKER)
#define COMO_JINKER(v) ((PSJinker*)(v).as.obj)
#define EH_JCORS(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_JCORS)
#define COMO_JCORS(v)  ((PSJCors*)(v).as.obj)
#define EH_JREG(v)     ((v).t == V_OBJ && (v).as.obj->type == OBJ_JREG)
#define COMO_JREG(v)   ((PSJReg*)(v).as.obj)
#define EH_JRESP(v)    ((v).t == V_OBJ && (v).as.obj->type == OBJ_JRESP)
#define COMO_JRESP(v)  ((PSJResp*)(v).as.obj)
#define EH_JREQ(v)     ((v).t == V_OBJ && (v).as.obj->type == OBJ_JREQ)
#define COMO_JREQ(v)   ((PSJReq*)(v).as.obj)
#define EH_JPROXY(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_JPROXY)
#define EH_JUPLOAD(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_JUPLOAD)
#define COMO_JUPLOAD(v) ((PSJUpload*)(v).as.obj)
#define EH_WSCONN(v)   ((v).t == V_OBJ && (v).as.obj->type == OBJ_WSCONN)
#define COMO_WSCONN(v) ((PSWsConn*)(v).as.obj)
#define EH_QRBUILD(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_QRBUILD)
#define COMO_QRBUILD(v) ((PSQRBuild*)(v).as.obj)

#define EH_QRIMAGE(v)  ((v).t == V_OBJ && (v).as.obj->type == OBJ_QRIMAGE)
#define COMO_QRIMAGE(v) ((PSQRImage*)(v).as.obj)
#define COMO_METNAT(v) ((PSMetodoNat*)(v).as.obj)
#define COMO_STRING(v) ((PSString*)(v).as.obj)
#define COMO_LIST(v)   ((PSList*)(v).as.obj)
#define COMO_DICT(v)   ((PSDict*)(v).as.obj)

typedef struct {
    /* Agrupado por tamanho (8, 4, 2, 1): os campos estavam misturados e o
     * struct tinha 216 bytes com 32 de buraco; são 184. Num arquivo com 1
     * milhão de functs a VM aloca este vetor inteiro pra executar. */
    int32_t  *code;
    int32_t  *linhas;      /* linha do fonte de cada INSTRUÇÃO (ncode/2 entradas;
                            * a da palavra `ip` é `linhas[ip / 2]`), ou NULL */
    int32_t  *colunas;     /* coluna do fonte de cada instrução (idem), ou NULL */
    Value    *consts;
    char    **param_nomes; /* nome de cada parâmetro fixo — só pra argumento nomeado */
    /* Tipo declarado de cada parâmetro (`funct f(str nome)`). NULL no vetor =
     * nenhum parâmetro tem tipo; NULL numa posição = aquele não tem. A VM só
     * CHECA — argumento de tipo errado é erro, nunca conversão. */
    char    **param_tipos;
    /* O tipo de cada parâmetro já RESOLVIDO na carga: índice em TIPOS[]
     * (0..), -1 = sem tipo, -2 = nome fora da tabela (classe: casa pelo
     * nome). NULL = nenhum parâmetro tem tipo. A conferência por chamada
     * deixa de varrer a tabela com strcmp. */
    int8_t   *param_cod;
    char     *nome;        /* nome da funct— usado na mensagem de erro */
    const char *arquivo;   /* arquivo-fonte deste proto — pro traceback (ou NULL);
                            * é da tabela `VM.arquivos`, compartilhado */
    /* Variáveis de fora capturadas (closure). NULL na quase totalidade dos
     * protos: só funct DECLARADA DENTRO de outra tem. */
    PSUpval  *upvals;
    char    **upval_nomes;  /* nome de cada upvalue — só pra mensagem de erro */
    /* Variáveis locais com a faixa de bytecode em que valem. Só o debugger lê:
     * é o que permite dizer QUAL nome mora no slot com o frame parado num `ip`,
     * já que os slots são reaproveitados entre blocos. */
    PSVarDbg *vars;
    /* Código de máquina deste proto (ver ps_jit_x64.h): a entrada, o offset
     * nativo de cada instrução (retomar em qualquer `ip`) e o estado da
     * compilação preguiçosa — 0 nunca tentou, 1 compilado, 2 não compila. */
    void     *nativo;
    int32_t  *nativo_ip;
    /* A classe (descritor) em cujo corpo o código foi escrito, -1 fora de
     * classe; e os trechos deste proto que são corpo de classe rodando aqui
     * (ver PSProto.classe e .faixas_classe). É o "de dentro" do private. */
    PSFaixaClasse *faixas_classe;
    /* Bloco único de `proto_coalesce` (compilador); NULL = vetores soltos.
     * Quando não NULL, os ponteiros dos vetores acima apontam para dentro
     * dele e só o bloco é liberado. */
    void          *bloco;

    int       ncode;
    /* Profundidade máxima da pilha de valores que o código alcança, medida do
     * início do frame (`ps_pilha_max_do_codigo`, na compilação). É a cota
     * EXATA de toda entrada de frame: `sp + pilha_max + 8 < stack_teto`. A
     * cota antiga (`ncode/2`, "cada instrução empilha no máximo um valor")
     * valia só pra chamada de funct, recusava funct grande sem motivo e não
     * existia no frame de base — um literal de 65537 itens no programa
     * principal escrevia fora do vetor da pilha. */
    int       pilha_max;
    int       pilha_max_ip;  /* a instrução que chega a `pilha_max`: onde o erro de cota aponta */
    int       nconsts;
    int       nlocals;
    /* `funct f(a, *args, **kwarg)`: slot da tup dos posicionais excedentes e
     * slot do dict dos nomeados sem parâmetro; -1 = a funct não tem. */
    int       slot_vararg;
    int       slot_kwarg;
    int       nupvals;
    int       nvars;
    /* Código de máquina deste proto: estado da compilação preguiçosa — 0
     * nunca tentou, 1 compilado, 2 não compila. */
    int       jit_estado;
    int32_t        classe;
    int32_t        nfaixas_classe;

    uint16_t  nparams;     /* só os parâmetros FIXOS (sem `*args`/`**kwarg`) */
    uint16_t  ndefaults;   /* quantos parâmetros finais têm valor padrão */
    uint8_t   eh_gerador;  /* chamar cria gerador em vez de empilhar frame */
    uint8_t   eh_async;    /* `async funct` — chamar cria fibra+future */
    uint8_t   eh_static;   /* `static funct` — chamável na Entity sem instância */
    uint8_t   eh_nonnull;  /* `nonnull funct` (o buraco de alinhamento antes de `upvals`) */
} Proto;

typedef struct {
    int proto;
    int ip;
    int locals_base;
    int stack_base;
    int nargs;          /* quantos argumentos a chamada REALMENTE passou */
    /* Chamada de Entity: o valor da expressão é a INSTÂNCIA, não o que o
     * `__init__` retornar (ele devolve Null). Sem esta marca, o RETURN
     * sobrescrevia o objeto recém-criado com Null. */
    int devolve_self;
    /* Closure em execução, se a funct captura algo. É por aqui que o
     * LOAD_UPVAL acha as células. NULL numa funct comum. */
    PSClosure *cl;
} Frame;

/* O alvo de uma chamada que TEM protótipo, já resolvido: funct, closure,
 * método ligado, `__init__` da instanciação, o `__init__` do pai no `base()`.
 *
 * Cada entrada de chamada — OP_CALL, OP_CALL_KW, OP_CALL_BASE, o callback
 * vindo do C — decidia sozinha entre gerador, fibra e frame, e cada uma
 * esquecia um pedaço: o método gerador rodava o corpo e dava "yield fora de
 * gerador", a async por nome e o método async rodavam inline, a closure async
 * perdia as células. Agora a entrada só diz QUEM é o alvo; o que acontece com
 * ele é decidido num lugar. */
typedef struct {
    int32_t    proto;
    PSClosure *cl;         /* células da closure, ou NULL */
    Value      self;       /* receptor (instância, self do base()); V_UNSET = nenhum */
    int        desloca;    /* slot 0 é do self: o receptor, ou o buraco do @static */
    int        instancia;  /* `Entity(...)`: a expressão vale `self`, não o retorno */
    int        ignora_kw;  /* instanciação: nome sem parâmetro segue (regra antiga) */
} Alvo;

/* ── estado do depurador ──────────────────────────────────────────────────
 * Existe só com `pool --debug`. Fora disso o campo fica zerado e o laço da VM
 * paga um `if` previsível por instrução — nada mais.
 *
 * `ult_linha`/`ult_proto` são o que impede o passo de parar várias vezes na
 * MESMA linha: uma linha vira várias instruções, e sem essa memória o "próximo
 * passo" andaria de opcode em opcode em vez de de linha em linha, que é o que
 * quem depura espera ver. */
#define DBG_SOLTO      0   /* rodando até bater breakpoint */
#define DBG_PASSO_DENTRO 1 /* para na próxima linha, entrando em chamada */
#define DBG_PASSO_SOBRE  2 /* para na próxima linha do mesmo frame ou acima */
#define DBG_PASSO_FORA   3 /* para quando voltar pro frame de cima */
#define DBG_PAUSAR       4 /* para na próxima LINHA com fonte, seja em que frame
                            * for — o mesmo grão dos passos (`ult_linha`) */

typedef struct {
    int      ativo;
    int      fd_in, fd_out;
    int      configurado;     /* o editor já mandou `configurationDone` */
    int      parar_entrada;   /* `stopOnEntry` do launch */
    int      desconectou;
    int      modo;            /* DBG_* */
    int      passo_prof;      /* profundidade de frame de referência do passo */
    int      ult_linha;
    int      ult_proto;
    int      ult_fp;
    /* Linha em que cada slot de frame estava da última vez. Voltar de uma
     * chamada cai de novo na linha do chamador, e isso não é CHEGAR nela:
     * breakpoint e `next` só contam a próxima passagem de verdade (senão o
     * `continue` parava duas vezes na mesma linha). Zerado quando o slot
     * ganha um frame novo, porque a segunda chamada da mesma funct herdaria
     * a linha da primeira e o breakpoint dela sumiria. */
    int     *linha_fp, *proto_fp;
    int      seq;             /* numeração das mensagens que o motor envia */
    struct { char *arquivo; int32_t linha; } *bps;
    int      nbps;
    /* Rastro da execução, pro gráfico: cada aresta é um salto de (proto,linha)
     * pra outro (proto,linha). Guardado como lista circular pra não crescer sem
     * limite num laço de milhões de voltas. */
    struct { int32_t de_proto, de_linha, para_proto, para_linha; int64_t vezes; } *arestas;
    int      narestas, cap_arestas;
    int32_t  quebrou_proto, quebrou_linha;   /* onde o erro estourou (-1 = não estourou) */
} Debug;

/* Tamanhos modestos por padrão: antes eram 1<<20 slots cada, o que reservava
 * 33,5 MB por execução mesmo pra um `post(1)` — medido com RSS. Estes valores
 * cobrem recursão profunda de sobra (65k frames) a 1/16 do custo.
 * Estouro é ERRO EXPLÍCITO, nunca escrita fora do array. */
#define MAX_FRAMES  65536
#define STACK_SIZE  (1 << 16)
#define LOCALS_SIZE (1 << 18)
#define GC_INICIAL  (1024 * 1024)

/* Cópia do descritor de classe — o PSPrograma é liberado antes da execução,
 * então a VM precisa ser dona destes dados (mesma lição do param_nomes). */
typedef struct {
    char    *nome;
    char   **met_nomes;
    int32_t *met_protos;
    int32_t  nmetodos;
    int32_t  npais;
    PSMembroDecl *membros;     /* os membros declarados (copiado do PSClassDef) */
    int32_t  nmembros;
    int32_t  fora;             /* classe em cujo corpo esta foi declarada, -1 */
    int32_t  campos_proto;     /* o proto dos campos com valor padrão, -1 */
    int32_t  classe_privada;   /* `private class` — não exportada no import */
    char   **tip_nomes;    /* campos tipados (copiado do PSClassDef) */
    char   **tip_tipos;
    int32_t  ntip;
} PSClassDefC;

/* Troca de contexto de fibra em ASSEMBLY (x86-64): salva só os registradores
 * callee-saved + rsp, ZERO syscall — ao contrário do swapcontext do glibc, que
 * faz sigprocmask a cada troca. Outras arquiteturas usam ucontext.
 *
 * As instruções são as mesmas no Linux e no macOS (a mesma ABI, System V);
 * muda só a forma do arquivo-objeto: o Mach-O põe `_` na frente do nome C e
 * não tem as diretivas `.type`/`.size` do ELF. */
#if defined(PS_SO_MAC)
#  define PS_FCTX_NOME   "_ps_fctx_swap"
#  define PS_FCTX_TIPO   ""
#  define PS_FCTX_TAM    ""
#else
#  define PS_FCTX_NOME   "ps_fctx_swap"
#  define PS_FCTX_TIPO   ".type ps_fctx_swap,@function\n"
#  define PS_FCTX_TAM    ".size ps_fctx_swap, .-ps_fctx_swap\n"
#endif
#if defined(__x86_64__) && !defined(PS_SO_WINDOWS)
typedef void *PS_CTX;
extern void ps_fctx_swap(PS_CTX *from, PS_CTX *to);
/* o asm num TU SÓ: em dois, o link vê ps_fctx_swap definido duas vezes. O
 * vm_debug.c só precisa do tipo e do protótipo (acima). */
#if defined(PS_VM_CORPO)
__asm__(
".text\n"
".globl " PS_FCTX_NOME "\n"
PS_FCTX_TIPO
PS_FCTX_NOME ":\n"
"    pushq %rbp\n    pushq %rbx\n    pushq %r12\n"
"    pushq %r13\n    pushq %r14\n    pushq %r15\n"
"    movq %rsp, (%rdi)\n"
"    movq (%rsi), %rsp\n"
"    popq %r15\n    popq %r14\n    popq %r13\n"
"    popq %r12\n    popq %rbx\n    popq %rbp\n"
"    ret\n"
PS_FCTX_TAM
);
#endif /* PS_VM_CORPO */
static inline void ps_ctx_swap(PS_CTX *from, PS_CTX *to) { ps_fctx_swap(from, to); }
static inline void ps_ctx_make(PS_CTX *ctx, void *stack, size_t size, void (*entry)(void)) {
    uintptr_t top = ((uintptr_t)stack + size) & ~(uintptr_t)0xFULL;
    void **sp = (void **)(top - 64);
    for (int i = 0; i < 6; i++) sp[i] = 0;   /* rbp,rbx,r12-r15 (garbage inicial) */
    sp[6] = (void *)entry;                    /* alvo do `ret`: rsp fica em top-8 */
    *ctx = (void *)sp;
}
static inline void ps_ctx_solta(PS_CTX *ctx) { (void)ctx; }
#elif defined(PS_SO_WINDOWS)
/* Windows: as fibras do próprio sistema. A ABI do Windows guarda mais
 * registradores (rdi, rsi, xmm6-15) e a pilha fica registrada no bloco da
 * thread (o que a sondagem de pilha dos quadros grandes confere), então a
 * troca é a do sistema, `SwitchToFiber`, e não um asm próprio. A pilha da
 * fibra é reservada pelo `CreateFiberEx` (o dobro do utilizável, pra folga
 * da medição); o `stack` do motor não é usado. A thread vira fibra na
 * primeira troca. */
typedef void *PS_CTX;
static VOID CALLBACK ps_fibra_entra(LPVOID p) { ((void (*)(void))p)(); }
static inline void ps_ctx_swap(PS_CTX *from, PS_CTX *to) {
    if (!IsThreadAFiber()) ConvertThreadToFiberEx(NULL, FIBER_FLAG_FLOAT_SWITCH);
    *from = GetCurrentFiber();
    SwitchToFiber(*to);
}
static inline void ps_ctx_make(PS_CTX *ctx, void *stack, size_t size, void (*entry)(void)) {
    (void)stack;
    /* o slot volta a ser usado: a fibra de antes terminou (voltou pro
     * escalonador e nunca mais é retomada) */
    if (*ctx) DeleteFiber(*ctx);
    *ctx = CreateFiberEx(64 * 1024, size * 2, FIBER_FLAG_FLOAT_SWITCH,
                         ps_fibra_entra, (LPVOID)entry);
}
static inline void ps_ctx_solta(PS_CTX *ctx) { if (*ctx) { DeleteFiber(*ctx); *ctx = NULL; } }
#else
#include <ucontext.h>
typedef ucontext_t PS_CTX;
static inline void ps_ctx_swap(PS_CTX *from, PS_CTX *to) { swapcontext(from, to); }
static inline void ps_ctx_make(PS_CTX *ctx, void *stack, size_t size, void (*entry)(void)) {
    getcontext(ctx); ctx->uc_stack.ss_sp = stack; ctx->uc_stack.ss_size = size;
    ctx->uc_link = NULL; makecontext(ctx, entry, 0);
}
static inline void ps_ctx_solta(PS_CTX *ctx) { (void)ctx; }
#endif

/* O transporte da retomada de gerador (os `ger_*` da VM) visto como um bloco:
 * é da execução corrente — o principal ou uma fibra —, e a troca de fibra o
 * salva e repõe como salva a pilha (`fib_guarda`/`fib_poe`). Um `sleep` no
 * meio de um gerador troca de fibra, e a outra, entrando no gerador dela,
 * sobrescrevia os campos: a primeira voltava num `yield` que via `ger_ativo`
 * zerado ("yield fora de gerador") ou gravava nos buffers do gerador alheio. */
typedef struct {
    int      ativo, cedeu;
    int32_t  ip, npilha;
    Value   *locais, *pilha;
    struct Handler_ *handlers;
    int      nh, cap_h;
} GerTransp;

/* ── Fase 4: futures e fibras compartilhados com vm/jinker.c ─────────
 * O pool e o escalonador moram em vm/vm_async.c desde a Fase 6a; os tipos
 * atravessam porque o loop HTTP do driver percorre as fibras e espera seus
 * futures. */
/* Caixa de uma variável capturada. Quem declara e quem captura apontam pra
 * MESMA célula, então uma escrita de dentro da funct aninhada é vista de fora
 * (e vice-versa) — é o que separa closure de cópia. */
typedef struct { Obj obj; Value v; } PSCelula;

/* Uma funct que captura: o proto mais o vetor de células. Continua sendo
 * "uma função" pra todo o resto da VM — os pontos de chamada aceitam os dois. */
struct PSClosure_ {
    Obj        obj;
    int32_t    proto;
    int32_t    nups;
    PSCelula **ups;
};

/* `async funct` — resultado pendente. A fibra que o produz vive no pool de
 * fibras (marcada por fib_marca_gc enquanto `usada`); aqui marcamos só o valor
 * final. */
typedef struct PSFuturo {
    Obj    obj;
    struct Fiber *fib;      /* fibra que roda a funct(NULL após concluir) */
    int    done;
    int    erro;           /* 1 = a funct levantou */
    /* 1 = alguém já LEU esse erro (`await`, `gather`, `post`). Erro que ninguém
     * leu é anunciado no stderr no fim do programa: erro é erro, e sumir com
     * ele calado escondia falha de tarefa. */
    int    erro_lido;
    /* o mesmo tamanho do `erro` da VM: a mensagem da fibra vai inteira
     * (motor-10) */
    char   erro_msg[PS_CAMINHO_MAX + 512];
    char   erro_tipo[64];
    /* O traceback de DENTRO da tarefa. Sem ele o erro era atribuído à linha do
     * `await` (ou da chamada), e não à do `raise` — a pessoa lia a linha
     * errada. Guarda os quadros mais internos, que são os que importam. */
    struct { int proto; int linha; int col; } tb[16];
    int    ntb;
    /* a geração da última espera de várias (`gather`, `await` de lista) que
     * contou o erro deste future: a mesma tarefa repetida conta uma vez só */
    uint64_t visto;
    Value  valor;          /* resultado quando done */
} PSFuturo;

#define FIB_HARD    8192          /* teto de segurança de fibras concorrentes */
typedef enum { FIB_LIVRE = 0, FIB_SUSPENSA, FIB_PRONTA } FibStatus;
/* O que a fibra roda: o handler de uma requisição HTTP, ou uma `async funct`. */
enum { FIB_HTTP = 0, FIB_ASYNC = 1 };

typedef struct Fiber {
    PS_CTX ctx;                   /* contexto do C desta fibra */
    void      *cstack;            /* pilha do C (mmap + guarda, reusada no pool) */
    /* Base da pilha DESTA fibra, pra medição de folga (`ps_pilha_apertada`).
     * Fica aqui e não numa variável de thread porque o trampolim só roda na
     * PRIMEIRA entrada: nas retomadas seguintes a execução volta pro meio da
     * fibra, e sem guardar a base aqui ninguém a remarca — a medição passava a
     * comparar um endereço da pilha da fibra com a base do processo e dava
     * lixo, respondendo "pilha no fim" no primeiro nível. */
    const char *pilha_base;
    size_t      pilha_tam;
    Value     *stack;  Value *locals;  Frame *frames;   /* arrays próprios */
    /* estado da VM salvo enquanto a fibra NÃO está corrente */
    int        sp, locals_top, frame_topo;
    Value      jk_req;
    FibStatus  status;
    int        usada;             /* slot do pool ocupado */
    int        kind;              /* FIB_HTTP (handler) | FIB_ASYNC (async funct) */
    /* async: o alvo e os argumentos a rodar, e o future a resolver. Os
     * argumentos vão crus (a fibra liga quando roda; a chamada já validou), em
     * tups próprias: a fibra guardava só um proto e 32 posicionais, e por isso
     * a closure perdia as células, o método perdia o receptor e a chamada por
     * nome nem cabia. */
    Alvo       a_alvo;
    Value      a_pos;       /* tup dos posicionais */
    Value      a_kwn;       /* tup dos nomes, ou Null sem nomeados */
    Value      a_kwv;       /* tup dos valores nomeados, alinhada com a_kwn */
    PSFuturo  *fut;
    PSFuturo  *wait_fut;         /* != NULL: fibra cedeu esperando este future */
    /* trabalho: servir uma requisição HTTP nesta conexão */
    PSJinker  *j;
    PhJkConn *conn;
    char       ip[64];
    PhJkReq    hr;                /* a requisição é DONA da fibra (vive além do yield) */
    int        leu;              /* 1 = a requisição foi lida com sucesso */
    int        rc;              /* retorno do jk_serve_uma (servir de novo?) */
    int        keep_alive;
    void      *dono;           /* HttpConn* que esta fibra serve (o escalonador usa) */
    /* espera por timer (sleep) */
    int        tem_timer;
    struct timespec wake_at;
    /* espera por fd (offload de I/O bloqueante numa thread — ex: DB) */
    int        wait_fd;
    EpFibW     fibw;
    /* o transporte de gerador DESTA fibra, salvo enquanto ela não roda */
    GerTransp  ger;
    /* Quem a retomou: a fibra que criou a tarefa (a tarefa começa na
     * chamada, também dentro de outra tarefa) ou NULL, o escalonador do
     * principal. Toda cedência e o fim voltam pra ele (`fib_volta_ctx`). */
    struct Fiber *volta;
} Fiber;

struct VM_ {
    Proto  *protos;
    int     nprotos;
    /* Os caminhos de arquivo que os protos apontam (`Proto.arquivo`), um por
     * arquivo: cada proto tinha a própria cópia do caminho inteiro, e um
     * arquivo com milhares de functs era milhares de cópias iguais. */
    char  **arquivos;
    int     narquivos;
    PSClassDefC *classes;
    int          nclasses;
    /* descritores de model — copiados do programa, mesma lição do classes */
    PSModelCampo **model_campos;
    int32_t       *model_ncampos;
    char         **model_nomes;
    int            nmodels;
    /* descritores de enum — nome do enum, nomes dos membros e flag auto/expl */
    char         **enum_nomes;
    char        ***enum_membro_nomes;
    int8_t       **enum_auto;
    int32_t       *enum_nmembros;
    int            nenums;
    /* O último enum criado de cada descritor (Null antes do MAKE_ENUM): é por
     * ele que o nome do enum vale como tipo dos membros (`Cor c = Cor.RED`),
     * já que a declaração só traz o NOME. Raiz do GC. */
    Value         *enum_vivo;
    Value  *globals;
    int     nglobals;
    Value  *stack;
    Value  *locals;
    Frame  *frames;

    /* estado exposto pro GC enxergar as raízes vivas */
    int     sp;
    int     locals_top;
    /* Primeiro frame LIVRE. Publicado junto com sp/locals_top antes de
     * chamar builtin, pra um `vm_executa_base` aninhado saber onde começar
     * sem sobrescrever o frame de quem chamou. */
    int     frame_topo;
    /* Publicado no ponto seguro do GC: quantos frames estão vivos e qual o
     * closure do frame corrente. Só o coletor lê. */
    int        gc_fp;
    PSClosure *gc_cl;

    /* Teto de cada pool de execução. Normalmente = STACK_SIZE/LOCALS_SIZE/
     * MAX_FRAMES (a execução principal usa os arrays cheios). Uma FIBRA de
     * handler roda em arrays PRÓPRIOS menores e reaponta esses tetos pro
     * tamanho dela — as checagens de estouro passam a respeitar o array da
     * fibra em vez do global (senão a fibra escreveria fora do próprio array).*/
    int     stack_teto;
    int     locals_teto;
    /* Conexões WebSocket de CLIENTE abertas. O `sleep()` percorre esta lista
     * pra entregar o `on_message` enquanto o script espera — sem isso um
     * processo que só escuta (o caso clássico de dois terminais) nunca recebe
     * nada: a mensagem chegava no socket e ficava lá até o próximo `send` ou
     * `close`. Ponteiro fraco: o finalizador tira a entrada. */
    struct PSWsConn_ *ws_vivos[64];
    int     n_ws_vivos;
    int     frames_teto;

    /* ── fibras (green-threads do jinker) ────────────────────────────────
     * `fib_atual` != NULL quando um handler está rodando numa fibra: nesse
     * caso os campos stack/locals/frames/sp/... acima descrevem o contexto da
     * FIBRA, e o contexto da execução principal (o poll loop dentro de
     * app.run()) fica salvo nos `m_*`. `sched_ctx` é a pilha-C do escalonador
     * (o poll loop), pra onde a fibra volta ao ceder ou terminar. */
    struct Fiber *fib_atual;
    /* o código do `sys.exit` que está desenrolando (ver PS_TIPO_SAIDA) */
    int           codigo_saida;
    /* 1 = uma tarefa `async` terminou num `sys.exit`: o processo sai quando
     * o controle volta pra pilha principal (fib_resume) */
    int           saida_pendente;
    PS_CTX        sched_ctx;
    Value  *m_stack;  Value *m_locals;  Frame *m_frames;
    int     m_sp, m_locals_top, m_frame_topo;
    int     m_stack_teto, m_locals_teto, m_frames_teto;
    Value   m_jk_req;

    /* Módulos `.pr` já carregados, pra `import` duas vezes não reexecutar. */
    struct { char *nome; Value valor; } *mods_ps;
    int      nmods_ps;
    int      cap_mods_ps;
    /* Diretório do ENTRY point — raiz do projeto, base do import absoluto
     * (`from pkg.mod import x`). Constante durante toda a execução. */
    char     dir_script[PS_CAMINHO_MAX];
    /* Diretório do arquivo cujo corpo está rodando AGORA — base do import
     * RELATIVO (`from .mod import x`). Muda ao entrar/sair de cada módulo. */
    char     dir_modulo[PS_CAMINHO_MAX];
    /* Argumentos do usuário: `pool arquivo.pr a b` -> {"a","b"}. */
    char   **argv_user;
    int      argc_user;
    /* Caminho do script, ou "__main__" quando não veio de arquivo. É o que
     * `sys.argv[0]` responde (o `__name__` do arquivo executado é "main"). */
    char     nome_script[PS_CAMINHO_MAX];

    /* Transporte da retomada de gerador. Não é estado durável: vale só entre
     * `ger_retoma` e o YIELD/RETURN que devolve o controle. */
    int      ger_ativo;
    int      ger_cedeu;    /* 1 = parou num yield; 0 = a funct terminou */
    int32_t  ger_ip;
    int32_t  ger_npilha;
    Value   *ger_locais;
    Value   *ger_pilha;
    struct Handler_ *ger_handlers;   /* onde o YIELD despeja os `try` abertos */
    int      ger_nh;
    int      ger_cap_h;
    /* 1 = a próxima retomada é pra FECHAR (`ger_fecha`): o gerador volta no
     * `yield` com o sinal `<gerador.fecha>`. Lido e apagado na entrada. */
    int      ger_fechando;
    /* Os geradores suspensos com `try`/`using` aberto: o fim do programa
     * fecha os que sobrarem (decisão dele, 2026-10-09). São raiz do GC até
     * terminarem ou fecharem. */
    PSGerador **ger_abertos;
    int      n_ger_abertos, cap_ger_abertos;

    /* coletor */
    Obj    *objetos;
    size_t  alocado;
    size_t  proximo_gc;
    /* trechos de código de máquina (mmap), soltos no `libera_vm` */
    struct JitTrecho *jit_trechos;
    long    ciclos_gc;
    long    objetos_liberados;

    /* Pilha cinza da marcação. Sem ela, marcar uma lista que contém listas
     * exigiria recursão em C — e uma estrutura profunda o bastante derrubaria
     * o processo por stack overflow dentro do coletor, que é o pior lugar
     * possível pra isso acontecer. */
    Obj   **cinzas;
    int     ncinzas;
    int     cap_cinzas;

    /* ── jinker ─────────────────────────────────────────────────────────
     * Singletons e a requisição corrente são RAÍZES do GC: vivem aqui (e não
     * em estático C) porque o coletor não varre a pilha do C. `nomes_globais`
     * é a tabela de nomes do programa — o Jinker() usa pra achar o slot do
     * `request` e pré-ligá-lo no escopo do handler. */
    Value    jk_cors;      /* singleton de cors — V_UNSET até o 1º uso */
    Value    jk_proxy;     /* singleton do `request` */
    Value    jk_req;       /* requisição corrente (V_NULL fora de handler) */
    char   **nomes_globais;
    int      n_nomes_globais;   /* só as do script principal — nglobals cresce
                                 * com import de .pr, esta tabela não */
    PSArena  globais_arena;     /* dono dos textos de `nomes_globais`: vem do
                                 * compilador junto com a tabela */

    Debug   dbg;             /* só com `pool --debug`; zerado no resto */

    /* A mensagem do erro. Era 256 bytes, e o `ImportError` do `import
     * './x.ps'` cortava o caminho do migrador em 100 (`%.100s`) e o nome
     * escrito em 40/120/200, calados (motor-10): com o repositório numa pasta
     * comprida saía um comando apontando para um arquivo que não existe. O
     * tamanho agora comporta um caminho do sistema mais a frase inteira, e os
     * cortes saíram. */
    char    erro[PS_CAMINHO_MAX + 512];
    char    erro_tipo[64];   /* nome do tipo, pra casar `catch (Tipo e)` */
    /* Onde aconteceu o último erro que um `try` PEGOU (proto, linha, coluna).
     * O desvio pro tratador troca o frame, e com ele o ponto do erro sumia —
     * é daqui que o `int funct` que engoliu o erro diz de onde ele veio. */
    int     pego_proto, pego_linha, pego_col;
    /* Traceback do erro não-capturado: do <module> (mais externo) ao frame que
     * falhou (mais interno). */
    struct { int proto; int linha; int col; } tb[64];
    int     ntb;
    /* Traceback preservado de um erro que aconteceu em OUTRO contexto: o corpo
     * de um módulo importado, ou a fibra de uma `async funct`. Sem isto o
     * erro_runtime externo reconstruiria o tb só com o frame de fora (o
     * `import`, o `await`) e a linha onde o erro está de verdade se perderia. */
    struct { int proto; int linha; int col; } tb_mod[64];
    int     ntb_mod;
    int     import_falhou;   /* 1 = o erro atual veio de dentro de um módulo/fibra */
    int     importando;      /* >0 = rodando o corpo de um módulo importado (o guard pula) */
    /* Módulo que NÃO COMPILOU. O `tb` acima guarda índice de proto, e um
     * módulo que nem compilou não tem proto nenhum — então o erro saía como
     * "SyntaxError: random: expressao invalida / em d.pr, linha 1", apontando
     * a linha do `import` de quem importou. O defeito está DENTRO da lib e o
     * usuário não tinha como saber onde. Estes três campos carregam o arquivo
     * e a posição reais até o quadro final do traceback. */
    char    mod_erro_arquivo[PS_CAMINHO_MAX];   /* mesmo tamanho do `abspath` que o alimenta */
    int     mod_erro_linha, mod_erro_col;
    /* Nota do traceback: `m.x` negado por `private` mostra ONDE `x` foi
     * declarado (arquivo do módulo, linha, coluna, nome). Vazio = sem nota;
     * o `catch` limpa. */
    char    nota_arquivo[PS_CAMINHO_MAX];
    char    nota_nome[64];
    int     nota_linha, nota_col;
    /* O transporte de gerador do principal enquanto uma fibra roda (os
     * `m_*` de cima são a pilha; este, os `ger_*`). */
    GerTransp m_ger;
    /* O erro a que o `tb_mod` pertence: o traceback de dentro (de um import,
     * de uma tarefa, de um gerador, de uma funct chamada pelo C) só vale pro
     * erro que o trouxe. Um `catch` no C (a rota do jinker que vira 500)
     * deixava a marca pendurada, e o erro seguinte, sem relação, herdava os
     * quadros dele. Ver `tb_dentro_poe`/`tb_dentro_consome`. */
    char    tb_mod_tipo[64];
    /* o mesmo tamanho do `erro`: a mensagem do import que falhou dentro de um
     * módulo vai inteira para o traceback (motor-10) */
    char    tb_mod_msg[PS_CAMINHO_MAX + 512];
    /* 1 = o erro corrente saiu de um RERAISE (o `finally` ou o `using`
     * relançando o que pegaram); lido e apagado no `erro_runtime` */
    int     relanca;
    /* a mensagem que o último handler recebeu (só identidade: não se lê) —
     * ver `tb_marca_relancado` */
    Obj    *pego_msg;
    /* o frame e o topo da pilha de onde o último erro pego saiu (ver
     * `msg_do_pego`) */
    int     pego_fp, pego_sp;
};
/* Fase 4: os objetos jinker chamaveis; o metadata le `params` da linha. */
typedef int (*FnMetodoChamavel)(VM *, Value, Value *, int, Value *);
typedef struct JkChamavel JkChamavel;
struct JkChamavel {
    int tipo;                 /* OBJ_* */
    const char *rotulo;       /* o nome do tipo, o do `type()` */
    const char *nome;         /* o nome da chamada, nas frases */
    const char *params;       /* "nome=padrão,...", o formato do MetodoNat */
    const char *tipos;        /* o tipo de cada parâmetro, separados por vírgula */
    FnMetodoChamavel fn;
};

/* ── Fase 2: o que o depurador (vm/vm_debug.c) usa do núcleo ──────────────
 *
 * O depurador é OUTRO TU. `static` não atravessa TU, então só os nomes que
 * ele chama de fato ganham nome de fronteira (`ps_vm_*`); o corpo continua em
 * jinga_vm.c. A regra do plano vale aqui: entra o que o depurador chama, e
 * nada além. Por isso `erro_aridade` ficou como estava, `static`: o
 * depurador não o chama.
 *
 * Os buffers `SBuf`/`TxtBuf` e o leitor de JSON (`JLeitor`) são tipos sem
 * dependências daqui: as definições vêm para o header e quem os usa (o
 * depurador) as encontra juntas. Os corpos continuam em jinga_vm.c. */
typedef struct { char *b; int n; int cap; } SBuf;
typedef struct { char *b; int n; int cap; } TxtBuf;
typedef struct { const char *s; int n; int i; } JLeitor;
static inline int sb_solta(SBuf *s) { free(s->b); return 0; }
static inline void txt_solta(TxtBuf *t) { free(t->b); }
#define SBUF_AUTO   __attribute__((cleanup(sb_solta))) SBuf
#define TXTBUF_AUTO __attribute__((cleanup(txt_solta))) TxtBuf
int  sb_bytes(SBuf *s, const char *src, int n);
/* Fase 3b: o MIME do mail só tinha `sb_txt` porque morava neste TU; agora é
 * o depurador (vm/vm_debug.c) quem o usa, então ele atravessa. */
int  sb_txt(SBuf *b, const char *txt);
int  json_texto(SBuf *b, const char *s, int len);
int  json_escreve(VM *vm, SBuf *b, const Value *v, int prof, int compacto);
int  j_valor(VM *vm, JLeitor *j, Value *out, int prof);
int  ps_vm_fixa_raiz(VM *vm, Value v);
const char *ps_vm_nome_do_tipo_valor(Value v);
int  ps_vm_valor_para_texto(TxtBuf *t, const Value *v, int dentro);

/* ── Fase 3e: o que o driver http (vm/drv_http.c) usa do núcleo ────────────
 *
 * Mesma regra das fases 2/3b: entra o que o driver CHAMA, e nada além.
 * Helpers que o driver http usa e que o núcleo também chama (dict_get,
 * chama_valor_modo) ganharam nome de fronteira (`ps_vm_*`); o corpo continua
 * em jinga_vm.c — é MOVIMENTO. */
int       ps_vm_dict_get(PSDict *d, const Value *chave, Value *out);
int       ps_vm_chama_valor_modo(VM *vm, Value fn, Value *args, int n,
                                 const Value *kw_nomes, const Value *kw_vals, int nkw,
                                 int async_no_lugar, Value *out);
Value     ps_vm_jk_str_val(VM *vm, const char *s);
int       ps_vm_caminho_abs(const char *rel, char *saida, size_t cap);
int       ps_vm_cria_pais(const char *caminho);
int       ps_vm_copia_ou_erro(VM *vm, const char *de, const char *para);
int       ps_vm_copia_arquivo(const char *de, const char *para, const char **culpa);

/* ── Fase 3b: o que os drivers (vm/drv_mail.c) usam do núcleo ─────────────
 *
 * Mesma regra da Fase 2: entra o que o driver CHAMA, e nada além. Estes
 * dois eram `static` no TU único e ganharam o nome da fronteira (`ps_vm_*`)
 * porque agora atravessam. O corpo continua em jinga_vm.c — é MOVIMENTO.
 * Os buffers SBUF_AUTO/TXTBUF_AUTO são do bloco acima. */
/* A frase de "isso é texto, não caminho" (quebra de linha / byte nulo no nome):
 * o attach() do mail usa. 0 = não se aplica. */
int       ps_vm_frase_caminho_texto(char *buf, size_t cap, const char *oque, const char *cam);
/* O `fib_offload` do núcleo: a I/O de rede/bloqueante cede a fibra. Era
 * `static` e cada bloco (processo, sockets, mail, http, db, mongo) repetia
 * o protótipo; agora o nome é um só. */
void      ps_vm_fib_offload(VM *vm, void (*fn)(void *), void *arg);
/* Os construtores de objeto e a escrita em dict/lista que o driver usa. Todos
 * eram `static` no TU único; o corpo continua em jinga_vm.c. */
PSString *ps_vm_nova_string(VM *vm, const char *chars, int len);
PSDict   *ps_vm_novo_dict(VM *vm, int cap);
PSList   *ps_vm_lista_com_cap(VM *vm, int cap, ObjType tipo);
int       ps_vm_cresce_lista(VM *vm, PSList *l);
int       ps_vm_dict_set(VM *vm, PSDict *d, const Value *chave, const Value *valor);
int       ps_vm_truthy(const Value *v);
char     *ps_vm_repr_str_dup(const char *s, int len);
/* os mesmos do mail, agora usados pelo mongo: */
int       ps_vm_dict_del(PSDict *d, const Value *chave, Value *out);
/* o parser do JSON, nomeado para o driver do mongo (`mongo://`): */
int       ps_vm_json_parse_texto(VM *vm, Value *args, int n, Value *out);

/* ── Fase 3a: o driver do qrcode (vm/drv_qr.c) ───────────────────────────
 *
 * Mesma regra da Fase 2: entra o que o driver CHAMA, e nada além. O
 * `MOD_QRCODE` é a tabela de membros que o GET_MEMBER consulta, e por isso
 * tem de ser visível de fora; os auxiliares (qr_* , met_qr_*) continuam
 * `static` no drv_qr.c. */
/* `MembroMod`/`ModuloNat` são o tipo das tabelas de membros de módulo. O
 * núcleo faz `sizeof(MOD_QRCODE)/sizeof(MOD_QRCODE[0])` na tabela de módulos
 * (MODULOS), então o tipo e a tabela atravessam. */
typedef struct { const char *nome; FnNativa fn; int eh_valor; const char *params; } MembroMod;
typedef struct { const char *nome; const MembroMod *membros; int n; } ModuloNat;
extern const MembroMod MOD_QRCODE[];
/* MetodoNat: tabela de métodos de um tipo (a do QR atravessa; as outras
 * continuam no núcleo). */
typedef int (*FnMetodo)(VM *vm, Value alvo, Value *args, int n, Value *out);
typedef struct { const char *nome; FnMetodo fn; const char *params; } MetodoNat;
/* O tamanho vai NO declarador (`[4]`): assim `sizeof` funciona aqui e o
 * compilador RECUSA um array com outra contagem no driver. Conteúdo em
 * `extern const int`/enum não serviria — não é constante de
 * inicialização em C. */
extern const MetodoNat METODOS_QRBUILD[4], METODOS_QRIMAGE[3];
extern const MembroMod MOD_QRCODE[7];
int  ps_vm_erro_aridade(VM *vm, const char *nome, int minimo, int maximo, int n);
int  ps_vm_erro_sistema(VM *vm, int e, const char *cam, const char *cam2);
int  ps_vm_erro_salvar(VM *vm, const char *caminho);
int  ps_vm_devolve_texto(VM *vm, Value *out, const char *buf, int len);
int  ps_vm_junta_caminho(char *out, size_t cap, const char *a, const char *b);
int  ps_vm_grava_e_fecha(FILE *f, const void *dados, size_t n);
int  ps_vm_sem_byte_nulo(VM *vm, const PSString *s, const char *oque, const char *nenhum);
int  ps_vm_arg_inteiro(Value v, int64_t *dest);
int  ps_qr_met_qrf_bytes(VM *vm, Value alvo, Value *args, int n, Value *out);
int  ps_qr_met_qrf_save(VM *vm, Value alvo, Value *args, int n, Value *out);
int  ps_vm_erro_nao_inteiro(VM *vm, Value v);
PSString *ps_vm_novo_bytes(VM *vm, const char *dados, int n);
PSPoolFile *ps_vm_novo_poolfile(VM *vm, const char *caminho);

/* As macros do núcleo que o driver usa. Elas carregam `return -1`, então
 * moram aqui, e quem as expande é o TU que as chama. */
#define PS_VM_BERRO(vm, tipo, ...) do { \
    snprintf((vm)->erro, sizeof((vm)->erro), __VA_ARGS__); \
    snprintf((vm)->erro_tipo, sizeof((vm)->erro_tipo), "%s", (tipo)); \
    return -1; \
} while (0)
#define PS_VM_ARGS_MET(vm, nome, quant) do { \
    if (n != (quant)) return ps_vm_erro_aridade(vm, (nome), (quant), (quant), n); \
} while (0)
#define PS_VM_INTEIRO_OU_ERRO(vm, v, dest) do { \
    if (!ps_vm_arg_inteiro((v), &(dest))) return ps_vm_erro_nao_inteiro((vm), (v)); \
} while (0)

/** De vm/drv_mail.c (Fase 3b do PLANO-VM-MODULAR.md), chamados pelo núcleo:
 *  - as tabelas de métodos, que `TABELAS[]`/`TAM_TABELA[]` casam por índice;
 *  - a tabela de membros do módulo `mail`, que o GET_MEMBER consulta;
 *  - os finalizers que a `GC_INFO[]` aponta (o corpo saiu do TU do núcleo). */
extern const MetodoNat METODOS_MAILSRV[4], METODOS_MAILMSG[6], METODOS_MAILRD[6];
extern const MembroMod MOD_MAIL[3];
void ps_mail_fin_srv(VM *vm, Obj *o);
void ps_mail_fin_rd(VM *vm, Obj *o);
void ps_mail_fin_msg(VM *vm, Obj *o);

/** De vm/drv_mongo.c (Fase 3c do PLANO-VM-MODULAR.md), chamados pelo núcleo:
 *  - as tabelas de métodos, que `TABELAS[]`/`TAM_TABELA[]` casam por índice;
 *  - o `db.connect` com `mongo://` (o reconhecimento fica no núcleo, a conexão
 *    é do driver);
 *  - os finalizers que a `GC_INFO[]` aponta. */
extern const MetodoNat METODOS_MONGOCONN[2], METODOS_MONGOCOL[7];
int  ps_mongo_connect(VM *vm, const char *host, int porta, const char *user,
                      const char *senha, const char *db, const char *url, Value *out);
void ps_mongo_fin_conn(VM *vm, Obj *o);
void ps_mongo_fin_col(VM *vm, Obj *o);

/** De vm/drv_db.c (Fase 3d do PLANO-VM-MODULAR.md), chamados pelo núcleo:
 *  - as tabelas de métodos, que `TABELAS[]`/`TAM_TABELA[]` casam por índice;
 *  - a tabela de membros do módulo `psodbc`, que o GET_MEMBER consulta;
 *  - os finalizers que a `GC_INFO[]` aponta. */
extern const MetodoNat METODOS_DBCONN[3], METODOS_DBCUR[5];
extern const MembroMod MOD_PSODBC[2];
void ps_db_fin_conn(VM *vm, Obj *o);
void ps_db_fin_cur(VM *vm, Obj *o);
/* Helpers do núcleo que o driver db usa (e que o módulo sqlite3 também):
 * nomes `ps_vm_*` na fronteira; o corpo continua em jinga_vm.c. */
void ps_vm_minusculo(const char *s, char *saida, size_t cap);
void ps_vm_fib_espera_ms(VM *vm, int ms);
int  ps_vm_db_sql_sem_nul(VM *vm, const char *s, int n);
void ps_vm_sql_palavra(const char *sql, char *saida, size_t cap);
int  ps_vm_sql_eh_dml(const char *kw);
/* ── Fase 3e: o driver http (vm/drv_http.c), chamado pelo núcleo ──────────
 *
 * Vai para vm/drv_http.c o bloco `── módulo request` inteiro: o HTTP/HTTPS
 * (libhttp.c), o Response e seus métodos, o `request_comum`, o WebSocket
 * cliente (`ws_connect`), as tabelas `METODOS_RESP`/`METODOS_WSCONN` e a
 * `MOD_REQUEST`. Continuam em jinga_vm.c: a entrada `request` em MODULOS[],
 * as entradas de TABELAS[]/TAM_TABELA[] (por `extern`), o GET_MEMBER dos
 * campos do Response, o `sai_agora` e o `sleep` que drena os WS vivos. */
extern const MetodoNat METODOS_RESP[6], METODOS_WSCONN[3];
extern const MembroMod MOD_REQUEST[7];
void ps_http_fin_response(VM *vm, Obj *o);
void ps_http_fin_wsconn(VM *vm, Obj *o);
int  ps_http_ws_drena(VM *vm, PSWsConn *w, int timeout_ms); /* -1 = erro já posto */
int  ps_http_resp_corpo(VM *vm, PSResponse *rp, PSString **out);
int  ps_http_resp_text(VM *vm, Value alvo, Value *out);
void ps_http_resp_filename(PSResponse *rp, char *saida, size_t cap);

/* ── Fase 4: helpers do núcleo usados por vm/jinker.c ───────────────── */
PSList   *ps_vm_nova_seq(VM *vm, int cap, ObjType tipo);
void      ps_vm_dict_limpa(PSDict *d);
void      ps_vm_gc_coleta(VM *vm);
size_t    ps_vm_par_nome_tam(const char *seg, size_t tam);
int       ps_vm_lista_push(VM *vm, PSList *l, Value v);
long      ps_vm_dentro_da_raiz(const char *raiz, const char *cam);
int       ps_vm_json_escreve_ou_erro(VM *vm, SBuf *b, const Value *v, int compacto);
int       ps_vm_model_valida_detalhe(const PSModel *m, const Value *v,
                                     char *campo, size_t ccap, char *motivo, size_t mcap);
int       ps_vm_acha_em(const char *raiz, const char *nome, int quer_dir,
                        char *saida, size_t cap, int prof);
int       ps_vm_os_procura(VM *vm, Value *args, int n, Value *out,
                           int quer_dir, const char *quem);

/* ── Fase 4: o driver jinker e a ponte com as fibras do núcleo ───────────── */
extern const MetodoNat METODOS_JINKER[7], METODOS_JCORS[4], METODOS_JREG[1];
extern const MetodoNat METODOS_JRESP[6], METODOS_JPROXY[10], METODOS_JUPLOAD[3];
extern const MembroMod MOD_JINKER[7];
void ps_jk_fin_jinker(VM *vm, Obj *o);
void ps_jk_fin_jcors(VM *vm, Obj *o);
void ps_jk_fin_jreg(VM *vm, Obj *o);
void ps_jk_fin_jresp(VM *vm, Obj *o);
void ps_jk_fin_jreq(VM *vm, Obj *o);
void ps_jk_fin_jproxy(VM *vm, Obj *o);
void ps_jk_fin_jupload(VM *vm, Obj *o);
int ps_jk_serve_uma(VM *vm, PSJinker *j, PhJkConn *c, PhJkReq *hr, const char *ip);
PSJReq *ps_jk_req_corrente(VM *vm);
int ps_jk_met_jresp_status(VM *vm, Value alvo, Value *args, int n, Value *out);
const JkChamavel *ps_jk_chamavel_de(Value alvo);
const JkChamavel *ps_jk_chamavel_do_tipo(const char *rotulo);
int ps_jk_chama_obj(VM *vm, const JkChamavel *jc, Value alvo,
                    const Value *posv, int npos, const Value *nomes,
                    const Value *vals, int nkw, Value *out);
extern Fiber **ps_vm_fibs;
extern int ps_vm_nfibs;
Fiber *ps_vm_fib_pega_jinker(VM *vm, PSJinker *j, PhJkConn *c, const char *ip);
void ps_vm_fib_resume(VM *vm, Fiber *f);
void ps_vm_fib_libera(Fiber *f);
void ps_vm_fib_pool_reset_apos_fork(void);

/* De vm_debug.c, chamadas pelo núcleo. */
void ps_debug_porta(int porta);
int  ps_dbg_porta_ativa(void);
int  ps_dbg_conecta(VM *vm, int porta);
void ps_dbg_fecha(VM *vm);
void ps_dbg_evento(VM *vm, const char *nome, const char *corpo);
void ps_dbg_serve(VM *vm, int fp);
void ps_dbg_passo(VM *vm, Proto *p, int ip, int fp, int sp, int locals_top);

/* ── Fase 5: exceções (vm/vm_excecoes.c) ───────────────────────────────────
 *
 * O núcleo chama o casamento de catch, o guarda de quadros do traceback e as
 * mensagens de erro; o corpo do bloco mora no TU novo. */
int     ps_vm_tipo_eh_excecao(int64_t t);
int64_t ps_vm_excecao_indice(const char *nome);
int     ps_vm_excecao_eh(const char *levantado, const char *pedido);
void    ps_vm_exc_sem_msg(char *dst, size_t cap, const char *tipo);
void    ps_vm_tb_dentro_marca(VM *vm);
void    ps_vm_tb_dentro_poe(VM *vm);
void    ps_vm_tb_guarda_pego(VM *vm, int proto, int linha, int col,
                             int fp, int fp_h, int veio, int relancou);
void    ps_vm_relanca_marca(VM *vm, Value msg);
int     ps_vm_tb_dentro_consome(VM *vm);
void    ps_vm_engole_avisa(VM *vm, Proto *pf, int tipo_ret);

/* ── Fase 6a: fibras/futuros/escalonador (vm/vm_async.c) ──────────────────
 * O nucleo chama a retomada de tarefa e o fecho do pool; o TU novo chama de
 * volta a execucao de um alvo, a saida imediata e a marcacao do GC. */
int      ps_vm_executa_alvo_c(VM *vm, const Alvo *a, const Value *pos, int npos,
                              const Value *kwn, const Value *kwv, int nkw, Value *out);
void     ps_vm_sai_agora(VM *vm, int codigo);
void     ps_vm_marca_obj(VM *vm, Obj *o);
void     ps_vm_marca_valor(VM *vm, const Value *v);
void     ps_vm_fib_marca_gc(VM *vm);
void     ps_vm_fib_pool_solta(void);
int      ps_vm_fib_e_de_rota(VM *vm);
PSFuturo *ps_vm_fib_pega_async(VM *vm, const Alvo *a, const Value *pos, int npos,
                               const Value *kwn, const Value *kwv, int nkw);
int      ps_vm_fib_async_vivas(void);
void     ps_vm_sched_roda(VM *vm, PSFuturo **alvos, int nalvos,
                          const struct timespec *prazo, int efd);
int      ps_vm_fut_resolve(VM *vm, PSFuturo *fu);
void     ps_vm_fut_passa_traceback(VM *vm, PSFuturo *fu);
int      ps_vm_fut_espera_resto(VM *vm, Value *vals, int n, int tuplas,
                                int i0, int k0, PSFuturo *primeiro, const char *quem);
int      ps_vm_avisa_futures_com_erro(VM *vm);
/* O `sleep` do nucleo tambem cede pela mesma volta da fibra. Inline como era
 * no bloco: nao vira chamada no caminho quente do escalonador. */
static inline __attribute__((always_inline)) PS_CTX *ps_vm_fib_volta_ctx(VM *vm, Fiber *f)
{
    return f->volta ? &f->volta->ctx : &vm->sched_ctx;
}

/* ── Fase 6b: geradores (vm/vm_async.c) ─────────────────────────────────── */
int       ps_vm_executa_base(VM *vm, int proto_inicial, const Value *args, int nargs_in,
                             const Value *kw_nomes, const Value *kw_vals, int nkw,
                             const Value *self0, int desloca0, int ignora_kw0,
                             int fp0, int sp0, int locals0, PSClosure *cl0, Value *resultado);
PSGerador *ps_vm_novo_gerador(VM *vm, int32_t proto);
int       ps_vm_ger_retoma(VM *vm, PSGerador *g, Value *out);
int       ps_vm_ger_fecha(VM *vm, PSGerador *g);
int       ps_vm_fecha_donos_na_faixa(VM *vm, Value *pilha, int de, int ate,
                                     int fp, PSClosure *cl);
void      ps_vm_fecha_donos_ao_sair(VM *vm, int de, int ate);
void      ps_vm_ger_aberto_tira(VM *vm, PSGerador *g);
/* ── Fase 6c: processo (`os.cmd`/`os.run`) em vm/vm_async.c ─────────────── */
int       ps_vm_roda_processo(VM *vm, const char *cmd_sh, char *const *argv_,
                              int capturar, Value *out);
#if !defined(PS_SO_WINDOWS)
void      ps_vm_proc_filho_limpa(int canal);
#endif

/* ── Fase 7: ponte de orquestração do JIT (vm/vm_jit.c) ───────────────────
 *
 * O estado do frame corrente, que o interpretador entrega ao nativo e
 * recebe de volta — inclusive quando o nativo chamou outra funct direto
 * (`jit_chama`) e voltou de um frame mais fundo: o interpretador ADOTA o
 * frame que estiver aqui. `direto` = 1 quando este frame foi chamado de
 * dentro do código nativo (o `return` dele volta pro chamador nativo); 0
 * quando o interpretador o entrou (o `return` é ilha do interpretador). */
typedef struct {
    int32_t fp, lbase, sp, locals_top, ip;
    int32_t proto, nargs, direto;
    PSClosure *cl;
} JitCtx;
int     ps_vm_jit_compila_proto(VM *vm, Proto *p);
JitCtx  ps_vm_jit_roda(VM *vm, Proto *p, int fp, int lbase, int32_t sp,
                       int locals_top, int32_t ip, PSClosure *cl, int nargs);
void    ps_vm_jit_solta(VM *vm);
/* O `jit_chama` (vm/vm_jit.c) confere o tipo dos parametros pela mesma regra
 * do interpretador; a função mora no núcleo e atravessa a fronteira. */
int     ps_vm_checa_param_tipos(VM *vm, const Proto *np, const Value *vals, int n, int base);

#endif /* PS_JINGA_VM_INTERNO_H */