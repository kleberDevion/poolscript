/*
 * vm/drv_db.c — o driver do banco SQL (o módulo `psodbc`: DbConnection,
 * DbCursor, connect/query, transações e o offload em fibra).
 *
 * Fase 3d do PLANO-VM-MODULAR.md: este código morava em `jinga_vm.c` (o bloco
 * `── módulo psodbc (db)`: DB_ALIAS, db_resolve_driver, novo_dbconn,
 * db_cel_valor, db_linha_dict, DbCursor, DbConnection, connect/query,
 * MOD_PSODBC) e veio pra cá como MOVIMENTO — nenhuma linha de lógica mudou.
 *
 * O que ficou no núcleo, de propósito: a tabela MODULOS (`psodbc` aponta pro
 * MOD_PSODBC daqui) e as entradas de TABELAS[]/TAM_TABELA[]/GC_INFO[] (as
 * tabelas de métodos e os finalizers atravessam por `extern`).
 */
#include "jinga_vm_interno.h"
#include "helpers/ps_helper.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* Os nomes do núcleo, com os nomes da fronteira: as macros moram no
 * jinga_vm_interno.h e aqui só ganham o apelido curto que o bloco movido usa. */
#define MERRO        PS_VM_BERRO
#define BERRO        PS_VM_BERRO
#define ARGS_MET     PS_VM_ARGS_MET
#define CAMINHO_SEM_NUL(vm, s, oque) ps_vm_sem_byte_nulo((vm), (s), (oque), "nome de arquivo")
#define minusculo       ps_vm_minusculo
#define fib_espera_ms   ps_vm_fib_espera_ms
#define db_sql_sem_nul  ps_vm_db_sql_sem_nul
#define sql_palavra     ps_vm_sql_palavra
#define sql_eh_dml      ps_vm_sql_eh_dml
/* ── módulo psodbc (db) ─────────────────────────────────────────────────── */
/* Fachada única sobre sqlite/postgres/mysql/mssql (libdb.c). DbConnection dá
 * cursor(); DbCursor executa e bufferiza; fetch* devolvem lista de dicts com
 * os tipos certos. */

static const struct { const char *nome; PSDbDriver drv; } DB_ALIAS[] = {
    {"sqlite", PS_DB_SQLITE}, {"sqlite3", PS_DB_SQLITE},
    {"postgres", PS_DB_POSTGRES}, {"postgresql", PS_DB_POSTGRES}, {"pg", PS_DB_POSTGRES},
    {"mysql", PS_DB_MYSQL}, {"mariadb", PS_DB_MYSQL},
    {"mssql", PS_DB_MSSQL}, {"sqlserver", PS_DB_MSSQL},
};
static int db_resolve_driver(const char *nome, PSDbDriver *out)
{
    char low[32]; minusculo(nome, low, sizeof(low));
    for (size_t i = 0; i < sizeof(DB_ALIAS)/sizeof(DB_ALIAS[0]); i++)
        if (strcmp(low, DB_ALIAS[i].nome) == 0) { *out = DB_ALIAS[i].drv; return 0; }
    return -1;
}

static PSDbConexao *novo_dbconn(VM *vm, PSDbConn *c, int drv)
{
    PSDbConexao *o = calloc(1, sizeof(PSDbConexao));
    if (!o) return NULL;
    o->obj.type = OBJ_DBCONN; o->obj.marked = 0;
    o->obj.next = vm->objetos; vm->objetos = (Obj *)o;
    o->conn = c; o->fechado = 0; o->drv = drv; o->em_transacao = 0;
    vm->alocado += sizeof(PSDbConexao);
    return o;
}

/* uma PSCel -> Value */
static Value db_cel_valor(VM *vm, PSCel *cel)
{
    switch (cel->tipo) {
        case PS_CEL_INT:   return MK_INT(cel->i);
        case PS_CEL_FLOAT: return MK_FLOAT(cel->f);
        case PS_CEL_BOOL:  return MK_BOOL(cel->b);
        case PS_CEL_NULL:  return MK_NULL();
        default: {
            PSString *s = ps_vm_nova_string(vm, cel->txt ? cel->txt : "", cel->txt ? cel->n : 0);
            return s ? MK_OBJ(s) : MK_NULL();
        }
    }
}

/* linha do result -> dict {coluna: valor}, fixado como raiz ao voltar */
static int db_linha_dict(VM *vm, PSDbRes *res, int lin, Value *out)
{
    PSDict *d = ps_vm_novo_dict(vm, res->ncols + 1);
    if (!d) return -1;
    *out = MK_OBJ(d);
    if (ps_vm_fixa_raiz(vm, *out) != 0) return -1;
    for (int c = 0; c < res->ncols; c++) {
        PSString *k = ps_vm_nova_string(vm, res->cols[c], (int)strlen(res->cols[c]));
        if (!k) { vm->sp--; return -1; }
        Value kv = MK_OBJ(k), vv = db_cel_valor(vm, &res->linhas[lin][c]);
        if (ps_vm_dict_set(vm, d, &kv, &vv) != 0) { vm->sp--; return -1; }
    }
    vm->sp--;
    return 0;
}

/* ── DbCursor ───────────────────────────────────────────────────────────── */
static PSDbCursor *novo_dbcursor(VM *vm, Value conexao, int drv)
{
    PSDbCursor *cu = calloc(1, sizeof(PSDbCursor));
    if (!cu) return NULL;
    cu->obj.type = OBJ_DBCUR; cu->obj.marked = 0;
    cu->obj.next = vm->objetos; vm->objetos = (Obj *)cu;
    cu->conexao = conexao; cu->pos = 0; cu->drv = drv;
    memset(&cu->res, 0, sizeof(cu->res));
    cu->res.rowcount = -1;
    vm->alocado += sizeof(PSDbCursor);
    return cu;
}

/* tupla/lista de params -> array de textos (malloc); NULL = SQL NULL.
 * `*lens_out` recebe o tamanho de cada texto: o texto guarda o NUL, e o
 * parâmetro que ia até o NUL gravava outro valor (motor-30).
 * `*tipos_out` recebe o tipo de cada um ('i' int, 'f' flo, 'b' bool, 's' o
 * resto) — ver ps_db_exec: sqlite e mysql precisam dele pra ligar número e bool
 * como número e bool. Bool vai como "true"/"false" (o postgres aceita e o tipo
 * decide o resto). Devolve 0, ou -1 com o erro na VM: o parâmetro que não virava
 * texto (sem memória) ia como NULL, calado. */
static void db_params_libera(char **arr, int n) { if (!arr) return; for (int i=0;i<n;i++) free(arr[i]); free(arr); }
static int db_params_txt(VM *vm, Value v, char ***arr_out, int **lens_out, char **tipos_out, int *nout)
{
    *arr_out = NULL; *lens_out = NULL; *tipos_out = NULL; *nout = 0;
    if (v.t == V_NULL || v.t == V_UNSET) return 0;
    if (!EH_SEQ(v)) return 0;
    PSList *l = COMO_LIST(v);
    size_t cap = (size_t)(l->len > 0 ? l->len : 1);
    char **arr = calloc(cap, sizeof(char *));
    int *lens = calloc(cap, sizeof(int));
    char *tipos = calloc(cap + 1, 1);
    if (!arr || !lens || !tipos) { free(arr); free(lens); free(tipos); BERRO(vm, "MemoryError", "sem memoria"); }
    for (int i = 0; i < l->len; i++) {
        Value e = l->itens[i];
        tipos[i] = e.t == V_INT ? 'i' : e.t == V_FLOAT ? 'f' : e.t == V_BOOL ? 'b' : 's';
        if (e.t == V_NULL || e.t == V_UNSET) { arr[i] = NULL; continue; }
        TXTBUF_AUTO t = {0};
        const char *s;
        int ns;
        if (e.t == V_BOOL) {
            s = e.as.b ? "true" : "false";
            ns = (int)strlen(s);
        } else {
            if (ps_vm_valor_para_texto(&t, &e, 0) != 0) {
                db_params_libera(arr, l->len); free(lens); free(tipos);
                BERRO(vm, "MemoryError", "sem memoria");
            }
            s = t.b ? t.b : ""; ns = t.n;
        }
        arr[i] = malloc((size_t)ns + 1);
        if (!arr[i]) { db_params_libera(arr, l->len); free(lens); free(tipos); BERRO(vm, "MemoryError", "sem memoria"); }
        memcpy(arr[i], s, (size_t)ns);
        arr[i][ns] = 0;
        lens[i] = ns;
    }
    *arr_out = arr; *lens_out = lens; *tipos_out = tipos; *nout = l->len;
    return 0;
}

/* offload de ps_db_exec pra thread pool: a chamada é C pura (enche PSDbRes, não
 * toca a VM), então roda numa thread enquanto a fibra cede — o `recv` bloqueante
 * do driver não trava mais o worker. (def. de fib_offload junto do jinker.) */
typedef struct {
    PSDbConn *c; const char *sql; const char **params; const int *lens; const char *tipos; int nparams;
    PSDbRes *res; char *erro; size_t ecap; char *tipo_out; size_t tcap; int rc;
} DbExecArgs;
static void db_exec_offload(void *p)
{
    DbExecArgs *a = (DbExecArgs *)p;
    a->rc = ps_db_exec(a->c, a->sql, a->params, a->lens, a->tipos, a->nparams, a->res,
                       a->erro, a->ecap, a->tipo_out, a->tcap);
}
/* mesmo esquema pro connect() — o handshake de rede também é bloqueante */
typedef struct {
    PSDbDriver drv; const char *host; int porta;
    const char *user, *senha, *db, *base;
    char *erro; size_t ecap; PSDbConn *out;
} DbConnArgs;
static void db_conn_offload(void *p)
{
    DbConnArgs *a = (DbConnArgs *)p;
    a->out = ps_db_conecta(a->drv, a->host, a->porta, a->user, a->senha,
                           a->db, a->base, a->erro, a->ecap);
}

/* Toda operação de dado passa por aqui. `close()` é o único método que
 * continua valendo depois de fechado, e vale como no-op — fechar duas vezes
 * não é erro em DB-API nenhum. */
#define CUR_ABERTO(vm, cu) do { \
    if ((cu)->fechado) MERRO(vm, "DatabaseError", \
        "cursor fechado: nao da pra operar depois de close()"); \
} while (0)

static int met_dbcur_execute(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 1 || n > 2) return ps_vm_erro_aridade(vm, "execute", 1, 2, n);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "execute() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSDbCursor *cu = COMO_DBCUR(alvo);
    CUR_ABERTO(vm, cu);
    PSDbConexao *cn = COMO_DBCONN(cu->conexao);
    if (cn->fechado) MERRO(vm, "TypeError", "conexao fechada");
    /* param solto (não-sequência) era descartado em silêncio -> o `%s` vazava
     * cru pro banco. Erra claro, igual ao caminho do sqlite. */
    if (n == 2 && args[1].t != V_NULL && args[1].t != V_UNSET && !EH_SEQ(args[1]))
        MERRO(vm, "TypeError", "parameters are of unsupported type");
    if (db_sql_sem_nul(vm, COMO_STRING(args[0])->chars, COMO_STRING(args[0])->len) != 0) return -1;
    /* os parâmetros viram texto antes do BEGIN implícito: o que falha aqui não
     * deixa transação aberta pra trás */
    int np = 0;
    char *tipos = NULL;
    char **pars = NULL;
    int *lens = NULL;
    if (n == 2 && db_params_txt(vm, args[1], &pars, &lens, &tipos, &np) != 0) return -1;
    ps_db_res_libera(&cu->res);
    cu->pos = 0;
    /* Transação implícita antes de DML: sem isto o postgres/mysql cru fica em
     * AUTOCOMMIT e cada INSERT já grava,
     * então um erro depois (antes do commit()) NÃO desfaz — o registro fica no
     * banco. Com o BEGIN, só o commit() persiste; erro antes disso + close/GC
     * da conexão faz o servidor dar rollback. */
    char kw[16];
    sql_palavra(COMO_STRING(args[0])->chars, kw, sizeof(kw));
    if (sql_eh_dml(kw) && !cn->em_transacao) {
        PSDbRes rb = {0}; char eb[256] = "", tb[64] = "";
        if (ps_db_exec(cn->conn, "BEGIN", NULL, NULL, NULL, 0, &rb, eb, sizeof(eb), tb, sizeof(tb)) == 0) {
            ps_db_res_libera(&rb);
            cn->em_transacao = 1;
        }
    }
    char erro[512], tp[64];
    DbExecArgs dea = { cn->conn, COMO_STRING(args[0])->chars, (const char **)pars, lens, tipos, np,
                       &cu->res, erro, sizeof(erro), tp, sizeof(tp), 0 };
    /* SQLite é local e rápido -> roda inline (offload seria só overhead de thread).
     * Drivers de rede (postgres/mysql/mssql) fazem recv bloqueante -> offload pra
     * thread e a fibra cede, sem travar o worker. */
    /* Uma consulta por conexão por vez: enquanto a thread do pool usa `cn->conn`
     * e enche `cu->res`, outra fibra que chame `execute()` na mesma conexão
     * ESPERA (cede por 1 ms e tenta de novo) em vez de disparar uma segunda
     * consulta no mesmo handle e liberar o resultado que a primeira ainda
     * escreve. O sqlite roda inline e nunca encontra a conexão ocupada. */
    while (cn->ocupada) fib_espera_ms(vm, 1);
    cn->ocupada = 1;
    if (cu->drv == PS_DB_SQLITE) db_exec_offload(&dea);
    else                         ps_vm_fib_offload(vm, db_exec_offload, &dea);
    cn->ocupada = 0;
    free(tipos);
    free(lens);
    if (dea.rc != 0) {
        db_params_libera(pars, np);
        snprintf(vm->erro, sizeof(vm->erro), "%.200s", erro);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "%.60s", tp);
        return -1;
    }
    db_params_libera(pars, np);
    *out = alvo;
    return 0;
}

static int db_busca(VM *vm, PSDbCursor *cu, int quantos, Value *out)
{
    PSList *l = ps_vm_lista_com_cap(vm, 4, OBJ_LIST);
    if (!l) MERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(l);
    if (ps_vm_fixa_raiz(vm, *out) != 0) MERRO(vm, "RuntimeError", "estouro");
    while (cu->pos < cu->res.nlinhas && (quantos < 0 || l->len < quantos)) {
        Value dv;
        if (db_linha_dict(vm, &cu->res, cu->pos, &dv) != 0) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
        if (l->len >= l->cap && ps_vm_cresce_lista(vm, l) != 0) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
        l->itens[l->len++] = dv;
        cu->pos++;
    }
    vm->sp--;
    return 0;
}

static int met_dbcur_fetchall(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args; if (n != 0) return ps_vm_erro_aridade(vm, "fetchall", 0, 0, n);
    CUR_ABERTO(vm, COMO_DBCUR(alvo));
    return db_busca(vm, COMO_DBCUR(alvo), -1, out);
}
static int met_dbcur_fetchmany(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n > 1) return ps_vm_erro_aridade(vm, "fetchmany", 0, 1, n);
    CUR_ABERTO(vm, COMO_DBCUR(alvo));
    int q = (n == 1 && args[0].t == V_INT) ? (int)args[0].as.i : 1;
    return db_busca(vm, COMO_DBCUR(alvo), q < 0 ? 0 : q, out);
}
static int met_dbcur_fetchone(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args; if (n != 0) return ps_vm_erro_aridade(vm, "fetchone", 0, 0, n);
    PSDbCursor *cu = COMO_DBCUR(alvo);
    CUR_ABERTO(vm, cu);
    if (cu->pos >= cu->res.nlinhas) { *out = MK_NULL(); return 0; }
    Value dv;
    if (db_linha_dict(vm, &cu->res, cu->pos, &dv) != 0) MERRO(vm, "MemoryError", "sem memoria");
    cu->pos++;
    *out = dv;
    return 0;
}
static int met_dbcur_close(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    PSDbCursor *cu = COMO_DBCUR(alvo);
    ps_db_res_libera(&cu->res);
    cu->pos = 0;
    cu->fechado = 1;      /* daqui pra frente, operar é erro */
    *out = MK_NULL();
    return 0;
}


/* ── DbConnection ───────────────────────────────────────────────────────── */
static int met_dbconn_cursor(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args; if (n != 0) return ps_vm_erro_aridade(vm, "cursor", 0, 0, n);
    PSDbConexao *cn = COMO_DBCONN(alvo);
    if (cn->fechado) MERRO(vm, "TypeError", "conexao fechada");
    PSDbCursor *cu = novo_dbcursor(vm, alvo, cn->drv);
    if (!cu) MERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(cu);
    return 0;
}
static int met_dbconn_commit(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args; if (n != 0) return ps_vm_erro_aridade(vm, "commit", 0, 0, n);
    PSDbConexao *cn = COMO_DBCONN(alvo);
    if (cn->fechado) MERRO(vm, "TypeError", "conexao fechada");
    /* fecha a transação implícita aberta no primeiro DML (BEGIN). Sem tx aberta
     * é no-op seguro, igual ao wrapper. Todos os drivers usam COMMIT — inclusive
     * sqlite, que só tem `em_transacao` quando o BEGIN de fato rodou. */
    if (cn->em_transacao) {
        char erro[256]; PSDbRes r;
        ps_db_exec(cn->conn, "COMMIT", NULL, NULL, NULL, 0, &r, erro, sizeof(erro), NULL, 0);
        ps_db_res_libera(&r);
        cn->em_transacao = 0;
    }
    *out = MK_NULL();
    return 0;
}
static int met_dbconn_close(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    PSDbConexao *cn = COMO_DBCONN(alvo);
    if (!cn->fechado) { ps_db_fecha(cn->conn); cn->fechado = 1; }
    *out = MK_NULL();
    return 0;
}

/* ── connect() / query() ────────────────────────────────────────────────── */
int mod_db_connect(VM *vm, Value *args, int n, Value *out)
{
    /* connect(driver, host, port, user, password, database, base, url) */
    const char *driver = (n > 0 && EH_STRING(args[0])) ? COMO_STRING(args[0])->chars : "sqlite";
    const char *host = (n > 1 && EH_STRING(args[1])) ? COMO_STRING(args[1])->chars : "localhost";
    int porta = (n > 2 && args[2].t == V_INT) ? (int)args[2].as.i : 0;
    const char *user = (n > 3 && EH_STRING(args[3])) ? COMO_STRING(args[3])->chars : "";
    const char *senha = (n > 4 && EH_STRING(args[4])) ? COMO_STRING(args[4])->chars : "";
    const char *db = (n > 5 && EH_STRING(args[5])) ? COMO_STRING(args[5])->chars : "";
    const char *base = (n > 6 && EH_STRING(args[6])) ? COMO_STRING(args[6])->chars : "";
    /* url tem prioridade (args[7]) */
    char url_drv[32] = "", url_host[256] = "", url_user[128] = "", url_sen[128] = "", url_db[256] = "", url_base[PS_CAMINHO_MAX] = "";
    int url_porta = 0;
    const char *url = (n > 7 && EH_STRING(args[7])) ? COMO_STRING(args[7])->chars : "";
    if (url[0]) {
        /* scheme://[user[:pass]@]host[:port]/db  ou  sqlite:///arquivo */
        const char *p = strstr(url, "://");
        if (p) {
            size_t sl = (size_t)(p - url); if (sl > 31) sl = 31;
            memcpy(url_drv, url, sl); url_drv[sl] = 0;
            const char *resto = p + 3;
            PSDbDriver dtmp;
            if (db_resolve_driver(url_drv, &dtmp) == 0 && dtmp == PS_DB_SQLITE) {
                /* `sqlite:///arq.db` é relativo e `sqlite:////abs/arq.db` é
                 * absoluto: depois do `://` sai UMA barra só, a do `///`. O
                 * laço antigo comia todas, e o absoluto virava relativo ao cwd
                 * ("unable to open database file") — caminho absoluto por URL
                 * nunca funcionou. */
                if (*resto == '/') resto++;
                /* o arquivo do banco: cortado, abria OUTRO */
                if (ps_vm_junta_caminho(url_base, sizeof(url_base), resto, NULL) != 0)
                    return ps_vm_erro_sistema(vm, ENAMETOOLONG, resto, NULL);
                driver = url_drv; base = url_base;
            } else {
                driver = url_drv;
                const char *arroba = strchr(resto, '@');
                const char *hostini = resto;
                if (arroba) {
                    char cred[256]; size_t cl = (size_t)(arroba - resto); if (cl > 255) cl = 255;
                    memcpy(cred, resto, cl); cred[cl] = 0;
                    char *dp = strchr(cred, ':');
                    if (dp) { *dp = 0; snprintf(url_user,sizeof(url_user),"%.120s",cred); snprintf(url_sen,sizeof(url_sen),"%.120s",dp+1); }
                    else snprintf(url_user,sizeof(url_user),"%.120s",cred);
                    hostini = arroba + 1;
                    user = url_user; senha = url_sen;
                }
                const char *barra = strchr(hostini, '/');
                const char *portadp = strchr(hostini, ':');
                size_t hl = barra ? (size_t)(barra - hostini) : strlen(hostini);
                if (portadp && (!barra || portadp < barra)) {
                    hl = (size_t)(portadp - hostini);
                    url_porta = atoi(portadp + 1); porta = url_porta;
                }
                if (hl > 255) hl = 255;
                memcpy(url_host, hostini, hl); url_host[hl] = 0; host = url_host;
                if (barra) { snprintf(url_db, sizeof(url_db), "%s", barra + 1); db = url_db; }
            }
        }
    }

    /* mongo tem modelo próprio (coleções, não cursor SQL) */
    { char low[32]; minusculo(driver, low, sizeof(low));
      if (!strcmp(low,"mongo")||!strcmp(low,"mongodb")||!strcmp(low,"mongodb+srv"))
          return ps_mongo_connect(vm, host, porta, user, senha, db, url, out); }

    PSDbDriver drv;
    if (db_resolve_driver(driver, &drv) != 0)
        BERRO(vm, "TypeError", "driver desconhecido: %s", driver);
    /* no SQLite o banco é um ARQUIVO, e o nome dele vem de um destes três */
    if (drv == PS_DB_SQLITE) {
        static const char *const ROTULO[] = {
            "o caminho do database=", "o caminho do base=", "o caminho do url=" };
        for (int i = 5; i <= 7; i++)
            if (n > i && EH_STRING(args[i]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[i]), ROTULO[i - 5]) != 0)
                return -1;
    }

    char odbc_cs[1024];
    if (drv == PS_DB_MSSQL) {
        /* monta o connection string do SQL Server, como o psodbc_lib faz.
         * Sem user/senha usa autenticação integrada. */
        /* a porta é decidida UMA vez: sem `port` saía "SERVER=localhost1433"
         * (separador vazio + 1433 colado), um host que não existe */
        int p = porta ? porta : 1433;
        int off = snprintf(odbc_cs, sizeof(odbc_cs),
                           "DRIVER={ODBC Driver 18 for SQL Server};SERVER=%s,%d;DATABASE=%s;",
                           host && host[0] ? host : "localhost", p, db);
        if (user && user[0])
            off += snprintf(odbc_cs+off, sizeof(odbc_cs)-off, "UID=%s;PWD=%s;", user, senha ? senha : "");
        else
            off += snprintf(odbc_cs+off, sizeof(odbc_cs)-off, "Trusted_Connection=yes;");
        snprintf(odbc_cs+off, sizeof(odbc_cs)-off, "TrustServerCertificate=yes;");
        base = odbc_cs;
    }

    char erro[512];
    DbConnArgs dca = { drv, host, porta, user, senha, db[0] ? db : base, base,
                       erro, sizeof(erro), NULL };
    /* SQLite abre na hora (arquivo local); rede (postgres/mysql/mssql) faz
     * handshake bloqueante -> offload pra thread, a fibra cede. */
    if (drv == PS_DB_SQLITE) db_conn_offload(&dca);
    else                     ps_vm_fib_offload(vm, db_conn_offload, &dca);
    PSDbConn *c = dca.out;
    if (!c) {
        snprintf(vm->erro, sizeof(vm->erro), "%.200s", erro);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo),
                 strstr(erro, "conexão") ? "NetworkError" : "DatabaseError");
        return -1;
    }
    PSDbConexao *o = novo_dbconn(vm, c, drv);
    if (!o) { ps_db_solta(c); BERRO(vm, "MemoryError", "sem memoria"); }
    *out = MK_OBJ(o);
    return 0;
}

/* query(base, cmd, table) — só sqlite. cmd null -> DbConnection; senão executa
 * e devolve lista de dicts (SELECT) ou Null. */
int mod_db_query(VM *vm, Value *args, int n, Value *out)
{
    const char *base = (n > 0 && EH_STRING(args[0])) ? COMO_STRING(args[0])->chars : "";
    if (n > 0 && EH_STRING(args[0]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o caminho") != 0)
        return -1;
    int tem_cmd = (n > 1) && args[1].t != V_NULL && args[1].t != V_UNSET;
    char erro[512];
    PSDbConn *c = ps_db_conecta(PS_DB_SQLITE, "", 0, "", "", base, base, erro, sizeof(erro));
    if (!c) { snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"DatabaseError"); return -1; }

    if (!tem_cmd) {
        PSDbConexao *o = novo_dbconn(vm, c, PS_DB_SQLITE);
        if (!o) { ps_db_solta(c); BERRO(vm, "MemoryError", "sem memoria"); }
        *out = MK_OBJ(o);
        return 0;
    }
    /* cmd = str ou a tupla (sql, params); substitui @t por table */
    PSString *cmd_s = NULL;
    Value params_v = MK_NULL();
    if (EH_STRING(args[1])) {
        cmd_s = COMO_STRING(args[1]);
    } else if (EH_SEQ(args[1]) && COMO_LIST(args[1])->len == 2
               && EH_STRING(COMO_LIST(args[1])->itens[0])) {
        cmd_s = COMO_STRING(COMO_LIST(args[1])->itens[0]);
        params_v = COMO_LIST(args[1])->itens[1];
    } else {
        ps_db_solta(c);
        BERRO(vm, "TypeError", "query() argument 2 must be str or (sql, params), not %s",
              ps_vm_nome_do_tipo_valor(args[1]));
    }
    PSString *tab_s = (n > 2 && EH_STRING(args[2])) ? COMO_STRING(args[2]) : NULL;
    if (db_sql_sem_nul(vm, cmd_s->chars, cmd_s->len) != 0
            || (tab_s && db_sql_sem_nul(vm, tab_s->chars, tab_s->len) != 0)) {
        ps_db_solta(c);
        return -1;
    }
    /* O SQL inteiro, em memória do tamanho dele. Era um buffer fixo de 4.096
     * bytes, e o que passava era cortado calado: o `DELETE` com o `WHERE` depois
     * do corte apagava a tabela inteira (motor-4). */
    const char *cmd = cmd_s->chars;
    const char *tabela = tab_s ? tab_s->chars : "";
    const char *at = tabela[0] ? strstr(cmd, "@t") : NULL;
    size_t ncmd = (size_t)cmd_s->len, ntab = at ? (size_t)tab_s->len : 0;
    char *sql = malloc(ncmd + ntab + 1);
    if (!sql) { ps_db_solta(c); BERRO(vm, "MemoryError", "sem memoria"); }
    if (at) {
        size_t antes = (size_t)(at - cmd);
        memcpy(sql, cmd, antes);
        memcpy(sql + antes, tabela, ntab);
        memcpy(sql + antes + ntab, at + 2, ncmd - antes - 2 + 1);   /* com o NUL do fim */
    } else memcpy(sql, cmd, ncmd + 1);

    /* Os parâmetros da tupla viram texto antes de tocar o banco, como no
     * `DbCursor.execute`: o que falha aqui não deixa consulta pela metade. */
    int np = 0;
    char *tipos_p = NULL;
    char **pars = NULL;
    int *lens = NULL;
    if (params_v.t != V_NULL && params_v.t != V_UNSET) {
        if (!EH_SEQ(params_v)) {
            free(sql); ps_db_solta(c);
            BERRO(vm, "TypeError", "parameters are of unsupported type");
        }
        if (db_params_txt(vm, params_v, &pars, &lens, &tipos_p, &np) != 0) {
            free(sql); ps_db_solta(c); return -1;
        }
    }
    PSDbRes res; char tp[64];
    int rq = ps_db_exec(c, sql, (const char **)pars, lens, tipos_p, np,
                        &res, erro, sizeof(erro), tp, sizeof(tp));
    free(sql);
    free(tipos_p); free(lens);
    if (rq != 0) {
        db_params_libera(pars, np);
        ps_db_solta(c);
        snprintf(vm->erro,sizeof(vm->erro),"%.200s",erro); snprintf(vm->erro_tipo,sizeof(vm->erro_tipo),"%.60s",tp);
        return -1;
    }
    db_params_libera(pars, np);
    /* SELECT sem linhas -> Null; com linhas -> lista de dicts; DML -> Null */
    int eh_select = res.tem_result;
    if (!eh_select || res.nlinhas == 0) {
        ps_db_res_libera(&res); ps_db_solta(c);
        *out = MK_NULL();
        return 0;
    }
    PSList *l = ps_vm_lista_com_cap(vm, res.nlinhas, OBJ_LIST);
    if (!l) { ps_db_res_libera(&res); ps_db_solta(c); BERRO(vm, "MemoryError", "sem memoria"); }
    *out = MK_OBJ(l);
    if (ps_vm_fixa_raiz(vm, *out) != 0) { ps_db_res_libera(&res); ps_db_solta(c); BERRO(vm, "RuntimeError", "estouro"); }
    for (int i = 0; i < res.nlinhas; i++) {
        Value dv;
        if (db_linha_dict(vm, &res, i, &dv) != 0) { vm->sp--; ps_db_res_libera(&res); ps_db_solta(c); BERRO(vm, "MemoryError", "sem memoria"); }
        if (l->len >= l->cap && ps_vm_cresce_lista(vm, l) != 0) { vm->sp--; ps_db_res_libera(&res); ps_db_solta(c); BERRO(vm, "MemoryError", "sem memoria"); }
        l->itens[l->len++] = dv;
    }
    vm->sp--;
    ps_db_res_libera(&res);
    ps_db_solta(c);
    return 0;
}

void ps_db_fin_conn(VM *vm, Obj *o) {
    PSDbConexao *cn = (PSDbConexao *)o;
    if (!cn->fechado && cn->conn) ps_db_solta(cn->conn);
    else free(cn->conn);
    vm->alocado -= sizeof(PSDbConexao);
}
void ps_db_fin_cur(VM *vm, Obj *o) {
    ps_db_res_libera(&((PSDbCursor *)o)->res);
    vm->alocado -= sizeof(PSDbCursor);
}
const MembroMod MOD_PSODBC[] = {
    { "connect", mod_db_connect, 0, "driver=Null,host=Null,port=Null,user=Null,password=Null,database=Null,base=Null,url=Null" },
    { "query", mod_db_query, 0, "base=Null,cmd=Null,table=Null" },
};
/* As tabelas de métodos. `extern` no header com o tamanho NO declarador
 * (`[3]`/`[5]`): o `sizeof` funciona no núcleo e o compilador recusa aqui um
 * array com outra contagem. A ordem delas é o índice que TABELAS[]/
 * TAM_TABELA[] de jinga_vm.c leem — não muda sem mudar lá. */
const MetodoNat METODOS_DBCUR[5] = {
    { "execute", met_dbcur_execute, "sql,params=()" }, { "fetchall", met_dbcur_fetchall, NULL },
    { "fetchone", met_dbcur_fetchone, NULL }, { "fetchmany", met_dbcur_fetchmany, "size=1" },
    { "close", met_dbcur_close, NULL },
};
const MetodoNat METODOS_DBCONN[3] = {
    { "cursor", met_dbconn_cursor, NULL }, { "commit", met_dbconn_commit, NULL },
    { "close", met_dbconn_close, NULL },
};
