/*
 * vm/drv_mongo.c — o driver do banco MongoDB (o modelo de coleções do `db`).
 *
 * Fase 3c do PLANO-VM-MODULAR.md: este código morava em `jinga_vm.c` (o bloco
 * `── mongo`: a coluna, o find/insert/update/remove/count, o offload em fibra,
 * `mongo_connect`, as tabelas METODOS_MONGO* e os finalizers MongoConn/
 * MongoCol) e veio para cá como MOVIMENTO — nenhuma linha de lógica mudou.
 *
 * O que ficou no núcleo, de propósito: a linha do `db.connect` que reconhece
 * `mongo://` (ela chama `ps_mongo_connect` daqui), as entradas de
 * `TABELAS[]`/`TAM_TABELA[]` e os finalizers da `GC_INFO[]` — todos por
 * `extern` para este arquivo.
 */
#include "jinga_vm_interno.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Os nomes do núcleo: as macros moram no jinga_vm_interno.h e aqui só ganham
 * o apelido curto que o bloco movido usa. */
#define MERRO        PS_VM_BERRO
#define BERRO        PS_VM_BERRO
#define ARGS_MET     PS_VM_ARGS_MET

/* `ps_vm_nova_string`/`ps_vm_dict_del` (o `_id` do resultado) e
 * `ps_vm_fib_offload` vêm da fronteira. */

/* a coluna chama os métodos de coleção, definidos mais abaixo (a tabela da
 * coluna fica no fim do arquivo). */

/* ── psodbc: MongoDB ────────────────────────────────────────────────────── */
/* Ponte JSON (libmongo.c). MongoConnection.collection(nome) -> MongoCollection
 * com find/find_one/insert/insert_many/update/remove/count. */
PSMongoConn *ps_mongo_novo_conn(VM *vm, PSMongo *m)
{
    PSMongoConn *o = calloc(1, sizeof(PSMongoConn));
    if (!o) return NULL;
    o->obj.type = OBJ_MONGOCONN; o->obj.marked = 0;
    o->obj.next = vm->objetos; vm->objetos = (Obj *)o;
    o->m = m; o->fechado = 0;
    vm->alocado += sizeof(PSMongoConn);
    return o;
}

/* Value -> JSON compacto (string C malloc). NULL/UNSET -> "{}". */
static char *mongo_json_de_valor(VM *vm, Value v)
{
    if (v.t == V_NULL || v.t == V_UNSET) return strdup("{}");
    SBuf b = {0};
    if (json_escreve(vm, &b, &v, 0, 1) != 0) { free(b.b); return NULL; }
    if (!b.b) return strdup("{}");
    /* o SBuf NÃO é NUL-terminado; bson_new_from_json(-1) faria strlen e leria
     * lixo. Termina explicitamente. */
    char *r = realloc(b.b, (size_t)b.n + 1);
    if (!r) { free(b.b); return NULL; }
    r[b.n] = '\0';
    return r;
}

/* JSON (array) -> lista de dicts, removendo "_id" de cada um */
static int mongo_json_para_lista(VM *vm, const char *json, Value *out)
{
    PSString *s = ps_vm_nova_string(vm, json, (int)strlen(json));
    if (!s) return -1;
    Value um[1] = { MK_OBJ(s) };
    if (ps_vm_json_parse_texto(vm, um, 1, out) != 0) return -1;
    if (EH_SEQ(*out)) {
        PSList *l = COMO_LIST(*out);
        for (int i = 0; i < l->len; i++) {
            if (!EH_DICT(l->itens[i])) continue;
            PSString *k = ps_vm_nova_string(vm, "_id", 3);
            if (!k) continue;
            Value kv = MK_OBJ(k), lixo;
            ps_vm_dict_del(COMO_DICT(l->itens[i]), &kv, &lixo);
        }
    }
    return 0;
}

/* mongo offloadado: as ops de rede (find/insert/update/remove/count/connect)
 * rodam numa thread do pool e a fibra cede — igual postgres/mysql, pra `await`
 * no mongo não travar o worker. Só dados C (PSMongo + JSON) viajam pra thread. */
typedef struct { PSMongo *m; const char *col, *q; int umso; int64_t skip, limit; const char *sort;
                 char **rj; char *erro; size_t cap; int rc; } MgFindOff;
static void mg_find_off(void *p){ MgFindOff *o = (MgFindOff *)p;
    o->rc = ps_mongo_find(o->m, o->col, o->q, o->umso, o->skip, o->limit, o->sort,
                          o->rj, o->erro, o->cap); }
typedef struct { PSMongo *m; const char *col, *doc; int muitos; char *erro; size_t cap; int rc; } MgInsOff;
static void mg_ins_off(void *p){ MgInsOff *o = (MgInsOff *)p;
    o->rc = ps_mongo_insert(o->m, o->col, o->doc, o->muitos, o->erro, o->cap); }
typedef struct { PSMongo *m; const char *col, *q, *s; char *erro; size_t cap; int rc; } MgUpdOff;
static void mg_upd_off(void *p){ MgUpdOff *o = (MgUpdOff *)p;
    o->rc = ps_mongo_update(o->m, o->col, o->q, o->s, o->erro, o->cap); }
typedef struct { PSMongo *m; const char *col, *q; char *erro; size_t cap; int rc; } MgRmOff;
static void mg_rm_off(void *p){ MgRmOff *o = (MgRmOff *)p;
    o->rc = ps_mongo_remove(o->m, o->col, o->q, o->erro, o->cap); }
typedef struct { PSMongo *m; const char *col, *q; char *erro; size_t cap; int64_t rc; } MgCntOff;
static void mg_cnt_off(void *p){ MgCntOff *o = (MgCntOff *)p;
    o->rc = ps_mongo_count(o->m, o->col, o->q, o->erro, o->cap); }
typedef struct { const char *uri, *db; char *erro; size_t cap; PSMongo *m; } MgConnOff;
static void mg_conn_off(void *p){ MgConnOff *o = (MgConnOff *)p;
    o->m = ps_mongo_conecta(o->uri, o->db, o->erro, o->cap); }

/* `skip`/`limit` do find: Null (o buraco de um nomeado pulado) é o padrão 0;
 * fora isso, só int >= 0. 0/-1 com o erro posto. */
static int mongo_inteiro_opcional(VM *vm, Value v, const char *nome, int64_t *out)
{
    *out = 0;
    if (v.t == V_NULL || v.t == V_UNSET) return 0;
    int64_t x;
    if (!ps_vm_arg_inteiro(v, &x))   /* int, bool e inteiro grande (este satura) */
        MERRO(vm, "TypeError", "find(): '%s' tem que ser int, nao %s", nome, ps_vm_nome_do_tipo_valor(v));
    if (x < 0)
        MERRO(vm, "ValueError", "find(): '%s' nao pode ser negativo (%lld)", nome, (long long)x);
    *out = x;
    return 0;
}

/* núcleo do find/find_one. find(query=Null, skip=0, limit=0, sort=Null):
 * skip/limit/sort vão pro SERVIDOR (ver ps_mongo_find) — é o que torna paginar
 * possível sem trazer a coleção inteira. find_one só tem `query`. */
static int mongo_faz_find(VM *vm, Value alvo, Value *args, int n, int um_so, Value *out)
{
    if (um_so && n > 1) return ps_vm_erro_aridade(vm, "find_one", 0, 1, n);
    if (!um_so && n > 4) return ps_vm_erro_aridade(vm, "find", 0, 4, n);
    PSMongoCol *mc = COMO_MONGOCOL(alvo);
    PSMongoConn *cn = COMO_MONGOCONN(mc->conexao);
    if (cn->fechado) MERRO(vm, "TypeError", "conexao fechada");
    int64_t skip = 0, limit = 0;
    if (n >= 2 && mongo_inteiro_opcional(vm, args[1], "skip", &skip) != 0) return -1;
    if (n >= 3 && mongo_inteiro_opcional(vm, args[2], "limit", &limit) != 0) return -1;
    char *sj = NULL;
    if (n >= 4 && args[3].t != V_NULL && args[3].t != V_UNSET) {
        if (!EH_DICT(args[3]))
            MERRO(vm, "TypeError", "find(): 'sort' tem que ser dict ({\"campo\": 1 ou -1}), nao %s",
                  ps_vm_nome_do_tipo_valor(args[3]));
        sj = mongo_json_de_valor(vm, args[3]);
        if (!sj) MERRO(vm, "MemoryError", "sem memoria");
    }
    char *qj = mongo_json_de_valor(vm, n >= 1 ? args[0] : MK_NULL());
    if (!qj) { free(sj); MERRO(vm, "MemoryError", "sem memoria"); }
    char *rj = NULL, erro[512];
    MgFindOff fo = { cn->m, mc->nome, qj, um_so, skip, limit, sj, &rj, erro, sizeof(erro), 0 };
    ps_vm_fib_offload(vm, mg_find_off, &fo);
    int rc = fo.rc;
    free(qj);
    free(sj);
    if (rc != 0) { free(rj); snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }
    Value lista;
    int prc = mongo_json_para_lista(vm, rj, &lista);
    free(rj);
    if (prc != 0) MERRO(vm, "MemoryError", "sem memoria");
    PSList *l = COMO_LIST(lista);
    if (um_so) { *out = l->len > 0 ? l->itens[0] : MK_NULL(); return 0; }
    /* find() devolve Null se vazio, como o wrapper */
    *out = l->len > 0 ? lista : MK_NULL();
    return 0;
}
int ps_mongo_met_col_find(VM *vm, Value alvo, Value *args, int n, Value *out)
{ return mongo_faz_find(vm, alvo, args, n, 0, out); }
int ps_mongo_met_col_find_one(VM *vm, Value alvo, Value *args, int n, Value *out)
{ return mongo_faz_find(vm, alvo, args, n, 1, out); }

int ps_mongo_met_col_insert(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "insert", 1);
    PSMongoCol *mc = COMO_MONGOCOL(alvo);
    PSMongoConn *cn = COMO_MONGOCONN(mc->conexao);
    char *dj = mongo_json_de_valor(vm, args[0]);
    if (!dj) MERRO(vm, "MemoryError", "sem memoria");
    char erro[512];
    MgInsOff io = { cn->m, mc->nome, dj, 0, erro, sizeof(erro), 0 };
    ps_vm_fib_offload(vm, mg_ins_off, &io);
    int rc = io.rc;
    free(dj);
    if (rc != 0) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }
    *out = MK_NULL();   /* insert devolve Null no wrapper */
    return 0;
}
int ps_mongo_met_col_insert_many(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "insert_many", 1);
    if (!EH_SEQ(args[0])) MERRO(vm, "TypeError", "'%s' object is not iterable",
                               ps_vm_nome_do_tipo_valor(args[0]));
    PSMongoCol *mc = COMO_MONGOCOL(alvo);
    PSMongoConn *cn = COMO_MONGOCONN(mc->conexao);
    char *dj = mongo_json_de_valor(vm, args[0]);
    if (!dj) MERRO(vm, "MemoryError", "sem memoria");
    char erro[512];
    MgInsOff io = { cn->m, mc->nome, dj, 1, erro, sizeof(erro), 0 };
    ps_vm_fib_offload(vm, mg_ins_off, &io);
    int rc = io.rc;
    free(dj);
    if (rc != 0) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }
    *out = MK_NULL();
    return 0;
}
int ps_mongo_met_col_update(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "update", 2);
    PSMongoCol *mc = COMO_MONGOCOL(alvo);
    PSMongoConn *cn = COMO_MONGOCONN(mc->conexao);
    char *qj = mongo_json_de_valor(vm, args[0]);
    char *sj = mongo_json_de_valor(vm, args[1]);
    if (!qj || !sj) { free(qj); free(sj); MERRO(vm, "MemoryError", "sem memoria"); }
    char erro[512];
    MgUpdOff uo = { cn->m, mc->nome, qj, sj, erro, sizeof(erro), 0 };
    ps_vm_fib_offload(vm, mg_upd_off, &uo);
    int rc = uo.rc;
    free(qj); free(sj);
    if (rc != 0) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }
    *out = MK_NULL();
    return 0;
}
int ps_mongo_met_col_remove(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "remove", 1);
    PSMongoCol *mc = COMO_MONGOCOL(alvo);
    PSMongoConn *cn = COMO_MONGOCONN(mc->conexao);
    char *qj = mongo_json_de_valor(vm, args[0]);
    if (!qj) MERRO(vm, "MemoryError", "sem memoria");
    char erro[512];
    MgRmOff ro = { cn->m, mc->nome, qj, erro, sizeof(erro), 0 };
    ps_vm_fib_offload(vm, mg_rm_off, &ro);
    int rc = ro.rc;
    free(qj);
    if (rc != 0) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }
    *out = MK_NULL();
    return 0;
}
int ps_mongo_met_col_count(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n > 1) return ps_vm_erro_aridade(vm, "count", 0, 1, n);
    PSMongoCol *mc = COMO_MONGOCOL(alvo);
    PSMongoConn *cn = COMO_MONGOCONN(mc->conexao);
    char *qj = mongo_json_de_valor(vm, n == 1 ? args[0] : MK_NULL());
    if (!qj) MERRO(vm, "MemoryError", "sem memoria");
    char erro[512];
    MgCntOff no = { cn->m, mc->nome, qj, erro, sizeof(erro), 0 };
    ps_vm_fib_offload(vm, mg_cnt_off, &no);
    int64_t r = no.rc;
    free(qj);
    if (r < 0) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }
    *out = MK_INT(r);
    return 0;
}

int ps_mongo_met_conn_collection(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "collection", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "collection() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSMongoConn *cn = COMO_MONGOCONN(alvo);
    if (cn->fechado) MERRO(vm, "TypeError", "conexao fechada");
    PSMongoCol *mc = calloc(1, sizeof(PSMongoCol));
    if (!mc) MERRO(vm, "MemoryError", "sem memoria");
    mc->obj.type = OBJ_MONGOCOL; mc->obj.marked = 0;
    mc->obj.next = vm->objetos; vm->objetos = (Obj *)mc;
    mc->conexao = alvo;
    mc->nome = strdup(COMO_STRING(args[0])->chars);
    vm->alocado += sizeof(PSMongoCol);
    *out = MK_OBJ(mc);
    return 0;
}
int ps_mongo_met_conn_close(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    PSMongoConn *cn = COMO_MONGOCONN(alvo);
    if (!cn->fechado) { ps_mongo_fecha(cn->m); cn->m = NULL; cn->fechado = 1; }
    *out = MK_NULL();
    return 0;
}

/* connect(driver=mongo,...) — chamado pelo mod_db_connect */
int ps_mongo_connect(VM *vm, const char *host, int porta, const char *user,
                         const char *senha, const char *db, const char *url, Value *out)
{
    char uri[1024];
    if (url && url[0]) snprintf(uri, sizeof(uri), "%s", url);
    else if (user && user[0] && senha && senha[0])
        snprintf(uri, sizeof(uri), "mongodb://%s:%s@%s:%d/", user, senha, host && host[0] ? host : "localhost", porta ? porta : 27017);
    else
        snprintf(uri, sizeof(uri), "mongodb://%s:%d/", host && host[0] ? host : "localhost", porta ? porta : 27017);
    char erro[512];
    MgConnOff mco = { uri, db, erro, sizeof(erro), NULL };
    ps_vm_fib_offload(vm, mg_conn_off, &mco);   /* handshake mongo na thread: não trava */
    PSMongo *m = mco.m;
    if (!m) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"NetworkError"); return -1; }
    PSMongoConn *o = ps_mongo_novo_conn(vm, m);
    if (!o) { ps_mongo_fecha(m); BERRO(vm, "MemoryError", "sem memoria"); }
    *out = MK_OBJ(o);
    return 0;
}

/* Os finalizers (a GC_INFO[] aponta para cá). Os dois fazem a conta de
 * `vm->alocado` porque a entrada da tabela põe tam=0. */
void ps_mongo_fin_conn(VM *vm, Obj *o) {
    PSMongoConn *cn = (PSMongoConn *)o;
    if (!cn->fechado && cn->m) ps_mongo_fecha(cn->m);
    vm->alocado -= sizeof(PSMongoConn);
}
void ps_mongo_fin_col(VM *vm, Obj *o) {
    free(((PSMongoCol *)o)->nome);
    vm->alocado -= sizeof(PSMongoCol);
}

/* As tabelas de métodos. `extern` no header com o tamanho NO declarador
 * (`[2]`, `[6]`): o `sizeof` funciona no núcleo e o compilador recusa aqui um
 * array com outra contagem. A ordem delas é o índice que TABELAS[]/
 * TAM_TABELA[] de jinga_vm.c leem — não muda sem mudar lá. */
const MetodoNat METODOS_MONGOCONN[2] = {
    { "collection", ps_mongo_met_conn_collection, "nome" }, { "close", ps_mongo_met_conn_close, NULL },
};
const MetodoNat METODOS_MONGOCOL[7] = {
    { "find", ps_mongo_met_col_find, "query=Null,skip=0,limit=0,sort=Null" },
    { "find_one", ps_mongo_met_col_find_one, "query=Null" },
    { "insert", ps_mongo_met_col_insert, "documento" },
    { "insert_many", ps_mongo_met_col_insert_many, "documentos" },
    { "update", ps_mongo_met_col_update, "filtro,atualizacao" },
    { "remove", ps_mongo_met_col_remove, "filtro" },
    { "count", ps_mongo_met_col_count, "filtro=Null" },
};
