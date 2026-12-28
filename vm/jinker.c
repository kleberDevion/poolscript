/*
 * vm/jinker.c — o driver do modulo `jinker`: objetos, rotas, respostas,
 * uploads, arquivos estaticos e o loop HTTP.
 *
 * Fase 4 do PLANO-VM-MODULAR.md: este codigo morava em `jinga_vm.c` e veio
 * para ca como MOVIMENTO — nenhuma linha de logica mudou. O pool de fibras e
 * o escalonador async moram em vm/vm_async.c desde a Fase 6a; ps_vm_jk_str_val
 * continua no nucleo.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include "ps_win.h"
#include "jinga_vm_interno.h"
#include "helpers/ps_helper.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#if !defined(_WIN32)
#include <strings.h>
#include <sys/wait.h>
#endif

#define MERRO        PS_VM_BERRO
#define BERRO        PS_VM_BERRO
#define ARGS_MET     PS_VM_ARGS_MET
#define INTEIRO_OU_ERRO PS_VM_INTEIRO_OU_ERRO
#define EXIGE_ARGS(vm, nome, quant) do { \
    if (n != (quant)) return ps_vm_erro_aridade(vm, (nome), (quant), (quant), n); \
} while (0)
#define CAMINHO_SEM_NUL(vm, s, oque) ps_vm_sem_byte_nulo((vm), (s), (oque), "nome de arquivo")
#define dict_get              ps_vm_dict_get
#define chama_valor_modo      ps_vm_chama_valor_modo
#define jk_str_val            ps_vm_jk_str_val
#define cria_pais             ps_vm_cria_pais
#define nova_seq              ps_vm_nova_seq
#define dict_limpa            ps_vm_dict_limpa
#define gc_coleta             ps_vm_gc_coleta
#define par_nome_tam          ps_vm_par_nome_tam
#define lista_push            ps_vm_lista_push
#define dentro_da_raiz        ps_vm_dentro_da_raiz
#define json_escreve_ou_erro  ps_vm_json_escreve_ou_erro
#define model_valida_detalhe  ps_vm_model_valida_detalhe
#define acha_em               ps_vm_acha_em
#define os_procura            ps_vm_os_procura
#define g_fibs                ps_vm_fibs
#define g_nfibs               ps_vm_nfibs
#define g_jk_epfd             ps_vm_jk_epfd
#define fib_pega              ps_vm_fib_pega_jinker
#define fib_resume            ps_vm_fib_resume
#define fib_libera            ps_vm_fib_libera
#define jk_req_corrente       ps_jk_req_corrente
#define jk_chamavel_de        ps_jk_chamavel_de
#define jk_chamavel_do_tipo   ps_jk_chamavel_do_tipo
#define jk_chama_obj          ps_jk_chama_obj

/* ENTERRO ADIADO do que o epoll aponta.
 *
 * `epoll_wait` devolve um LOTE de eventos. Tirar um fd do epoll (EPOLL_CTL_DEL)
 * não apaga os eventos desse lote que já estão na mão: se o objeto apontado por
 * `data.ptr` for liberado enquanto o laço ainda percorre o lote, o próximo
 * evento da MESMA volta lê memória liberada. Medido com ASan: uma conexão
 * fechada dentro do atendimento de um evento derrubava o servidor inteiro no
 * evento seguinte, com `heap-use-after-free` na leitura do `tipo`
 * (`jk_app_run`) — falha intermitente, porque só acontece quando duas coisas
 * caem no mesmo lote.
 *
 * Então quem morre é MARCADO (`tipo = EPW_MORTO`, e o laço pula) e só é
 * liberado no fim da volta, quando nenhum evento daquele lote pode mais
 * alcançá-lo. Vale pro `HttpConn`, que é `data.ptr` e era liberado na hora. */
static void **g_ep_mortos = NULL;
static int    g_n_ep_mortos = 0, g_cap_ep_mortos = 0;

static void ep_morre(void *p)
{
    if (!p) return;
    if (g_n_ep_mortos == g_cap_ep_mortos) {
        int nc = g_cap_ep_mortos ? g_cap_ep_mortos * 2 : 16;
        void **nv = realloc(g_ep_mortos, sizeof(void *) * (size_t)nc);
        /* sem memória pra anotar: VAZA em vez de liberar. Um bloco perdido é
         * caro; liberar aqui é o defeito que este mecanismo existe pra evitar. */
        if (!nv) return;
        g_ep_mortos = nv; g_cap_ep_mortos = nc;
    }
    g_ep_mortos[g_n_ep_mortos++] = p;
}

/* Fim da volta do laço: agora o lote de eventos acabou e ninguém mais aponta
 * pros mortos. */
static void ep_enterra(void)
{
    for (int i = 0; i < g_n_ep_mortos; i++) free(g_ep_mortos[i]);
    g_n_ep_mortos = 0;
}


void ps_jk_fin_jinker(VM *vm, Obj *o) {
    PSJinker *j = (PSJinker *)o;
    for (int i = 0; i < j->nrotas; i++) {
        free(j->rotas[i].path);
        for (int k = 0; k < j->rotas[i].nmetodos; k++) free(j->rotas[i].metodos[k]);
        free(j->rotas[i].metodos);
        for (int k = 0; k < j->rotas[i].nauth; k++) free(j->rotas[i].auth[k]);
        free(j->rotas[i].auth);
    }
    free(j->rotas);
    for (int i = 0; i < j->nhits; i++) free(j->hits[i].ts);
    free(j->hits);
    free(j->bans);
    free(j->nome); free(j->static_folder); free(j->static_url); free(j->route_prefix); free(j->cert); free(j->key); free(j->servidor);
    vm->alocado -= sizeof(PSJinker);
}
void ps_jk_fin_jcors(VM *vm, Obj *o) {
    PSJCors *c = (PSJCors *)o;
    for (int i = 0; i < c->nmetodos; i++) free(c->metodos[i]);
    free(c->metodos);
    for (int i = 0; i < c->norigens; i++) free(c->origens[i]);
    free(c->origens);
    vm->alocado -= sizeof(PSJCors);
}
void ps_jk_fin_jreg(VM *vm, Obj *o) {
    PSJReg *r = (PSJReg *)o;
    free(r->path);
    for (int i = 0; i < r->nmetodos; i++) free(r->metodos[i]);
    free(r->metodos);
    for (int i = 0; i < r->nauth; i++) free(r->auth[i]);
    free(r->auth);
    vm->alocado -= sizeof(PSJReg);
}
void ps_jk_fin_jresp(VM *vm, Obj *o) { (void)o; vm->alocado -= sizeof(PSJResp); }
void ps_jk_fin_jreq(VM *vm, Obj *o) {
    free(((PSJReq *)o)->path);
    vm->alocado -= sizeof(PSJReq);
}
void ps_jk_fin_jproxy(VM *vm, Obj *o) { (void)o; vm->alocado -= sizeof(PSJProxy); }
void ps_jk_fin_jupload(VM *vm, Obj *o) {
    PSJUpload *u = (PSJUpload *)o;
    free(u->nome); free(u->ctype); free(u->ext);
    vm->alocado -= sizeof(PSJUpload);
}

/* jinker — implementações mais adiante, junto do servidor */
static int met_jk_route(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jk_get(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jk_post(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jk_put(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jk_patch(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jk_delete(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jk_middleware(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jcors_options(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jcors_origins(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jcors_permiser(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jcors_local(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jreg_register(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jresp_send(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jresp_html(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jresp_json(VM *vm, Value alvo, Value *args, int n, Value *out);
int ps_jk_met_jresp_status(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jresp_header(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_get_json(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_query(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_get(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_text(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_path_param(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_header(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_cookie(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jresp_cookie(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_file(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jpx_files(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jup_save(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_jup_bytes(VM *vm, Value alvo, Value *args, int n, Value *out);

/* Os atalhos NÃO têm `methods`: o método é o nome do membro. */
const MetodoNat METODOS_JINKER[] = {
    { "route", met_jk_route, "path,methods=Null,auth=Null,middleware=Null,model=Null" },
    { "get", met_jk_get, "path,auth=Null,middleware=Null,model=Null" },
    { "post", met_jk_post, "path,auth=Null,middleware=Null,model=Null" },
    { "put", met_jk_put, "path,auth=Null,middleware=Null,model=Null" },
    { "patch", met_jk_patch, "path,auth=Null,middleware=Null,model=Null" },
    { "delete", met_jk_delete, "path,auth=Null,middleware=Null,model=Null" },
    { "middleware", met_jk_middleware, NULL },
};
const MetodoNat METODOS_JCORS[] = {
    { "options", met_jcors_options, "subset=Null" },
    { "origins", met_jcors_origins, NULL },
    { "permiser", met_jcors_permiser, NULL },
    { "local", met_jcors_local, NULL },
};
const MetodoNat METODOS_JREG[] = {
    { "register", met_jreg_register, "handler" },
};
const MetodoNat METODOS_JRESP[] = {
    { "send", met_jresp_send, "text,status=Null,content_type=Null" },
    { "html", met_jresp_html, "text,status=Null" },
    { "json", met_jresp_json, "data,status=Null" },
    { "status", ps_jk_met_jresp_status, "code" },
    { "header", met_jresp_header, "key,value" },
    { "cookie", met_jresp_cookie,
      "nome,valor,path=\"/\",max_age=Null,httponly=True,secure=False,samesite=\"Lax\",domain=Null" },
};
const MetodoNat METODOS_JPROXY[] = {
    { "get_json", met_jpx_get_json, NULL },
    { "json", met_jpx_get_json, NULL },       /* alias, como no proxy */
    { "query", met_jpx_query, "key=Null" },
    { "get", met_jpx_get, "key" },
    { "text", met_jpx_text, NULL },
    { "path_param", met_jpx_path_param, "key" },
    { "header", met_jpx_header, "key" },
    { "cookie", met_jpx_cookie, "nome" },
    { "file", met_jpx_file, "field,allowed=Null" },
    { "files", met_jpx_files, "field,allowed=Null" },
};
const MetodoNat METODOS_JUPLOAD[] = {
    { "save", met_jup_save, "destino" },
    { "move", met_jup_save, "destino" },      /* alias de save */
    { "bytes", met_jup_bytes, NULL },
};



static int jk_dict_set_str(VM *vm, PSDict *d, const char *chave, Value v)
{
    PSString *k = ps_vm_nova_string(vm, chave, (int)strlen(chave));
    if (!k) return -1;
    Value kv = MK_OBJ(k);
    return ps_vm_dict_set(vm, d, &kv, &v);
}

/* copia uma lista de strings do .pr (pra maiúsculas se `upper`) */
static char **jk_strvec(Value v, int upper, int *nout)
{
    *nout = 0;
    if (!EH_SEQ(v)) return NULL;
    PSList *l = COMO_LIST(v);
    if (l->len == 0) return NULL;
    char **r = calloc((size_t)l->len, sizeof(char *));
    if (!r) return NULL;
    int k = 0;
    for (int i = 0; i < l->len; i++) {
        if (!EH_STRING(l->itens[i])) continue;
        char *s = strdup(COMO_STRING(l->itens[i])->chars);
        if (!s) continue;
        if (upper) for (char *p = s; *p; p++) *p = (char)toupper((unsigned char)*p);
        /* rstrip '/' pra origens (upper=0 nas origens, mas o rstrip é inócuo
         * pros métodos, que nunca têm barra) */
        if (!upper) { size_t n2 = strlen(s); while (n2 && s[n2-1]=='/') s[--n2]='\0'; }
        r[k++] = s;
    }
    *nout = k;
    return r;
}

/* ── singletons ─────────────────────────────────────────────────────────── */
/* Uma config de cors com os padrões: GET/POST/PUT/PATCH/DELETE, origens
 * vazias = permite tudo. Serve pro singleton e pra config de cada app. */
static Value jk_cors_nova(VM *vm)
{
    PSJCors *c = calloc(1, sizeof(PSJCors));
    if (!c) return MK_NULL();
    c->obj.type = OBJ_JCORS; c->obj.marked = 0;
    c->obj.next = vm->objetos; vm->objetos = (Obj *)c;
    static const char *DEF[] = { "GET","POST","PUT","PATCH","DELETE" };
    /* O contador só existe se o vetor existir. Com o `calloc` falhando, o
      * `if (c->metodos)` seguia em frente deixando `nmetodos = 5` e `metodos`
      * NULL — e quem estoura é o finalizador, longe daqui. */
    c->metodos = calloc(5, sizeof(char *));
    if (c->metodos) {
        for (int i = 0; i < 5; i++) c->metodos[i] = strdup(DEF[i]);
        c->nmetodos = 5;
    }
    c->origens = NULL; c->norigens = 0;
    c->local = 1;
    vm->alocado += sizeof(PSJCors);
    return MK_OBJ(c);
}
static Value jk_cors_singleton(VM *vm)
{
    if (EH_JCORS(vm->jk_cors)) return vm->jk_cors;
    vm->jk_cors = jk_cors_nova(vm);
    return vm->jk_cors;
}
/* A config que vale pra ESTE app: a de `cors(app, ...)`, ou o singleton
 * (app nunca configurado = os padrões, sem restrição). */
static Value jk_cors_do_app(VM *vm, Value app)
{
    if (EH_JINKER(app) && EH_JCORS(COMO_JINKER(app)->cors)) return COMO_JINKER(app)->cors;
    return jk_cors_singleton(vm);
}
/* Cópia funda de um vetor de strings (pro singleton espelhar a config do app). */
static char **jk_strdup_vec(char **v, int n)
{
    if (n <= 0) return NULL;
    char **c = calloc((size_t)n, sizeof(char *));
    if (!c) return NULL;
    for (int i = 0; i < n; i++) c[i] = strdup(v[i] ? v[i] : "");
    return c;
}
static Value jk_proxy_singleton(VM *vm)
{
    if (EH_JPROXY(vm->jk_proxy)) return vm->jk_proxy;
    PSJProxy *p = calloc(1, sizeof(PSJProxy));
    if (!p) return MK_NULL();
    p->obj.type = OBJ_JPROXY; p->obj.marked = 0;
    p->obj.next = vm->objetos; vm->objetos = (Obj *)p;
    vm->alocado += sizeof(PSJProxy);
    vm->jk_proxy = MK_OBJ(p);
    return vm->jk_proxy;
}

/* módulo: cors (membro-valor) */
static int mod_jk_cors(VM *vm, Value *args, int n, Value *out)
{
    (void)args; (void)n;
    *out = jk_cors_singleton(vm);
    if (!EH_JCORS(*out)) BERRO(vm, "MemoryError", "sem memoria");
    return 0;
}
/* módulo: request (membro-valor) — o proxy global */
static int mod_jk_request(VM *vm, Value *args, int n, Value *out)
{
    (void)args; (void)n;
    *out = jk_proxy_singleton(vm);
    if (!EH_JPROXY(*out)) BERRO(vm, "MemoryError", "sem memoria");
    return 0;
}

/* cors(*apps, options=, origins=, permiser=, local=) — chamado como objeto.
 *
 * O primeiro argumento é o SERVIDOR (a instância do Jinker), e pode ser mais
 * de um: os posicionais chegam empacotados numa tup em args[0]
 * (jk_empacota_estrela, pela lista "*apps,options,origins,permiser,local").
 * Antes a lista era "options,origins,permiser", posicional:
 * `cors(http, origins=...)` punha o app em `options` — não é lista, era
 * ignorado, e configurava nada.
 *
 * `local=False` é o modo estrito: só a lista de `origins` vale — origem local
 * não passa por fora dela e pedido SEM `Origin` é recusado. O padrão
 * (`local=True`) é o de sempre: local passa, ferramenta sem `Origin` passa.
 *
 * Cada chamada cria UMA config e a guarda em cada app dado (`j->cors`); é
 * ela que o registro de rota e o preflight leem. O
 * singleton — o objeto que se importa e que tem `.options()`/`.origins()`/
 * `.local()` — espelha a config da última chamada, pra esses helpers
 * seguirem respondendo o configurado. */
static int jcors_call(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    Value apps = (n >= 1) ? args[0] : MK_UNSET();
    int napps = (apps.t == V_OBJ && EH_TUPLA(apps)) ? COMO_LIST(apps)->len : 0;
    if (napps == 0)
        MERRO(vm, "TypeError", "cors() precisa do servidor como primeiro argumento: cors(app, origins=[...])");
    for (int i = 0; i < napps; i++)
        if (!EH_JINKER(COMO_LIST(apps)->itens[i]))
            MERRO(vm, "TypeError", "cors() argument %d must be Jinker, not %s",
                  i + 1, ps_vm_nome_do_tipo_valor(COMO_LIST(apps)->itens[i]));
    /* O tipo de cada argumento já vem conferido pela linha do `cors` em
     * JK_CHAMAVEIS (options e origins: lista, tup ou Null; local: bool). Os
     * ITENS de options e origins são texto: o que não era saía da lista
     * calado, e a origem escrita errado deixava o servidor aberto (jinker-14).
     * Conferido ANTES de criar a config, pra não deixar raiz fixada. */
    for (int a = 1; a <= 2 && a < n; a++) {
        if (!EH_SEQ(args[a])) continue;
        PSList *l = COMO_LIST(args[a]);
        for (int i = 0; i < l->len; i++)
            if (!EH_STRING(l->itens[i]))
                MERRO(vm, "TypeError", "cors() argument '%s' item %d must be str, not %s",
                      a == 1 ? "options" : "origins", i, ps_vm_nome_do_tipo_valor(l->itens[i]));
    }
    int local = (n >= 5 && args[4].t == V_BOOL) ? (args[4].as.b ? 1 : 0) : 1;

    Value nova = jk_cors_nova(vm);
    if (!EH_JCORS(nova)) MERRO(vm, "MemoryError", "sem memoria");
    if (ps_vm_fixa_raiz(vm, nova) != 0) MERRO(vm, "RuntimeError", "estouro da pilha");
    PSJCors *c = COMO_JCORS(nova);
    /* args na ordem da lista; UNSET = ausente. Lista que não virou vetor
     * inteiro é falta de memória: tratada como "sem lista", ela liberava
     * tudo. */
    if (n >= 2 && EH_SEQ(args[1])) {
        for (int i = 0; i < c->nmetodos; i++) free(c->metodos[i]);
        free(c->metodos);
        c->metodos = jk_strvec(args[1], 1, &c->nmetodos);
        if (c->nmetodos != COMO_LIST(args[1])->len) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
    }
    if (n >= 3 && EH_SEQ(args[2])) {
        for (int i = 0; i < c->norigens; i++) free(c->origens[i]);
        free(c->origens);
        c->origens = jk_strvec(args[2], 0, &c->norigens);
        if (c->norigens != COMO_LIST(args[2])->len) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
    }
    /* permiser (args[3]) é legado — ignorado, como no wrapper */
    c->local = local;
    for (int i = 0; i < napps; i++) COMO_JINKER(COMO_LIST(apps)->itens[i])->cors = nova;

    /* o singleton espelha a última config */
    PSJCors *s = COMO_JCORS(alvo);
    if (s != c) {
        for (int i = 0; i < s->nmetodos; i++) free(s->metodos[i]);
        free(s->metodos);
        for (int i = 0; i < s->norigens; i++) free(s->origens[i]);
        free(s->origens);
        s->metodos = jk_strdup_vec(c->metodos, c->nmetodos); s->nmetodos = s->metodos ? c->nmetodos : 0;
        s->origens = jk_strdup_vec(c->origens, c->norigens); s->norigens = s->origens ? c->norigens : 0;
        s->local = c->local;
    }
    vm->sp--;
    *out = alvo;
    return 0;
}

/* Lista de parâmetros que começa com `*` (`"*apps,options,..."`): TODOS os
 * posicionais viram uma tup em pos[0], e os nomeados seguem mapeando pelo
 * índice do nome na lista (options=1, origins=2, ...). É o `*args` das
 * functs, pra objeto chamável nativo. Devolve 1 se empacotou (e `raiz` recebe
 * a tup, que o chamador fixa na pilha durante a chamada), 0 se a lista não
 * tem estrela, -1 sem memória. */
static int jk_empacota_estrela(VM *vm, const char *lista, Value *pos, int npos, int *usados, Value *raiz)
{
    if (!lista || lista[0] != '*') return 0;
    PSList *tp = nova_seq(vm, npos > 0 ? npos : 0, OBJ_TUPLE);
    if (!tp) return -1;
    for (int k = 0; k < npos; k++) tp->itens[k] = pos[k];
    tp->len = npos;
    for (int k = 1; k < npos; k++) pos[k] = MK_UNSET();
    pos[0] = MK_OBJ(tp);
    *raiz = pos[0];
    *usados = 1;
    return 1;
}
static int met_jcors_options(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    PSJCors *c = COMO_JCORS(alvo);
    if (n > 1) return ps_vm_erro_aridade(vm, "options", 0, 1, n);
    PSList *l = ps_vm_lista_com_cap(vm, 4, OBJ_LIST);
    if (!l) MERRO(vm, "MemoryError", "sem memoria");
    Value lv = MK_OBJ(l);
    if (ps_vm_fixa_raiz(vm, lv) != 0) MERRO(vm, "RuntimeError", "estouro da pilha");
    if (n == 1 && EH_SEQ(args[0])) {
        /* filtra/sobrescreve pro subset, em maiúsculas */
        PSList *sub = COMO_LIST(args[0]);
        for (int i = 0; i < sub->len; i++) {
            if (!EH_STRING(sub->itens[i])) continue;
            char up[64]; snprintf(up, sizeof(up), "%s", COMO_STRING(sub->itens[i])->chars);
            for (char *p = up; *p; p++) *p = (char)toupper((unsigned char)*p);
            Value v = jk_str_val(vm, up);
            if (lista_push(vm, l, v) != 0) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
        }
    } else {
        for (int i = 0; i < c->nmetodos; i++) {
            Value v = jk_str_val(vm, c->metodos[i]);
            if (lista_push(vm, l, v) != 0) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
        }
    }
    vm->sp--;
    *out = lv;
    return 0;
}
static int jk_origens_lista(VM *vm, Value alvo, Value *out)
{
    PSJCors *c = COMO_JCORS(alvo);
    PSList *l = ps_vm_lista_com_cap(vm, 4, OBJ_LIST);
    if (!l) MERRO(vm, "MemoryError", "sem memoria");
    Value lv = MK_OBJ(l);
    if (ps_vm_fixa_raiz(vm, lv) != 0) MERRO(vm, "RuntimeError", "estouro da pilha");
    for (int i = 0; i < c->norigens; i++) {
        Value v = jk_str_val(vm, c->origens[i]);
        if (lista_push(vm, l, v) != 0) { vm->sp--; MERRO(vm, "MemoryError", "sem memoria"); }
    }
    vm->sp--;
    *out = lv;
    return 0;
}
static int met_jcors_origins(VM *vm, Value alvo, Value *args, int n, Value *out)
{ (void)args; (void)n; return jk_origens_lista(vm, alvo, out); }
static int met_jcors_permiser(VM *vm, Value alvo, Value *args, int n, Value *out)
{ (void)args; (void)n; return jk_origens_lista(vm, alvo, out); }
/* cors.local() -> bool: False = modo estrito (`cors(app, ..., local=False)`) */
static int met_jcors_local(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    *out = MK_BOOL(COMO_JCORS(alvo)->local != 0);
    return 0;
}

/* ── JinkerResponse ─────────────────────────────────────────────────────── */
static PSJResp *jk_novo_resp(VM *vm)
{
    PSJResp *r = calloc(1, sizeof(PSJResp));
    if (!r) return NULL;
    r->obj.type = OBJ_JRESP; r->obj.marked = 0;
    r->obj.next = vm->objetos; vm->objetos = (Obj *)r;
    r->status = 200;
    r->corpo = jk_str_val(vm, "");
    snprintf(r->ctype, sizeof(r->ctype), "text/plain; charset=utf-8");
    r->headers = MK_NULL();
    r->cookies = MK_NULL();
    vm->alocado += sizeof(PSJResp);
    return r;
}
static int mod_jk_new_response(VM *vm, Value *args, int n, Value *out)
{
    (void)args; (void)n;
    PSJResp *r = jk_novo_resp(vm);
    if (!r) BERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(r);
    return 0;
}
/* O código HTTP de `v`: inteiro de 100 a 999, os três dígitos da linha de
 * status. A regra do `.status()`, do `status_code = N`, do `json(data,
 * status)`, do `send(texto, status)` e da tupla `(corpo, status)`; `quem`
 * abre a frase. O `(int)` cortava o número, e o texto ou o número fora da
 * faixa era ignorado calado no `json`, no `send` e na tupla: 99999 saía em
 * `HTTP/1.1 99999 Server Error`, que o cliente recusa (jinker-12). */
static int jk_status_de(VM *vm, Value v, const char *quem, int *code)
{
    int64_t st;
    INTEIRO_OU_ERRO(vm, v, st);
    if (st < 100 || st > 999)
        MERRO(vm, "ValueError", "%s: codigo HTTP fora da faixa 100..999: %lld", quem, (long long)st);
    *code = (int)st;
    return 0;
}
/* `send(texto, status=Null, content_type=Null)` e `html(texto, status=Null)`.
 * O content-type é o que o chamador declara — o motor não adivinha tipo pelo
 * corpo (`"<h1>"` continua text/plain até alguém dizer que é text/html).
 * `send()` sem content_type e `html()` mantêm o padrão de cada um. */
static int jk_resp_texto_ctype(VM *vm, Value alvo, Value *args, int n, Value *out,
                               const char *nome, const char *padrao, int tem_ctype)
{
    int min = 1, max = tem_ctype ? 3 : 2;
    if (n < min || n > max) return ps_vm_erro_aridade(vm, nome, min, max, n);
    PSJResp *r = COMO_JRESP(alvo);
    /* Só mexe no status se ele veio no argumento: `status(418).send(x)`
     * perdia o 418 porque o send() reescrevia 200 por cima. O objeto já
     * nasce com 200, então não pôr nada aqui mantém o padrão. */
    int code = r->status;
    if (n >= 2 && args[1].t != V_NULL && args[1].t != V_UNSET
        && jk_status_de(vm, args[1], nome, &code) != 0) return -1;
    const char *ct = padrao;
    if (tem_ctype && n == 3 && args[2].t != V_NULL && args[2].t != V_UNSET) {
        if (!EH_STRING(args[2]))
            MERRO(vm, "TypeError", "send() argument 3 must be str, not %s",
                  ps_vm_nome_do_tipo_valor(args[2]));
        ct = COMO_STRING(args[2])->chars;
        if (!*ct) MERRO(vm, "ValueError", "send(): content_type vazio");
    }
    TXTBUF_AUTO t = {0};
    if (ps_vm_valor_para_texto(&t, &args[0], 0) != 0) { MERRO(vm, "MemoryError", "sem memoria"); }
    r->corpo = jk_str_val(vm, t.b ? t.b : "");
    r->status = code;
    snprintf(r->ctype, sizeof(r->ctype), "%s", ct);
    *out = alvo;
    return 0;
}
static int met_jresp_send(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    return jk_resp_texto_ctype(vm, alvo, args, n, out, "send()", "text/plain; charset=utf-8", 1);
}
static int met_jresp_html(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    return jk_resp_texto_ctype(vm, alvo, args, n, out, "html()", "text/html; charset=utf-8", 0);
}
static int met_jresp_json(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 1 || n > 2) return ps_vm_erro_aridade(vm, "json", 1, 2, n);
    PSJResp *r = COMO_JRESP(alvo);
    /* mesma coisa do send(): não reescrever o status que o status() pôs */
    int code = r->status;
    if (n == 2 && args[1].t != V_NULL && args[1].t != V_UNSET
        && jk_status_de(vm, args[1], "json()", &code) != 0) return -1;
    SBUF_AUTO b = {0};
    if (json_escreve_ou_erro(vm, &b, &args[0], 0) != 0) return -1;
    /* SBuf NÃO é NUL-terminado — sempre entregar com o TAMANHO, nunca como
     * C-string (mesma lição do bson do mongo) */
    PSString *cs = ps_vm_nova_string(vm, b.b ? b.b : "null", b.b ? b.n : 4);
    if (!cs) MERRO(vm, "MemoryError", "sem memoria");
    r->corpo = MK_OBJ(cs);
    r->status = code;
    snprintf(r->ctype, sizeof(r->ctype), "application/json; charset=utf-8");
    *out = alvo;
    return 0;
}
int ps_jk_met_jresp_status(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "status", 1);
    int code;
    if (jk_status_de(vm, args[0], "status()", &code) != 0) return -1;
    COMO_JRESP(alvo)->status = code;
    *out = alvo;
    return 0;
}
static int met_jresp_header(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "header", 2);
    if (!EH_STRING(args[0]))
        MERRO(vm, "TypeError", "header() argument 1 must be str, not %s",
              ps_vm_nome_do_tipo_valor(args[0]));
    if (!EH_STRING(args[1]))
        MERRO(vm, "TypeError", "header() argument 2 must be str, not %s",
              ps_vm_nome_do_tipo_valor(args[1]));
    PSJResp *r = COMO_JRESP(alvo);
    if (!EH_DICT(r->headers)) {
        PSDict *d = ps_vm_novo_dict(vm, 4);
        if (!d) MERRO(vm, "MemoryError", "sem memoria");
        r->headers = MK_OBJ(d);
    }
    if (ps_vm_dict_set(vm, COMO_DICT(r->headers), &args[0], &args[1]) != 0)
        MERRO(vm, "MemoryError", "sem memoria");
    *out = alvo;
    return 0;
}

/* ── cookie ───────────────────────────────────────────────────────────────
 *
 * POR QUE FALTAVA E POR QUE ISSO PESA: não havia uma ocorrência de "cookie" no
 * motor inteiro. É a feature mais usada de um framework web depois de rota —
 * sem ela, sessão, login e "lembrar de mim" se escrevem montando o cabeçalho
 * `Set-Cookie` na mão, com o escape e os atributos por conta de quem chama.
 *
 *     resp.cookie("sid", token, httponly=True, samesite="Lax", max_age=3600)
 *     request.cookie("sid")     ->  o valor, ou Null
 *
 * Os padrões são os SEGUROS, não os permissivos: `path="/"`, `httponly=True`,
 * `samesite="Lax"`. Cookie de sessão que nasce legível pelo script da página é XSS
 * virando roubo de sessão, e quem escreve `resp.cookie("sid", t)` sem pensar
 * nos atributos merece o padrão que não o machuca. `httponly=False` continua
 * disponível pra quem PRECISA ler no cliente.
 */
static int jk_cookie_valido(const char *s)
{
    /* CR/LF num cookie é injeção de cabeçalho: o valor fecharia a linha e
     * escreveria outra. Recusar é a única resposta certa. */
    for (const unsigned char *p = (const unsigned char *)s; *p; p++)
        if (*p == '\r' || *p == '\n' || *p < 0x20) return 0;
    return 1;
}

static int met_jresp_cookie(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 2 || n > 8) return ps_vm_erro_aridade(vm, "cookie", 2, 8, n);
    if (!EH_STRING(args[0]) || !EH_STRING(args[1]))
        MERRO(vm, "TypeError", "cookie() espera nome e valor em str");
    const char *nome  = COMO_STRING(args[0])->chars;
    const char *valor = COMO_STRING(args[1])->chars;
    if (!jk_cookie_valido(nome) || !jk_cookie_valido(valor))
        MERRO(vm, "ValueError", "cookie() nao aceita quebra de linha no nome nem no valor");

    const char *path = (n > 2 && EH_STRING(args[2])) ? COMO_STRING(args[2])->chars : "/";
    int64_t max_age = -1;               /* int64: o `long` do Windows tem 32 bits */
    if (n > 3 && args[3].t == V_INT) max_age = args[3].as.i;
    /* "não veio" tem que ser distinguido de "veio falso": a chamada por NOME
     * preenche os slots pulados com UNSET (`pos[k] = MK_UNSET()` no OP_CALL_KW),
     * e `ps_vm_truthy(UNSET)` é falso. Sem esta distinção, nomear `secure`,
     * `samesite` ou `domain` APAGAVA o `httponly=True` que o default promete —
     * medido: `.cookie("s","1", secure=True)` saía sem `HttpOnly`. O default
     * seguro virava permissivo em silêncio, que é o pior jeito de errar.
     * Os outros opcionais já se salvavam por checarem o TIPO (EH_STRING,
     * V_INT), que UNSET não passa; estes dois liam qualquer coisa. */
    #define VEIO(i)  ((n) > (i) && args[i].t != V_UNSET && args[i].t != V_NULL)
    int httponly = VEIO(4) ? ps_vm_truthy(&args[4]) : 1;
    int secure   = VEIO(5) ? ps_vm_truthy(&args[5]) : 0;
    #undef VEIO
    const char *samesite = (n > 6 && EH_STRING(args[6])) ? COMO_STRING(args[6])->chars : "Lax";
    const char *domain   = (n > 7 && EH_STRING(args[7])) ? COMO_STRING(args[7])->chars : NULL;
    if (!jk_cookie_valido(path) || !jk_cookie_valido(samesite)
        || (domain && !jk_cookie_valido(domain)))
        MERRO(vm, "ValueError", "cookie() nao aceita quebra de linha nos atributos");

    char linha[1024];
    int w = snprintf(linha, sizeof(linha), "%s=%s", nome, valor);
    if (w > 0 && (size_t)w < sizeof(linha) && path && *path)
        w += snprintf(linha + w, sizeof(linha) - (size_t)w, "; Path=%s", path);
    if (w > 0 && (size_t)w < sizeof(linha) && max_age >= 0)
        w += snprintf(linha + w, sizeof(linha) - (size_t)w, "; Max-Age=%lld", (long long)max_age);
    if (w > 0 && (size_t)w < sizeof(linha) && domain && *domain)
        w += snprintf(linha + w, sizeof(linha) - (size_t)w, "; Domain=%s", domain);
    if (w > 0 && (size_t)w < sizeof(linha) && samesite && *samesite)
        w += snprintf(linha + w, sizeof(linha) - (size_t)w, "; SameSite=%s", samesite);
    if (w > 0 && (size_t)w < sizeof(linha) && httponly)
        w += snprintf(linha + w, sizeof(linha) - (size_t)w, "; HttpOnly");
    if (w > 0 && (size_t)w < sizeof(linha) && secure)
        w += snprintf(linha + w, sizeof(linha) - (size_t)w, "; Secure");
    if (w < 0 || (size_t)w >= sizeof(linha))
        MERRO(vm, "ValueError", "cookie() ficou grande demais (limite 1023 bytes)");

    PSJResp *r = COMO_JRESP(alvo);
    if (!EH_SEQ(r->cookies)) {
        PSList *l = ps_vm_lista_com_cap(vm, 2, OBJ_LIST);
        if (!l) MERRO(vm, "MemoryError", "sem memoria");
        r->cookies = MK_OBJ(l);
    }
    PSString *s = ps_vm_nova_string(vm, linha, w);
    if (!s) MERRO(vm, "MemoryError", "sem memoria");
    if (lista_push(vm, COMO_LIST(r->cookies), MK_OBJ(s)) != 0)
        MERRO(vm, "MemoryError", "sem memoria");
    *out = alvo;                      /* encadeia, como os outros métodos */
    return 0;
}

/* jsonify(data) */
static int mod_jk_jsonify(VM *vm, Value *args, int n, Value *out)
{
    EXIGE_ARGS(vm, "jsonify", 1);
    PSJResp *r = jk_novo_resp(vm);
    if (!r) BERRO(vm, "MemoryError", "sem memoria");
    Value rv = MK_OBJ(r);
    if (ps_vm_fixa_raiz(vm, rv) != 0) BERRO(vm, "RuntimeError", "estouro da pilha");
    SBUF_AUTO b = {0};
    if (json_escreve_ou_erro(vm, &b, &args[0], 0) != 0) { vm->sp--; return -1; }
    /* SBuf sem NUL: entrega por tamanho */
    PSString *cs = ps_vm_nova_string(vm, b.b ? b.b : "null", b.b ? b.n : 4);
    if (!cs) { vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
    r->corpo = MK_OBJ(cs);
    snprintf(r->ctype, sizeof(r->ctype), "application/json; charset=utf-8");
    vm->sp--;
    *out = rv;
    return 0;
}

/* render(folder_or_file, file=Null) — serve arquivo estático com MIME */
static int mod_jk_render(VM *vm, Value *args, int n, Value *out)
{
    if (n < 1 || n > 2) return ps_vm_erro_aridade(vm, "render", 1, 2, n);
    if (!EH_STRING(args[0])) BERRO(vm, "TypeError", "render() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    /* antes da busca: a falha dela vira "não achado" e calaria este erro */
    if (CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o caminho") != 0) return -1;
    if (n == 2 && EH_STRING(args[1]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[1]), "o arquivo") != 0)
        return -1;
    PSJResp *r = jk_novo_resp(vm);
    if (!r) BERRO(vm, "MemoryError", "sem memoria");
    Value rv = MK_OBJ(r);
    if (ps_vm_fixa_raiz(vm, rv) != 0) BERRO(vm, "RuntimeError", "estouro da pilha");

    /* resolve o caminho via a mesma busca do os (script dir + cwd, recursivo) */
    char achado[PS_CAMINHO_MAX]; int ok = 0;
    if (n == 2 && EH_STRING(args[1])) {
        /* folder + file: confina file DENTRO da pasta base, bloqueia traversal */
        Value ap = args[0];
        char base[PS_CAMINHO_MAX];
        int achou_base = 0;
        if (vm->dir_script[0] && acha_em(vm->dir_script, COMO_STRING(ap)->chars, 1, base, sizeof(base), 0) == 0) achou_base = 1;
        else { char cwd[PS_CAMINHO_MAX]; if (getcwd(cwd, sizeof(cwd)) && acha_em(cwd, COMO_STRING(ap)->chars, 1, base, sizeof(base), 0) == 0) achou_base = 1; }
        if (achou_base) {
            /* cortado, o candidato seria OUTRO arquivo da pasta */
            char cand[PS_CAMINHO_MAX];
            char resolv[PS_CAMINHO_MAX];
            if (ps_vm_junta_caminho(cand, sizeof(cand), base, COMO_STRING(args[1])->chars) == 0
                    && realpath(cand, resolv) && dentro_da_raiz(base, resolv) >= 0) {
                struct stat st;
                if (stat(resolv, &st) == 0 && S_ISREG(st.st_mode)) {
                    snprintf(achado, sizeof(achado), "%s", resolv); ok = 1;
                }
            }
        }
    } else {
        Value um[1] = { args[0] };
        Value cam;
        if (os_procura(vm, um, 1, &cam, 0, "render") == 0) {
            snprintf(achado, sizeof(achado), "%s", COMO_STRING(cam)->chars); ok = 1;
        } else { vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0'; }
    }

    if (!ok) {
        /* Na forma `render(pasta, arquivo)` quem faltou é o ARQUIVO: a frase
         * imprimia a pasta, que existe. */
        const char *faltou = (n == 2 && EH_STRING(args[1]))
                           ? COMO_STRING(args[1])->chars : COMO_STRING(args[0])->chars;
        char msg[2200];
        snprintf(msg, sizeof(msg), "<h1>404 — arquivo não encontrado: %s</h1>", faltou);
        r->status = 404;
        r->corpo = jk_str_val(vm, msg);
        snprintf(r->ctype, sizeof(r->ctype), "text/html; charset=utf-8");
        vm->sp--;
        *out = rv;
        return 0;
    }

    FILE *f = fopen(achado, "rb");
    if (!f) { vm->sp--; BERRO(vm, "TypeError", "render: nao abriu %.200s", achado); }
    fseek(f, 0, SEEK_END); long tam = ftell(f); fseek(f, 0, SEEK_SET);
    if (tam < 0) tam = 0;
    char *buf = malloc((size_t)tam + 1);
    if (!buf) { fclose(f); vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
    size_t lidos = fread(buf, 1, (size_t)tam, f);
    fclose(f);
    const char *mime = ph_jk_mime(achado);
    int bin = strncmp(mime, "text", 4) != 0 && !strstr(mime, "javascript") && !strstr(mime, "json");
    PSString *corpo = bin ? ps_vm_novo_bytes(vm, buf, (int)lidos) : ps_vm_nova_string(vm, buf, (int)lidos);
    free(buf);
    if (!corpo) { vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
    r->corpo = MK_OBJ(corpo);
    snprintf(r->ctype, sizeof(r->ctype), "%s", mime);
    r->status = 200;
    vm->sp--;
    *out = rv;
    return 0;
}

/* ── registrar do decorador (@app.route / .middleware) ───────────────────── */
static PSJReg *jk_novo_reg(VM *vm, Value app, int kind)
{
    PSJReg *r = calloc(1, sizeof(PSJReg));
    if (!r) return NULL;
    r->obj.type = OBJ_JREG; r->obj.marked = 0;
    r->obj.next = vm->objetos; vm->objetos = (Obj *)r;
    r->app = app; r->kind = kind; r->path = NULL;
    r->metodos = NULL; r->nmetodos = 0; r->auth = NULL; r->nauth = 0;
    r->middleware = MK_NULL();
    r->model = MK_NULL();
    vm->alocado += sizeof(PSJReg);
    return r;
}

/* app.route(path, methods=, auth=, middleware=) */
/* Núcleo de `@app.route(...)` E dos atalhos por verbo (`@app.post(...)`).
 *
 * `verbo` NULL = `route()`, que aceita `methods=` e cai no `cors` quando não
 * recebe; `verbo` = "POST" etc. = atalho, onde o método É o nome do membro e
 * portanto `methods=` não existe — os argumentos seguintes andam uma casa pra
 * trás. Os dois montam o MESMO `PSJReg`: um atalho não é uma segunda espécie
 * de rota, é a mesma rota com a lista de métodos já decidida. */
static int jk_rota_nova(VM *vm, Value alvo, const char *nome, const char *verbo,
                        Value *args, int n, Value *out)
{
    /* Sem argumento não existe args[0] pra ler o tipo: `app.route()` saía
     * "argument 1 must be str, not str", lendo lixo do slot. */
    if (n < 1) return ps_vm_erro_aridade(vm, nome, 1, 5, n);
    if (!EH_STRING(args[0]))
        MERRO(vm, "TypeError", "%s() argument 1 must be str, not %s",
                  nome, ps_vm_nome_do_tipo_valor(args[0]));
    Value cors = jk_cors_do_app(vm, alvo);       /* a config DESTE app */
    PSJReg *r = jk_novo_reg(vm, alvo, JREG_ROUTE);
    if (!r) MERRO(vm, "MemoryError", "sem memoria");
    r->path = strdup(COMO_STRING(args[0])->chars);
    /* Com verbo, o resto anda uma casa: (path, auth, middleware, model). */
    int i_met = verbo ? -1 : 1;
    int i_aut = verbo ? 1 : 2;
    int i_mid = verbo ? 2 : 3;
    int i_mod = verbo ? 3 : 4;
    /* methods: o verbo, o que veio em `methods=`, ou o cors */
    if (verbo) {
        r->metodos = calloc(1, sizeof(char *));
        if (r->metodos) { r->metodos[0] = strdup(verbo); r->nmetodos = 1; }
    }
    else if (n > i_met && EH_SEQ(args[i_met]))
        r->metodos = jk_strvec(args[i_met], 1, &r->nmetodos);
    else if (EH_JCORS(cors)) {
        PSJCors *c = COMO_JCORS(cors);
        r->metodos = calloc((size_t)(c->nmetodos > 0 ? c->nmetodos : 1), sizeof(char *));
        if (r->metodos) {
            for (int i = 0; i < c->nmetodos; i++) r->metodos[i] = strdup(c->metodos[i]);
            r->nmetodos = c->nmetodos;   /* contador só com o vetor de pé */
        }
    }
    /* auth: dado ou cors.permiser() (= origens) */
    if (n > i_aut && EH_SEQ(args[i_aut]))
        r->auth = jk_strvec(args[i_aut], 0, &r->nauth);
    else if (EH_JCORS(cors)) {
        PSJCors *c = COMO_JCORS(cors);
        if (c->norigens) {
            r->auth = calloc((size_t)c->norigens, sizeof(char *));
            if (r->auth) {
                for (int i = 0; i < c->norigens; i++) r->auth[i] = strdup(c->origens[i]);
                r->nauth = c->norigens;   /* contador só com o vetor de pé */
            }
        }
    }
    /* middleware — função ou app. `app.middleware()` COM parênteses é o
     * registrador do decorador, não o middleware: guardado aqui, a rota rodava
     * sem middleware nenhum, calada. A forma é `middleware=app.middleware`. */
    if (n > i_mid && EH_JREG(args[i_mid]))
        MERRO(vm, "TypeError", "%s(middleware=) recebeu o registrador de app.middleware(): "
                               "escreva middleware=app.middleware, sem parenteses", nome);
    if (n > i_mid) r->middleware = args[i_mid];
    /* model: o corpo da requisição é validado contra ele ANTES do handler */
    if (n > i_mod && EH_MODEL(args[i_mod])) r->model = args[i_mod];
    else if (n > i_mod && args[i_mod].t != V_NULL)
        MERRO(vm, "TypeError", "%s(model=) espera um model, nao %s",
              nome, ps_vm_nome_do_tipo_valor(args[i_mod]));
    *out = MK_OBJ(r);
    return 0;
}

static int met_jk_route(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    return jk_rota_nova(vm, alvo, "route", NULL, args, n, out);
}

/* Atalhos por verbo. O método fica no NOME, então ele não pode divergir da
 * lista — que era o jeito de errar com `route(methods=)`: escrever
 * `methods=["GET"]` numa rota que o front chama com POST, e descobrir em
 * produção. */
#define JK_VERBO(fn, nome_ps, metodo)                                          \
    static int fn(VM *vm, Value alvo, Value *args, int n, Value *out)          \
    { return jk_rota_nova(vm, alvo, nome_ps, metodo, args, n, out); }
JK_VERBO(met_jk_get,    "get",    "GET")
JK_VERBO(met_jk_post,   "post",   "POST")
JK_VERBO(met_jk_put,    "put",    "PUT")
JK_VERBO(met_jk_patch,  "patch",  "PATCH")
JK_VERBO(met_jk_delete, "delete", "DELETE")
#undef JK_VERBO
/* app.middleware() */
static int met_jk_middleware(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args; (void)n;
    PSJReg *r = jk_novo_reg(vm, alvo, JREG_MIDDLEWARE);
    if (!r) MERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(r);
    return 0;
}

/* $reg.register(handler) — grava a rota/middleware no app */
static int met_jreg_register(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "register", 1);
    PSJReg *r = COMO_JREG(alvo);
    PSJinker *j = EH_JINKER(r->app) ? COMO_JINKER(r->app) : NULL;
    if (!j) MERRO(vm, "RuntimeError", "registrar sem app");
    if (r->kind == JREG_MIDDLEWARE) {
        j->mw_handler = args[0];
        *out = MK_NULL();
        return 0;
    }
    /* rota */
    if (j->nrotas == j->cap_rotas) {
        int nc = j->cap_rotas ? j->cap_rotas * 2 : 8;
        JkRota *nr = realloc(j->rotas, sizeof(JkRota) * (size_t)nc);
        if (!nr) MERRO(vm, "MemoryError", "sem memoria");
        j->rotas = nr; j->cap_rotas = nc;
    }
    JkRota *rt = &j->rotas[j->nrotas++];
    const char *rpath = r->path ? r->path : "/";
    if (j->route_prefix && strcmp(rpath, "/") == 0) {
        rt->path = strdup(j->route_prefix);              /* "/" -> só o prefixo */
    } else if (j->route_prefix) {
        size_t a = strlen(j->route_prefix), b = strlen(rpath);
        rt->path = malloc(a + b + 1);
        if (rt->path) { memcpy(rt->path, j->route_prefix, a); memcpy(rt->path + a, rpath, b + 1); }
    } else {
        rt->path = strdup(rpath);
    }
    /* transfere posse dos vetores do registrar pra rota */
    rt->metodos = r->metodos; rt->nmetodos = r->nmetodos;
    rt->auth = r->auth; rt->nauth = r->nauth;
    r->metodos = NULL; r->nmetodos = 0; r->auth = NULL; r->nauth = 0;
    rt->handler = args[0];
    rt->middleware = r->middleware;
    rt->model = r->model;
    *out = MK_NULL();
    return 0;
}

/* ── request proxy: lê a requisição corrente (vm->jk_req) ────────────────── */
PSJReq *ps_jk_req_corrente(VM *vm)
{
    return EH_JREQ(vm->jk_req) ? COMO_JREQ(vm->jk_req) : NULL;
}
static int met_jpx_get_json(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo; (void)args;
    /* `request.get_json()` nao tem parametro (docs/jinker/request/get_json):
     * aceitava qualquer quantidade calado (motor-11). */
    if (n != 0) return ps_vm_erro_aridade(vm, "get_json", 0, 0, n);  /* "get_json() takes no arguments" */
    PSJReq *r = jk_req_corrente(vm);
    if (!r) { *out = MK_NULL(); return 0; }
    if (!EH_BYTES(r->corpo) || COMO_BYTES(r->corpo)->len == 0) { *out = MK_NULL(); return 0; }
    Value um[1] = { r->corpo };
    /* json.parse aceita bytes? passa como string */
    Value sv = jk_str_val(vm, COMO_BYTES(r->corpo)->chars);
    um[0] = sv;
    if (ps_vm_json_parse_texto(vm, um, 1, out) != 0) { vm->erro[0]='\0'; vm->erro_tipo[0]='\0'; *out = MK_NULL(); }
    return 0;
}
static int met_jpx_text(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo; (void)args;
    /* `request.text()` nao tem parametro (motor-11) */
    if (n != 0) return ps_vm_erro_aridade(vm, "text", 0, 0, n);  /* idem a frase unica */
    PSJReq *r = jk_req_corrente(vm);
    if (!r) { *out = MK_NULL(); return 0; }
    *out = jk_str_val(vm, EH_BYTES(r->corpo) ? COMO_BYTES(r->corpo)->chars : "");
    return 0;
}
/* `request.query` (dict completo, com lista nas chaves repetidas, como o
 * parse do jinker) e `request.query("q")` (um valor, ou lista se repetiu).
 * Antes não havia como LISTAR as chaves da query string: só o `.get(chave)`
 * sob demanda. Fora de handler: Null, como `headers`/`method`. */
static int met_jpx_query(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    if (n > 1) return ps_vm_erro_aridade(vm, "query", 0, 1, n);
    PSJReq *r = jk_req_corrente(vm);
    if (n == 0) { *out = (r && EH_DICT(r->query)) ? r->query : MK_NULL(); return 0; }
    if (!EH_STRING(args[0]))
        MERRO(vm, "TypeError", "query() argument 1 must be str, not %s",
              ps_vm_nome_do_tipo_valor(args[0]));
    if (!r || !EH_DICT(r->query)) { *out = MK_NULL(); return 0; }
    Value v;
    if (dict_get(COMO_DICT(r->query), &args[0], &v) == 0) {
        if (EH_SEQ(v)) {
            PSList *l = COMO_LIST(v);
            *out = l->len == 1 ? l->itens[0] : v;
        } else *out = v;
        return 0;
    }
    *out = MK_NULL();
    return 0;
}
static int met_jpx_get(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    ARGS_MET(vm, "get", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "get() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSJReq *r = jk_req_corrente(vm);
    if (!r) { *out = MK_NULL(); return 0; }
    /* query primeiro */
    if (EH_DICT(r->query)) {
        Value v;
        if (dict_get(COMO_DICT(r->query), &args[0], &v) == 0) {
            if (EH_SEQ(v)) {
                PSList *l = COMO_LIST(v);
                *out = l->len == 1 ? l->itens[0] : v;
            } else *out = v;
            return 0;
        }
    }
    /* depois o corpo JSON */
    Value corpo_json;
    if (met_jpx_get_json(vm, alvo, NULL, 0, &corpo_json) == 0 && EH_DICT(corpo_json)) {
        Value v;
        if (dict_get(COMO_DICT(corpo_json), &args[0], &v) == 0) { *out = v; return 0; }
    }
    *out = MK_NULL();
    return 0;
}
static int met_jpx_path_param(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    ARGS_MET(vm, "path_param", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "path_param() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSJReq *r = jk_req_corrente(vm);
    if (!r || !EH_DICT(r->params)) { *out = MK_NULL(); return 0; }
    Value v;
    if (dict_get(COMO_DICT(r->params), &args[0], &v) == 0) *out = v;
    else *out = MK_NULL();
    return 0;
}

static int met_jpx_header(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    ARGS_MET(vm, "header", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "header() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSJReq *r = jk_req_corrente(vm);
    if (!r || !EH_DICT(r->headers)) { *out = MK_NULL(); return 0; }
    /* headers HTTP são case-insensitive: varre comparando sem caixa */
    const char *want = COMO_STRING(args[0])->chars;
    PSDict *d = COMO_DICT(r->headers);
    for (int i = 0; i < d->usados; i++) {
        if (d->entradas[i].estado != 1) continue;
        Value k = d->entradas[i].chave;
        if (EH_STRING(k) && strcasecmp(COMO_STRING(k)->chars, want) == 0) {
            *out = d->entradas[i].valor;
            return 0;
        }
    }
    *out = MK_NULL();
    return 0;
}

/* `request.cookie("sid")` — o valor daquele cookie, ou Null.
 *
 * Lê o cabeçalho `Cookie:`, que é UMA linha com os pares separados por `; `.
 * Sem isto, quem quisesse o cookie tinha que pegar o header inteiro e fatiar
 * na mão — e errar o espaço depois do ponto e vírgula, ou casar `sid` dentro
 * de `notsid`, que é o defeito clássico. A comparação aqui é do NOME INTEIRO. */
static int met_jpx_cookie(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    ARGS_MET(vm, "cookie", 1);
    if (!EH_STRING(args[0]))
        MERRO(vm, "TypeError", "cookie() argument 1 must be str, not %s",
              ps_vm_nome_do_tipo_valor(args[0]));
    *out = MK_NULL();
    PSJReq *r = jk_req_corrente(vm);
    if (!r || !EH_DICT(r->headers)) return 0;

    const char *bruto = NULL;
    PSDict *d = COMO_DICT(r->headers);
    for (int i = 0; i < d->usados; i++) {
        if (d->entradas[i].estado != 1) continue;
        Value k = d->entradas[i].chave;
        if (EH_STRING(k) && strcasecmp(COMO_STRING(k)->chars, "Cookie") == 0
            && EH_STRING(d->entradas[i].valor)) {
            bruto = COMO_STRING(d->entradas[i].valor)->chars;
            break;
        }
    }
    if (!bruto) return 0;

    const char *want = COMO_STRING(args[0])->chars;
    size_t wl = strlen(want);
    for (const char *p = bruto; *p; ) {
        while (*p == ' ' || *p == ';') p++;         /* separador entre pares */
        if (!*p) break;
        const char *igual = p;
        while (*igual && *igual != '=' && *igual != ';') igual++;
        size_t nl = (size_t)(igual - p);
        const char *vi = (*igual == '=') ? igual + 1 : igual;
        const char *vf = vi;
        while (*vf && *vf != ';') vf++;
        if (nl == wl && strncmp(p, want, wl) == 0) {
            PSString *s = ps_vm_nova_string(vm, vi, (int)(vf - vi));
            if (!s) MERRO(vm, "MemoryError", "sem memoria");
            *out = MK_OBJ(s);
            return 0;
        }
        p = vf;
    }
    return 0;
}

/* multipart: parseia e devolve upload(s) do campo */
static const char *JK_BLOQ[] = {
    ".exe",".bat",".sh",".ps1",".cmd",".msi",".dll",".php",".py",".rb",
    ".js",".ts",".jar",".vbs",".scr",".pif",".com",".reg",".ws",".wsf", NULL };
static int jk_ext_bloqueada(const char *ext)
{
    for (int i = 0; JK_BLOQ[i]; i++) if (strcasecmp(ext, JK_BLOQ[i]) == 0) return 1;
    return 0;
}
static PSJUpload *jk_novo_upload(VM *vm, const char *nome, const char *ctype,
                                 const char *dados, size_t ndados)
{
    PSJUpload *u = calloc(1, sizeof(PSJUpload));
    if (!u) return NULL;
    u->obj.type = OBJ_JUPLOAD; u->obj.marked = 0;
    u->obj.next = vm->objetos; vm->objetos = (Obj *)u;
    u->nome = strdup(nome ? nome : "");
    u->ctype = strdup(ctype ? ctype : "application/octet-stream");
    const char *ponto = nome ? strrchr(nome, '.') : NULL;
    char ext[64] = "";
    if (ponto) { snprintf(ext, sizeof(ext), "%s", ponto); for (char *p=ext; *p; p++) *p=(char)tolower((unsigned char)*p); }
    u->ext = strdup(ext);
    u->dados = MK_NULL();
    vm->alocado += sizeof(PSJUpload);
    PSString *b = ps_vm_novo_bytes(vm, dados ? dados : "", (int)ndados);
    if (b) u->dados = MK_OBJ(b);
    return u;
}
static int jk_coleta_uploads(VM *vm, PSJReq *r, const char *campo, Value allowed,
                             int so_um, Value *out)
{
    *out = so_um ? MK_NULL() : MK_NULL();
    if (!r || !EH_BYTES(r->corpo)) { if (!so_um) { PSList *l = ps_vm_lista_com_cap(vm, 1, OBJ_LIST); *out = l?MK_OBJ(l):MK_NULL(); } return 0; }
    const char *ct = NULL;
    if (EH_DICT(r->headers)) {
        Value k = jk_str_val(vm, "Content-Type"), v;
        if (dict_get(COMO_DICT(r->headers), &k, &v) == 0 && EH_STRING(v)) ct = COMO_STRING(v)->chars;
    }
    if (!ct || !strstr(ct, "multipart/form-data")) {
        if (!so_um) { PSList *l = ps_vm_lista_com_cap(vm, 1, OBJ_LIST); *out = l?MK_OBJ(l):MK_NULL(); }
        return 0;
    }
    const char *bnd = strstr(ct, "boundary=");
    if (!bnd) { if (!so_um) { PSList *l = ps_vm_lista_com_cap(vm, 1, OBJ_LIST); *out = l?MK_OBJ(l):MK_NULL(); } return 0; }
    bnd += 9;
    char boundary[256]; int bi = 0;
    while (*bnd && *bnd != ';' && *bnd != ' ' && bi < (int)sizeof(boundary)-1) boundary[bi++] = *bnd++;
    boundary[bi] = '\0';

    PhJkParte *partes = NULL;
    int np = ph_jk_multipart(COMO_BYTES(r->corpo)->chars, (size_t)COMO_BYTES(r->corpo)->len, boundary, &partes);
    PSList *lista = so_um ? NULL : ps_vm_lista_com_cap(vm, 2, OBJ_LIST);
    Value lv = lista ? MK_OBJ(lista) : MK_NULL();
    if (lista && ps_vm_fixa_raiz(vm, lv) != 0) { ph_jk_partes_solta(partes, np); MERRO(vm, "RuntimeError", "estouro da pilha"); }
    int achou = 0;
    for (int i = 0; i < np; i++) {
        if (!partes[i].filename || !partes[i].campo || strcmp(partes[i].campo, campo) != 0) continue;
        PSJUpload *u = jk_novo_upload(vm, partes[i].filename, partes[i].ctype, partes[i].dados, partes[i].ndados);
        if (!u) continue;
        /* valida extensão */
        if (jk_ext_bloqueada(u->ext)) {
            if (lista) vm->sp--;
            ph_jk_partes_solta(partes, np);
            MERRO(vm, "TypeError", "extensão bloqueada por segurança: %s", u->ext);
        }
        if (EH_SEQ(allowed)) {
            PSList *al = COMO_LIST(allowed);
            int ok = 0;
            for (int q = 0; q < al->len; q++)
                if (EH_STRING(al->itens[q]) && strcasecmp(u->ext, COMO_STRING(al->itens[q])->chars) == 0) { ok = 1; break; }
            if (!ok) {
                if (lista) vm->sp--;
                ph_jk_partes_solta(partes, np);
                MERRO(vm, "TypeError", "extensão '%s' não permitida", u->ext);
            }
        }
        achou++;
        if (so_um) { *out = MK_OBJ(u); ph_jk_partes_solta(partes, np); return 0; }
        if (lista_push(vm, lista, MK_OBJ(u)) != 0) { vm->sp--; ph_jk_partes_solta(partes, np); MERRO(vm, "MemoryError", "sem memoria"); }
    }
    ph_jk_partes_solta(partes, np);
    if (so_um) { *out = MK_NULL(); return 0; }
    vm->sp--;
    *out = lv;
    (void)achou;
    return 0;
}
static int met_jpx_file(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    /* DUAS posições: o `field` e o `allowed` opcional. O `1,1` recusava o
     * segundo argumento que a linha seguinte já processava. */
    if (n < 1 || n > 2) return ps_vm_erro_aridade(vm, "file", 1, 2, n);
    if (!EH_STRING(args[0]))
        MERRO(vm, "TypeError", "file() argument 1 must be str, not %s",
              ps_vm_nome_do_tipo_valor(args[0]));
    Value allowed = n >= 2 ? args[1] : MK_NULL();
    return jk_coleta_uploads(vm, jk_req_corrente(vm), COMO_STRING(args[0])->chars, allowed, 1, out);
}
static int met_jpx_files(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)alvo;
    if (n < 1 || n > 2) return ps_vm_erro_aridade(vm, "files", 1, 2, n);
    if (!EH_STRING(args[0]))
        MERRO(vm, "TypeError", "files() argument 1 must be str, not %s",
              ps_vm_nome_do_tipo_valor(args[0]));
    Value allowed = n >= 2 ? args[1] : MK_NULL();
    return jk_coleta_uploads(vm, jk_req_corrente(vm), COMO_STRING(args[0])->chars, allowed, 0, out);
}
static int met_jup_save(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "save", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "save() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    if (CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o destino") != 0) return -1;
    PSJUpload *u = COMO_JUPLOAD(alvo);
    const char *dest = COMO_STRING(args[0])->chars;
    /* As pastas pai pelo ajudante comum: a cópia de 1024 bytes de antes,
     * cortada, criava pastas de OUTRO caminho. A falha é a do sistema (era
     * "TypeError: save: nao criou"), e a gravação é conferida no `fwrite` e no
     * `fclose`: disco cheio respondia sucesso com o arquivo pela metade. */
    cria_pais(dest);
    FILE *f = fopen(dest, "wb");
    if (!f) return ps_vm_erro_sistema(vm, errno, dest, NULL);
    PSString *b = EH_BYTES(u->dados) ? COMO_BYTES(u->dados) : NULL;
    if (ps_vm_grava_e_fecha(f, b ? b->chars : "", b ? (size_t)b->len : 0) != 0)
        return ps_vm_erro_sistema(vm, errno, dest, NULL);
    *out = alvo;
    return 0;
}
static int met_jup_bytes(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    *out = COMO_JUPLOAD(alvo)->dados;
    return 0;
}

/* ── construtor Jinker(name, oauth=, static_folder=, static_url=) ────────── */
static int mod_jk_Jinker(VM *vm, Value *args, int n, Value *out)
{
    /* os que viram arquivo (a pasta do static_folder, o certificado e a chave
     * do TLS): o byte nulo e o caminho maior que o do sistema são recusados
     * antes de montar o servidor */
    if (n >= 3 && EH_STRING(args[2])) {
        PSString *sf = COMO_STRING(args[2]);
        if (CAMINHO_SEM_NUL(vm, sf, "o caminho do static_folder=") != 0) return -1;
        if ((size_t)sf->len >= PS_CAMINHO_MAX) return ps_vm_erro_sistema(vm, ENAMETOOLONG, sf->chars, NULL);
    }
    if (n >= 2 && EH_DICT(args[1])) {
        PSDict *d = COMO_DICT(args[1]);
        for (int i = 0; i < d->usados; i++) {
            if (d->entradas[i].estado != 1 || !EH_STRING(d->entradas[i].chave)
                    || !EH_STRING(d->entradas[i].valor)) continue;
            const char *k = COMO_STRING(d->entradas[i].chave)->chars;
            if (strcmp(k, "cert") != 0 && strcmp(k, "key") != 0) continue;
            PSString *cv = COMO_STRING(d->entradas[i].valor);
            if (CAMINHO_SEM_NUL(vm, cv, k[0] == 'c' ? "o caminho do cert" : "o caminho do key") != 0)
                return -1;
            if ((size_t)cv->len >= PS_CAMINHO_MAX) return ps_vm_erro_sistema(vm, ENAMETOOLONG, cv->chars, NULL);
        }
    }
    PSJinker *j = calloc(1, sizeof(PSJinker));
    if (!j) BERRO(vm, "MemoryError", "sem memoria");
    j->obj.type = OBJ_JINKER; j->obj.marked = 0;
    j->obj.next = vm->objetos; vm->objetos = (Obj *)j;
    /* sem nome, o do arquivo executado: `Jinker()` e `Jinker(__name__)` no
     * programa principal dão o mesmo "main" */
    j->nome = strdup(n >= 1 && EH_STRING(args[0]) ? COMO_STRING(args[0])->chars : "main");
    j->static_url = strdup("/");
    j->mw_handler = MK_NULL();
    j->cors = MK_NULL();
    j->ip_rate = 100; j->ip_bloq = 1;
    /* oauth (args[1]) — dict opcional */
    if (n >= 2 && EH_DICT(args[1])) {
        PSDict *d = COMO_DICT(args[1]);
        Value k, v;
        k = jk_str_val(vm, "poolip"); if (dict_get(d, &k, &v) == 0 && ps_vm_truthy(&v)) j->poolip_on = 1;
        k = jk_str_val(vm, "rate");   if (dict_get(d, &k, &v) == 0 && v.t == V_INT) j->ip_rate = v.as.i;
        k = jk_str_val(vm, "bloq");   if (dict_get(d, &k, &v) == 0 && v.t == V_INT) j->ip_bloq = v.as.i;
        k = jk_str_val(vm, "tls");    if (dict_get(d, &k, &v) == 0 && ps_vm_truthy(&v)) j->usa_tls = 1;
        k = jk_str_val(vm, "cert");   if (dict_get(d, &k, &v) == 0 && EH_STRING(v)) j->cert = strdup(COMO_STRING(v)->chars);
        k = jk_str_val(vm, "key");    if (dict_get(d, &k, &v) == 0 && EH_STRING(v)) j->key = strdup(COMO_STRING(v)->chars);
        /* o `Server` das respostas: escolhido pela pré-requisição `servidor=`,
         * nunca escrito no C. Vazio/None = o header não sai. */
        k = jk_str_val(vm, "servidor");
        if (dict_get(d, &k, &v) == 0 && EH_STRING(v)) j->servidor = strdup(COMO_STRING(v)->chars);
    }
    /* static_folder / static_url nomeados */
    if (n >= 3 && EH_STRING(args[2])) { free(j->static_folder); j->static_folder = strdup(COMO_STRING(args[2])->chars); }
    if (n >= 4 && EH_STRING(args[3])) { free(j->static_url); j->static_url = strdup(COMO_STRING(args[3])->chars); }
    /* route_prefix nomeado: "api" | "/api/" -> "/api" (prefixo de TODAS as rotas) */
    if (n >= 5 && EH_STRING(args[4])) {
        const char *rp = COMO_STRING(args[4])->chars;
        while (*rp == '/') rp++;
        size_t L = strlen(rp);
        while (L > 0 && rp[L - 1] == '/') L--;
        if (L > 0) {
            j->route_prefix = malloc(L + 2);
            if (j->route_prefix) { j->route_prefix[0] = '/'; memcpy(j->route_prefix + 1, rp, L); j->route_prefix[L + 1] = '\0'; }
        }
    }
    vm->alocado += sizeof(PSJinker);
    *out = MK_OBJ(j);
    return 0;
}

/* ── PoolIp ─────────────────────────────────────────────────────────────── */
/* Devolve 1 se permitido; senão 0 e preenche `motivo`. */
static int jk_poolip_check(PSJinker *j, const char *ip, char *motivo, size_t mcap)
{
    double agora = (double)time(NULL);
    /* ban vigente? */
    for (int i = 0; i < j->nbans; i++) {
        if (strcmp(j->bans[i].ip, ip) != 0) continue;
        if (agora < j->bans[i].ate) {
            int dias = (int)((j->bans[i].ate - agora) / 86400.0);
            snprintf(motivo, mcap, "IP bloqueado por %d dia(s)", dias);
            return 0;
        }
        /* expirou: remove */
        j->bans[i] = j->bans[--j->nbans];
        break;
    }
    /* acha/insere o hit-bucket */
    JkIpHit *h = NULL;
    for (int i = 0; i < j->nhits; i++) if (strcmp(j->hits[i].ip, ip) == 0) { h = &j->hits[i]; break; }
    if (!h) {
        if (j->nhits == j->cap_hits) {
            int nc = j->cap_hits ? j->cap_hits * 2 : 16;
            JkIpHit *nh = realloc(j->hits, sizeof(JkIpHit) * (size_t)nc);
            if (!nh) return 1;   /* sem memória: não bane */
            j->hits = nh; j->cap_hits = nc;
        }
        h = &j->hits[j->nhits++];
        snprintf(h->ip, sizeof(h->ip), "%s", ip);
        h->ts = NULL; h->n = 0; h->cap = 0;
    }
    /* limpa fora da janela (60 s) */
    int w = 0;
    for (int i = 0; i < h->n; i++) if (agora - h->ts[i] < 60.0) h->ts[w++] = h->ts[i];
    h->n = w;
    if (h->n == h->cap) {
        int nc = h->cap ? h->cap * 2 : 8;
        double *nt = realloc(h->ts, sizeof(double) * (size_t)nc);
        if (nt) { h->ts = nt; h->cap = nc; }
    }
    if (h->n < h->cap) h->ts[h->n++] = agora;
    if (h->n > j->ip_rate) {
        /* estourou: bane */
        if (j->nbans == j->cap_bans) {
            int nc = j->cap_bans ? j->cap_bans * 2 : 16;
            JkIpBan *nb = realloc(j->bans, sizeof(JkIpBan) * (size_t)nc);
            if (nb) { j->bans = nb; j->cap_bans = nc; }
        }
        if (j->nbans < j->cap_bans) {
            snprintf(j->bans[j->nbans].ip, sizeof(j->bans[j->nbans].ip), "%s", ip);
            j->bans[j->nbans].ate = agora + (double)j->ip_bloq * 86400.0;
            j->nbans++;
        }
        h->n = 0;
        snprintf(motivo, mcap, "Rate limit excedido — IP banido por %lld dia(s)", (long long)j->ip_bloq);
        return 0;
    }
    return 1;
}

/* ── CORS: origem local / permitida ─────────────────────────────────────── */
/* Host de `localhost`, `0.0.0.0`, `::1` (também entre colchetes, `[::1]:8080`)
 * ou `127.x.y.z` — a porta não conta. `127.` só é local quando o resto é
 * dígito e ponto: `127.evil.com` era aceito como local. */
static int jk_is_local(const char *origin)
{
    if (!origin || !origin[0]) return 0;
    /* extrai host de um possível scheme://host:port */
    char host[256]; const char *h = origin;
    const char *dd = strstr(origin, "://");
    if (dd) h = dd + 3;
    int i = 0;
    if (h[0] == '[') {                       /* IPv6 literal: [::1]:porta */
        const char *fim = strchr(h, ']');
        if (!fim) return 0;
        for (const char *p = h + 1; p < fim && i < (int)sizeof(host)-1; p++) host[i++] = (char)tolower((unsigned char)*p);
        host[i] = '\0';
    } else {
        while (h[i] && h[i] != ':' && h[i] != '/' && i < (int)sizeof(host)-1) { host[i] = (char)tolower((unsigned char)h[i]); i++; }
        host[i] = '\0';
    }
    if (!strcmp(host,"localhost")||!strcmp(host,"0.0.0.0")||!strcmp(host,"::1")) return 1;
    if (strncmp(host, "127.", 4) == 0) {
        if (!host[4]) return 0;
        for (const char *p = host + 4; *p; p++)
            if (!isdigit((unsigned char)*p) && *p != '.') return 0;
        return 1;
    }
    return 0;
}
/* `auth`/`nauth` = a lista de origens da rota; `local` = o modo da config
 * do app: 1 (padrão) deixa origem
 * local passar por fora da lista e aceita cliente sem `Origin` (ferramenta,
 * outro backend); 0 (`local=False`) só aceita o que está na lista, e pedido
 * sem `Origin` é recusado. Lista vazia = sem restrição, nos dois modos. */
static int jk_origem_ok(char **auth, int nauth, int local, const char *origin, const char *sec_fetch)
{
    if (nauth == 0) return 1;                        /* sem restrição */
    if (!origin || !origin[0]) {
        if (!local) return 0;                        /* estrito: sem Origin = recusa */
        return (!sec_fetch || !sec_fetch[0]);        /* tool client */
    }
    if (local && jk_is_local(origin)) return 1;
    char oc[512]; snprintf(oc, sizeof(oc), "%s", origin);
    size_t nn = strlen(oc); while (nn && oc[nn-1]=='/') oc[--nn]='\0';
    for (int i = 0; i < nauth; i++) if (strcmp(auth[i], oc) == 0) return 1;
    return 0;
}
static void jk_acao_origin(JkRota *rt, int local, const char *origin, char *out, size_t cap)
{
    if (!rt || rt->nauth == 0) { snprintf(out, cap, "*"); return; }
    if (local && jk_is_local(origin)) { snprintf(out, cap, "%s", origin && origin[0] ? origin : "*"); return; }
    char oc[512]; snprintf(oc, sizeof(oc), "%s", origin ? origin : "");
    size_t nn = strlen(oc); while (nn && oc[nn-1]=='/') oc[--nn]='\0';
    for (int i = 0; i < rt->nauth; i++) if (strcmp(rt->auth[i], oc) == 0) { snprintf(out, cap, "%s", origin); return; }
    snprintf(out, cap, "%s", rt->auth[0]);   /* nunca "*" com allowlist */
}

/* ── casamento de rota (:id e /<id>) ────────────────────────────────────── */
/* Captura o valor de um parâmetro dinâmico a partir de `*sp_io`. O valor vai
 * até a próxima barra, o fim do path, ou `lim` — o literal que o padrão traz
 * logo depois do parâmetro (`.` em `/x/<id>.json`, `-` em `/y/<a>-<b>`); com
 * `lim` = '\0' ou '/', é "até a barra ou o fim", como sempre foi. A primeira
 * ocorrência do literal fecha o valor (não é guloso). Antes o valor ia sempre
 * até a barra, o `.json` do padrão sobrava e a rota nunca casava (404).
 *
 * Sem buffer: era `char val[512]`, e um valor de 512+ bytes (um JWT no path)
 * não casava a rota — 404 sem explicação. `nova_string` não dispara GC. */
static int jk_captura_param(VM *vm, PSDict *params, const char *nome,
                            const char **sp_io, char lim)
{
    const char *sp = *sp_io, *ini = sp;
    while (*sp && *sp != '/' && *sp != lim) sp++;
    if (sp == ini) return 0;               /* segmento vazio não é valor */
    if (params) {
        PSString *o = ps_vm_nova_string(vm, ini, (int)(sp - ini));
        if (!o || jk_dict_set_str(vm, params, nome, MK_OBJ(o)) != 0) return 0;
    }
    *sp_io = sp;
    return 1;
}

/* Devolve 1 se casa; preenche `params` (dict) com os parâmetros dinâmicos. */
static int jk_casa(VM *vm, const char *pat, const char *path, PSDict *params)
{
    const char *pp = pat, *sp = path;
    while (*pp) {
        if (*pp == '/') {
            /* A barra do padrão tem que ser a barra do path. Antes o laço
             * tratava `*pp == '/'` como literal e um `<`/`:` seguido de `/`
             * caía no `<`: `/<*resto>` virava captura de segmento. */
            if (*sp != '/') return 0;
            pp++; sp++;
        } else if (*pp == '<' && pp[1] == '*') {
            /* Catch-all: `/<*resto>` (a barra anterior já foi casada) ou
             * a forma colada (barra antes da barra do `*`) captura o resto do path, INCLUSIVE
             * as barras, e tem que ser o fim do padrão.
             * `/a/<*resto>` casa `/a`, `/a/`, `/a/b` e `/a/b/c/d`; o valor de
             * `resto` é `""` em `/a` e `"b/c/d"` em `/a/b/c/d`.
             * É o que faltava ao router file-system: antes era preciso
             * registrar um fallback por profundidade (`/<a1>`…`/<a8>`). */
            const char *fim = strchr(pp + 2, '>');
            if (!fim || fim[1] != '\0') return 0;
            char nome[64]; int ni = 0;
            for (const char *q = pp + 2; q < fim && ni < 63; q++) nome[ni++] = *q;
            nome[ni] = '\0';
            if (params) {
                PSString *o = ps_vm_nova_string(vm, sp, (int)strlen(sp));
                if (!o || jk_dict_set_str(vm, params, nome, MK_OBJ(o)) != 0) return 0;
            }
            sp += strlen(sp);
            pp = fim + 1;
        } else if (*pp == ':') {
            /* `:nome` é um SEGMENTO do caminho: `/user:id` casa `/user/42`,
             * igual a `/user/<id>` e a `/user/:id`. Era colado — `/user:id`
             * só casava `/user42` — e a doc registrava isso como
             * "comportamento verificado" em vez de perguntar se fazia
             * sentido. Não fazia: ninguém escreve URL sem a barra, e o front
             * dele chamava `/sing-in/abc` e recebia 404.
             *
             * Se o padrão já traz a barra antes do `:` (`/user/:id`), ela foi
             * casada como literal logo acima; senão, é o path que tem que
             * trazê-la aqui. */
            int barra_no_padrao = (pp > pat && pp[-1] == '/');
            pp++;
            char nome[64]; int ni = 0;
            while ((isalnum((unsigned char)*pp) || *pp == '_') && ni < 63) nome[ni++] = *pp++;
            nome[ni] = '\0';
            if (!barra_no_padrao) {
                if (*sp != '/') return 0;
                sp++;
            }
            /* `*pp` é o que vem depois do nome no padrão: '\0', '/' ou o
             * literal colado (`/x/:id.json` → '.') */
            if (!jk_captura_param(vm, params, nome, &sp, *pp)) return 0;
        } else if (pp[0] == '<' || (pp[0] == '/' && pp[1] == '<')) {
            /* `/<nome>` é UM segmento, como `:nome` — a doc promete que
             * `/user/<id>`, `/user/:id` e `/user:id` casam a mesma URL, e
             * mostra `/loja/<loja>/item/<item>`.
             *
             * Este ramo capturava "o resto, inclusive barras" (o `.+` do
             * interpretador de referência): `/a/<id>/b` nunca casava (o `<id>`
             * comia `1/b` e sobrava `/b` do padrão), e `/users/<id>` engolia
             * `/users/7/photos` inteiro — a rota POST `/users/<id>/photos`
             * nunca era alcançada e o cliente levava 405 no lugar dela.
             *
             * `<nome>` SEM a barra na frente é o segundo parâmetro do mesmo
             * segmento (`/y/<a>-<b>`): captura sem consumir barra. Um `<`
             * solto no padrão, sem `>`, é literal. */
            const char *fim = strchr(pp + 1, '>');
            if (!fim) { if (*pp != *sp) return 0; pp++; sp++; continue; }
            char nome[64]; int ni = 0;
            for (const char *q = pp + 1; q < fim && ni < 63; q++) nome[ni++] = *q;
            nome[ni] = '\0';
            if (!jk_captura_param(vm, params, nome, &sp, fim[1])) return 0;
            pp = fim + 1;
        } else {
            if (*pp != *sp) return 0;
            pp++; sp++;
        }
    }
    return *sp == '\0';
}

/* ── parse da query string em dict str -> lista ─────────────────────────── */
static Value jk_parse_query(VM *vm, const char *query)
{
    PSDict *d = ps_vm_novo_dict(vm, 4);
    if (!d) return MK_NULL();
    Value dv = MK_OBJ(d);
    if (ps_vm_fixa_raiz(vm, dv) != 0) return dv;
    char *copia = strdup(query ? query : "");
    if (!copia) { vm->sp--; return dv; }
    char *sav = NULL;
    for (char *par = strtok_r(copia, "&", &sav); par; par = strtok_r(NULL, "&", &sav)) {
        char *eq = strchr(par, '=');
        char chave[512], valor[1024];
        if (eq) { *eq = '\0'; snprintf(chave, sizeof(chave), "%s", par); snprintf(valor, sizeof(valor), "%s", eq + 1); }
        else    { snprintf(chave, sizeof(chave), "%s", par); valor[0] = '\0'; }
        ph_jk_urldecode_qs(chave); ph_jk_urldecode_qs(valor);
        Value ck = jk_str_val(vm, chave), existe;
        PSList *l;
        if (dict_get(d, &ck, &existe) == 0 && EH_SEQ(existe)) l = COMO_LIST(existe);
        else {
            l = ps_vm_lista_com_cap(vm, 2, OBJ_LIST);
            if (!l) continue;
            Value lv = MK_OBJ(l);
            ps_vm_dict_set(vm, d, &ck, &lv);
        }
        lista_push(vm, l, jk_str_val(vm, valor));
    }
    free(copia);
    vm->sp--;
    return dv;
}

/* monta o PSJReq da requisição corrente */
static PSJReq *jk_monta_req(VM *vm, const PhJkReq *hr, PSDict *params)
{
    PSJReq *r = calloc(1, sizeof(PSJReq));
    if (!r) return NULL;
    r->obj.type = OBJ_JREQ; r->obj.marked = 0;
    r->obj.next = vm->objetos; vm->objetos = (Obj *)r;
    snprintf(r->metodo, sizeof(r->metodo), "%s", hr->metodo);
    r->path = strdup(hr->path ? hr->path : "/");
    r->headers = MK_NULL(); r->corpo = MK_NULL(); r->query = MK_NULL();
    r->params = params ? MK_OBJ(params) : MK_NULL();
    vm->alocado += sizeof(PSJReq);
    Value rv = MK_OBJ(r);
    if (ps_vm_fixa_raiz(vm, rv) != 0) return r;
    /* headers */
    PSDict *hd = ps_vm_novo_dict(vm, 8);
    if (hd) {
        r->headers = MK_OBJ(hd);
        for (int i = 0; i < hr->ncabs; i++)
            jk_dict_set_str(vm, hd, hr->cabs[i].nome, jk_str_val(vm, hr->cabs[i].valor));
    }
    /* corpo */
    PSString *b = ps_vm_novo_bytes(vm, hr->corpo ? hr->corpo : "", (int)hr->ncorpo);
    if (b) r->corpo = MK_OBJ(b);
    /* query */
    r->query = jk_parse_query(vm, hr->query);
    vm->sp--;
    return r;
}

/* ── conversão do retorno do handler numa resposta ──────────────────────── */
/* A tupla `(corpo, status)` que uma rota ou um middleware devolve, como
 * resposta: o corpo que já é resposta ganha o status, e o resto vira JSON,
 * como no `json(corpo, status)`. Uma função só, pra rota e pro middleware. O
 * status fora da regra do `.status()` e o corpo que não vira JSON são erro
 * (-1, com a frase em vm->erro): saía o status com o corpo vazio, ou 200
 * (jinker-6, jinker-12). */
static int jk_resposta_da_tupla(VM *vm, Value tupla, Value *out)
{
    Value body = COMO_LIST(tupla)->itens[0];
    int code = 200;
    if (jk_status_de(vm, COMO_LIST(tupla)->itens[1], "(corpo, status)", &code) != 0) return -1;
    if (EH_JRESP(body)) { COMO_JRESP(body)->status = code; *out = body; return 0; }
    PSJResp *r = jk_novo_resp(vm);
    if (!r) MERRO(vm, "MemoryError", "sem memoria");
    Value rv = MK_OBJ(r);
    if (ps_vm_fixa_raiz(vm, rv) != 0) MERRO(vm, "RecursionError", "maximum recursion depth exceeded");
    Value a[2] = { body, MK_INT(code) };
    Value ign;
    int rc = met_jresp_json(vm, rv, a, 2, &ign);
    vm->sp--;
    if (rc != 0) return -1;
    *out = rv;
    return 0;
}

/* Preenche status/ctype/corpo(+n). O corpo aponta pra memória viva (string ou
 * bytes do Value) — o chamador escreve antes de qualquer GC. Devolve 0, ou -1
 * com o erro em vm->erro: o retorno que não vira resposta (o dict ou a lista
 * que não vira JSON, a tupla fora da regra) segue o caminho de uma exceção no
 * handler, 500 com a frase no terminal, como no Flask. Saía 200 com o corpo
 * vazio, calado (jinker-6). */
static int jk_converte_retorno(VM *vm, Value res, int *status, const char **ctype,
                               const char **corpo, size_t *ncorpo, Value *guarda,
                               Value **extra_headers, Value **cookies)
{
    *extra_headers = NULL;
    *cookies = NULL;
    if (EH_TUPLA(res) && COMO_LIST(res)->len == 2 && jk_resposta_da_tupla(vm, res, &res) != 0)
        return -1;
    if (EH_JRESP(res)) {
        PSJResp *r = COMO_JRESP(res);
        *status = r->status;
        *ctype = r->ctype;
        *guarda = r->corpo;
        if (EH_BYTES(r->corpo)) { *corpo = COMO_BYTES(r->corpo)->chars; *ncorpo = (size_t)COMO_BYTES(r->corpo)->len; }
        else if (EH_STRING(r->corpo)) { *corpo = COMO_STRING(r->corpo)->chars; *ncorpo = (size_t)COMO_STRING(r->corpo)->len; }
        else { *corpo = ""; *ncorpo = 0; }
        if (EH_DICT(r->headers)) *extra_headers = &r->headers;
        if (EH_SEQ(r->cookies)) *cookies = &r->cookies;
        return 0;
    }
    if (EH_DICT(res) || EH_SEQ(res)) {
        SBUF_AUTO b = {0};
        if (json_escreve_ou_erro(vm, &b, &res, 0) != 0) return -1;
        PSString *s = ps_vm_nova_string(vm, b.b ? b.b : "null", b.b ? b.n : 4);
        if (!s) MERRO(vm, "MemoryError", "sem memoria");
        *guarda = MK_OBJ(s); *corpo = s->chars; *ncorpo = (size_t)s->len;
        *status = 200;
        *ctype = "application/json; charset=utf-8";
        return 0;
    }
    /* str / outro -> texto */
    TXTBUF_AUTO t = {0};
    if (ps_vm_valor_para_texto(&t, &res, 0) != 0) MERRO(vm, "MemoryError", "sem memoria");
    PSString *s = ps_vm_nova_string(vm, t.b ? t.b : "", t.b ? t.n : 0);
    if (!s) MERRO(vm, "MemoryError", "sem memoria");
    *guarda = MK_OBJ(s); *corpo = s->chars; *ncorpo = (size_t)s->len;
    *status = 200;
    *ctype = "text/plain; charset=utf-8";
    return 0;
}

/* ── loop do servidor HTTP ──────────────────────────────────────────────── */
/* app(debug=, host=, port=, reload=) — bloqueia servindo */
static volatile sig_atomic_t g_jk_parar = 0;
static void jk_sigint(int s) { (void)s; g_jk_parar = 1; }

/* acha o slot global de um nome (pra injetar o request) ou -1 */
static int jk_slot_global(VM *vm, const char *nome)
{
    if (!vm->nomes_globais) return -1;
    for (int i = 0; i < vm->n_nomes_globais; i++)
        if (vm->nomes_globais[i] && strcmp(vm->nomes_globais[i], nome) == 0) return i;
    return -1;
}

/* Mensagem pronta pra entrar entre aspas num JSON: escapa o que precisa e
 * CORTA no que cabe, sem partir um caractere UTF-8 no meio. */
/* Escapa `msg` pra dentro de uma string JSON. O que entra aqui é em parte o
 * PATH que o cliente mandou (o 404 o repete), e path é byte cru: um
 * `GET /%c0%ae/x` chegava decodificado como `\xC0\xAE`, saía copiado pro
 * corpo, e a resposta inteira deixava de ser UTF-8 válido — cliente JSON
 * nenhum lê isso. Então UTF-8 é VALIDADO na cópia: sequência inteira e bem
 * formada passa; byte solto, líder sem continuação, overlong (C0/C1, E0 com
 * 2º byte < A0, F0 com 2º < 90) e F5+ viram '?'. A cópia é por caractere
 * inteiro, então o corte no `cap` nunca cai no meio de um. */
static void jk_json_seg(const char *msg, char *out, size_t cap)
{
    size_t j = 0;
    const unsigned char *p = (const unsigned char *)(msg ? msg : "");
    while (*p) {
        if (j + 8 >= cap) break;
        unsigned char c = *p;
        if (c == '"' || c == '\\')  { out[j++] = '\\'; out[j++] = (char)c; p++; }
        else if (c == '\n')         { out[j++] = '\\'; out[j++] = 'n'; p++; }
        else if (c == '\r')         { out[j++] = '\\'; out[j++] = 'r'; p++; }
        else if (c == '\t')         { out[j++] = '\\'; out[j++] = 't'; p++; }
        else if (c < 0x20)          { j += (size_t)snprintf(out + j, cap - j, "\\u%04x", c); p++; }
        else if (c < 0x80)          { out[j++] = (char)c; p++; }
        else {
            int n = (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
            int ok = n > 0 && c != 0xC0 && c != 0xC1 && c < 0xF5;
            for (int k = 1; ok && k <= n; k++)
                if ((p[k] & 0xC0) != 0x80) ok = 0;     /* NUL aqui também reprova */
            if (ok && c == 0xE0 && p[1] < 0xA0) ok = 0;
            if (ok && c == 0xF0 && p[1] < 0x90) ok = 0;
            if (ok && j + (size_t)n + 1 < cap) {
                for (int k = 0; k <= n; k++) out[j++] = (char)p[k];
                p += n + 1;
            } else { out[j++] = '?'; p++; }
        }
    }
    out[j] = '\0';
}

/* Responde erro em JSON no formato do wrapper.
 *
 * O `snprintf` DEVOLVE o tamanho que a string TERIA, não o que coube (C99
 * 7.21.6.5). Este corpo era montado num `corpo[512]` e mandado com esse
 * retorno como tamanho: um 404 com URL de 9 KB saía com `Content-Length: 642`
 * e 130 bytes de PILHA — ponteiros crus, adeus ASLR — indo pro cliente. Sem
 * autenticação nenhuma, só uma URL comprida.
 *
 * Quem apontou foi o `jinker_bruto.pr`, que reprovava uma vez a cada seis
 * dizendo "FECHOU-CALADO". Não era conexão fechada: era o `.decode()` do teste
 * engasgando no lixo binário do fim da resposta. Vermelho intermitente escondeu
 * isso por dias — é a razão de a suíte não poder ter teste que oscila.
 *
 * Agora a mensagem entra escapada e cortada, e o tamanho enviado é o que
 * REALMENTE está no buffer. */
/* O arquivo pedido caiu DENTRO da raiz que ele podia sair?
 *
 * Os dois servidores de arquivo do jinker (`/static/` e o `static_folder` do
 * SPA) montavam o caminho concatenando a raiz com o path da URL. Concatenar
 * não é resolver: `GET /static/../../../../../../etc/passwd` virava um
 * caminho válido FORA da raiz, e o servidor o entregava com 200. Medido: saía
 * o `/etc/passwd`, e saía o PRÓPRIO `.pr` da aplicação — com o que estivesse
 * escrito nele. Qualquer app com jinker no ar publicava todo arquivo que o
 * processo conseguisse ler.
 *
 * Filtrar a string `".."` não resolve: `%2e%2e` chega decodificado, e link
 * simbólico sai da raiz sem nenhum `..` no caminho. Quem responde de verdade é
 * o `realpath`, que resolve `..`, `.` e symlink e devolve onde o caminho FOI
 * PARAR — e é isso que se compara com a raiz.
 *
 * Devolve 1 e escreve o caminho resolvido em `saida`; 0 = fora da raiz (ou não
 * existe, que aqui dá no mesmo: não se serve). */
/* Este nome pode sair pela rede, mesmo estando dentro da raiz?
 *
 * Estar na pasta publicada não basta, porque a pasta publicada quase nunca é
 * só o que o autor pensou que era. Medido com `static_folder="."`, que é o
 * erro de configuração mais comum que existe: saíam `/.git/config` com a URL
 * do repositório, `/.env` com a senha, e o `.pr` da aplicação inteiro.
 *
 * A regra, valendo DENTRO da raiz: nome começando em `.` não sai — `.git`,
 * `.env`, `.ssh`, `.htaccess`. A exceção é `.well-known`, que EXISTE pra ser
 * público: é por onde o Let's Encrypt valida o domínio, e bloquear ela
 * quebraria a emissão do certificado do próprio `oauth={tls:true}`.
 *
 * O que NÃO é regra, de propósito: extensão. Houve uma versão que barrava
 * `.pr` "porque servidor de estático não entrega código" — e ela quebrou o
 * `psl install`, que baixa pacote `.pr` de um registry servido por um
 * `static_folder` do próprio jinker (`teste/cli_roda.pr`). Publicar `.pr` é
 * uso da linguagem. O `.pr` da APLICAÇÃO não sai porque ele não está na
 * pasta publicada: travessia é barrada pelo `jk_sob_a_raiz`, e a `/static/`
 * é uma SUBPASTA ao lado do `.pr`, não a pasta dele. Quem aponta
 * `static_folder="."` está publicando o projeto, e a doc diz isso.
 *
 * `rel` é o caminho JÁ RESOLVIDO, relativo à raiz — então symlink apontando
 * pra um `.env` também cai aqui, não só o nome escrito na URL. */
static int jk_nome_publicavel(const char *rel)
{
    for (const char *p = rel; *p; ) {
        while (*p == '/') p++;
        if (!*p) break;
        const char *fim = strchr(p, '/');
        size_t len = fim ? (size_t)(fim - p) : strlen(p);
        if (p[0] == '.' && !(len == 11 && strncmp(p, ".well-known", 11) == 0))
            return 0;
        p = fim ? fim : p + len;
    }
    return 1;
}

static int jk_sob_a_raiz(const char *raiz, const char *cam, char *saida, size_t n)
{
    if (!raiz || !cam || !saida || n == 0) return 0;
    char *rr = realpath(raiz, NULL);
    if (!rr) return 0;
    char *rc = realpath(cam, NULL);
    if (!rc) { free(rr); return 0; }
    long lr = dentro_da_raiz(rr, rc);
    int ok = lr >= 0 && jk_nome_publicavel(rc + lr);
    if (ok) snprintf(saida, n, "%s", rc);
    free(rr); free(rc);
    return ok;
}

/* Pasta pedida: o `index.html` DELA, como o `FileServer` do Go ("use contents
 * of index.html for directory, if present") e o `http.server` do Python ("the
 * directory is checked for an index page"). Antes `GET /docs/` no
 * `static_folder` devolvia o index.html da RAIZ, e na `/static/` dava 404.
 * O index.html passa pelas mesmas travas do arquivo pedido (`jk_sob_a_raiz`:
 * dentro da raiz, link simbólico resolvido, nome com `.` não sai). Pasta sem
 * index.html não é listada. Devolve 1 e o caminho resolvido em `saida`. */
static int jk_index_da_pasta(const char *raiz, const char *pasta, char *saida, size_t n)
{
    char idx[PS_CAMINHO_MAX];
    struct stat st;
    return ps_vm_junta_caminho(idx, sizeof(idx), pasta, "index.html") == 0
        && jk_sob_a_raiz(raiz, idx, saida, n)
        && stat(saida, &st) == 0 && S_ISREG(st.st_mode);
}

static int jk_termina_em_barra(const char *path)
{
    size_t k = path ? strlen(path) : 0;
    return k > 0 && path[k - 1] == '/';
}

/* Pasta pedida sem a barra no fim: 301 pra mesma URL com a barra, como o Go
 * ("redirect if the directory name doesn't end in a slash"). Sem a barra, os
 * caminhos relativos do index.html da pasta apontariam pra pasta de cima.
 *
 * O Location é RELATIVO (o nome da pasta + "/"), como o `localRedirect` do Go:
 * absoluto, um pedido `//outro.site` viraria redirecionamento pra outro site.
 * O path chega decodificado, então volta codificado: byte fora do conjunto
 * seguro vira %XX, inclusive \r e \n, que no cabeçalho dividiriam a resposta. */
static void jk_redireciona_pasta(PhJkConn *c, const PhJkReq *hr)
{
    static const char HEX[] = "0123456789ABCDEF";
    const char *nome = strrchr(hr->path, '/');
    nome = nome ? nome + 1 : hr->path;
    char loc[PS_CAMINHO_MAX];
    size_t k = 0;
    for (const unsigned char *p = (const unsigned char *)nome; *p && k + 4 < sizeof(loc); p++) {
        unsigned char ch = *p;
        int seguro = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')
                     || ch == '-' || ch == '_' || ch == '.' || ch == '~';
        if (seguro) loc[k++] = (char)ch;
        else { loc[k++] = '%'; loc[k++] = HEX[ch >> 4]; loc[k++] = HEX[ch & 15]; }
    }
    loc[k++] = '/';
    loc[k] = '\0';
    /* a query vai junto (o Go também leva); ela vem crua da linha do pedido,
     * que não tem \r nem \n, mas a trava fica */
    const char *q = (hr->query && hr->query[0] && !strpbrk(hr->query, "\r\n")) ? hr->query : NULL;
    char extra[PS_CAMINHO_MAX + 2048];
    snprintf(extra, sizeof(extra), "Location: %s%s%.1900s\r\nAccess-Control-Allow-Origin: *\r\n",
             loc, q ? "?" : "", q ? q : "");
    ph_jk_responde(c, 301, NULL, "", 0, extra, hr->keep_alive);
}

/* `cabecalhos` = linhas extras já terminadas em "\r\n" (ou NULL). O 405 usa
 * pra mandar o `Allow:`, que a RFC 9110 exige nele. */
static void jk_erro_json_h(PhJkConn *c, int code, const char *msg, int keep,
                           const char *acao_origin, const char *cabecalhos)
{
    char seg[380];
    jk_json_seg(msg, seg, sizeof(seg));
    char corpo[512];
    int nc = snprintf(corpo, sizeof(corpo),
                      "{\"error\": true, \"code\": %d, \"message\": \"%s\"}", code, seg);
    if (nc < 0) nc = 0;
    if ((size_t)nc >= sizeof(corpo)) nc = (int)sizeof(corpo) - 1;
    /* `acao_origin` NULL = sem `Access-Control-Allow-Origin` nenhum: é o 403
     * de origem — recusa de origem não pode liberar origem (saía `*`). */
    char extra[768];
    if (acao_origin)
        snprintf(extra, sizeof(extra), "Access-Control-Allow-Origin: %s\r\n%s",
                 acao_origin, cabecalhos ? cabecalhos : "");
    else
        snprintf(extra, sizeof(extra), "%s", cabecalhos ? cabecalhos : "");
    ph_jk_responde(c, code, "application/json; charset=utf-8", corpo, (size_t)nc, extra, keep);
}
static void jk_erro_json(PhJkConn *c, int code, const char *msg, int keep,
                         const char *acao_origin)
{
    jk_erro_json_h(c, code, msg, keep, acao_origin, NULL);
}

/* VC E UMADESGRAÇA, REMOVI ESSE COMENTARIO EM MENÇÃO A FLASK, AQUI E MEU PENIS ENRIGESSIDO DESGRÇA, TEM FLAK NO SEU CU SATANASS*/
static int jk_chama_handler(VM *vm, Value handler, PSJReq *req, Value *ret)
{
    vm->jk_req = MK_OBJ(req);
    vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';

    /* Path params entram POR NOME no handler. A assinatura que decide é a do
     * proto no fim da cadeia: método ligado (o receptor ocupa o 1º parâmetro),
     * método trocado por decorador (o wrapper recebe o receptor e repassa),
     * closure ou funct. Entra o param cujo nome o proto declara — ou todos,
     * quando ele tem `**kwarg`, que é como um wrapper `(*args, **kwargs)`
     * repassa pro método de baixo. Antes só funct/closure recebia, e em
     * posição: um handler que é método não recebia nada e caía em "missing
     * argument", 500. */
    Value kn[32], kv[32];
    int nkw = 0;
    if (req && EH_DICT(req->params) && COMO_DICT(req->params)->count > 0) {
        Value f = handler;
        int ocupados = 0;
        for (int passo = 0; passo < 16 && EH_BOUND(f); passo++) {
            ocupados++;
            f = COMO_BOUND(f)->metodo;
        }
        if (EH_CLOSURE(f)) f = MK_FUNC(COMO_CLOSURE(f)->proto);
        if (f.t == V_FUNC && f.as.proto >= 0 && f.as.proto < vm->nprotos) {
            Proto *pr = &vm->protos[f.as.proto];
            PSDict *pd = COMO_DICT(req->params);
            for (int32_t e = 0; e < pd->usados; e++) {
                if (!pd->entradas[e].estado || !EH_STRING(pd->entradas[e].chave)) continue;
                const char *nm = COMO_STRING(pd->entradas[e].chave)->chars;
                int aceita = pr->slot_kwarg >= 0;
                for (int q = ocupados; !aceita && q < pr->nparams; q++)
                    if (pr->param_nomes && pr->param_nomes[q] && strcmp(pr->param_nomes[q], nm) == 0)
                        aceita = 1;
                if (!aceita) continue;
                if (nkw >= 32) {
                    snprintf(vm->erro, sizeof(vm->erro), "rota com path params demais (maximo 32)");
                    snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "TypeError");
                    vm->jk_req = MK_NULL();
                    return -1;
                }
                kn[nkw] = pd->entradas[e].chave;
                kv[nkw] = pd->entradas[e].valor;
                nkw++;
            }
        }
    }

    /* O jinker ESPERA o handler: `async funct` roda aqui, na fibra que atende
     * a conexão e com a requisição dela — é o `await handler()` do framework. */
    int rc = chama_valor_modo(vm, handler, NULL, 0, nkw ? kn : NULL, nkw ? kv : NULL, nkw, 1, ret);
    vm->jk_req = MK_NULL();
    return rc;
}

/* Atende UMA requisição HTTP. Devolve 1 pra manter keep-alive, 0 pra fechar
 * (erro ou Connection: close). */
int ps_jk_serve_uma(VM *vm, PSJinker *j, PhJkConn *c, PhJkReq *hr, const char *ip)
{
    /* PoolIp */
    if (j->poolip_on) {
        char motivo[128];
        if (!jk_poolip_check(j, ip, motivo, sizeof(motivo))) {
            char seg[180];
            jk_json_seg(motivo, seg, sizeof(seg));
            char corpo[256];
            /* mesmo cuidado do jk_erro_json: o retorno do snprintf é o que a
             * string TERIA, não o que coube */
            int nc = snprintf(corpo, sizeof(corpo),
                              "{\"error\": true, \"code\": 429, \"message\": \"%s\"}", seg);
            if (nc < 0) nc = 0;
            if ((size_t)nc >= sizeof(corpo)) nc = (int)sizeof(corpo) - 1;
            char extra[64];
            snprintf(extra, sizeof(extra), "Retry-After: %lld\r\n", (long long)j->ip_bloq * 86400);
            ph_jk_responde(c, 429, "application/json; charset=utf-8", corpo, (size_t)nc, extra, hr->keep_alive);
            return hr->keep_alive;
        }
    }

    const char *origin = ph_jk_header(hr, "Origin");
    if (!origin) origin = ph_jk_header(hr, "Referer");
    if (!origin) origin = "";

    /* OPTIONS: preflight CORS — com os métodos configurados pra ESTE app */
    if (strcmp(hr->metodo, "OPTIONS") == 0) {
        Value cors = EH_JCORS(j->cors) ? j->cors : jk_cors_singleton(vm);
        char metodos[256] = "GET, POST, PUT, PATCH, DELETE";
        if (EH_JCORS(cors)) {
            PSJCors *cc = COMO_JCORS(cors);
            int w = 0; metodos[0] = '\0';
            for (int i = 0; i < cc->nmetodos && w < (int)sizeof(metodos)-2; i++)
                w += snprintf(metodos + w, sizeof(metodos) - w, "%s%s", i ? ", " : "", cc->metodos[i]);
        }
        char extra[512];
        snprintf(extra, sizeof(extra),
                 "Access-Control-Allow-Origin: *\r\n"
                 "Access-Control-Allow-Methods: %s\r\n"
                 "Access-Control-Allow-Headers: Content-Type, Authorization\r\n", metodos);
        ph_jk_responde(c, 204, NULL, "", 0, extra, hr->keep_alive);
        return hr->keep_alive;
    }

    /* Fase 1 da ordem: rota LITERAL (sem `:param` nem `<param>`) ganha do
     * estático — caminho fixo é contrato explícito do autor. */
    PSDict *params = NULL;
    Value pv = MK_NULL();
    JkRota *rota = NULL;
    {
        const char *met = hr->metodo;
        for (int i = 0; i < j->nrotas; i++) {
            const char *pat = j->rotas[i].path;
            if (strchr(pat, ':') || strchr(pat, '<')) continue;
            if (strcmp(pat, hr->path) != 0) continue;
            /* HEAD é atendido pela rota de GET (RFC 9110: mesmos headers, sem
             * corpo). Uma rota que declare HEAD explicitamente casa uma vez. */
            int mok = 0;
            for (int k = 0; k < j->rotas[i].nmetodos; k++)
                if (strcasecmp(j->rotas[i].metodos[k], met) == 0) { mok = 1; break; }
            if (!mok && strcmp(met, "HEAD") == 0)
                for (int k = 0; k < j->rotas[i].nmetodos; k++)
                    if (strcasecmp(j->rotas[i].metodos[k], "GET") == 0) { mok = 1; break; }
            if (mok) { rota = &j->rotas[i]; break; }
        }
    }

    /* Fase 2: arquivo físico estático — `/static/` e o `static_folder` (SPA).
     * Vem ANTES da rota com parâmetro para um catch-all (`/<a1>`...) não
     * engolir os assets; e depois da rota literal, que continua vencendo.
     * O SPA só responde se o arquivo físico existe (o `index.html` do fallback
     * fica pro fim, como a doc diz). */
    if (!rota) {
        /* /static/ físico.
         *
         * A raiz é a pasta `static/` AO LADO DO `.pr`, não a do diretório de
         * onde o servidor foi chamado. Era o `getcwd`, e isso publicava a
         * `static/` de quem chamou: `cd /qualquer/lugar && pool app.pr`
         * servia `/qualquer/lugar/static/` — pasta que o autor do app nunca
         * viu. O `static_folder` (Tier 2b) já resolvia pelo diretório do
         * script; este era o único que não.
         *
         * Quem roda de dentro da pasta do app (o caso normal) não vê
         * diferença: lá os dois diretórios são o mesmo. */
        if (strncmp(hr->path, "/static/", 8) == 0) {
            char cam[PS_CAMINHO_MAX];
            char base[PS_CAMINHO_MAX];
            if (vm->dir_script[0]) snprintf(base, sizeof(base), "%s", vm->dir_script);
            else if (!getcwd(base, sizeof(base))) snprintf(base, sizeof(base), ".");
            /* o caminho que não cabe não é o arquivo pedido: 404 */
            int ncam = snprintf(cam, sizeof(cam), "%s/%s", base, hr->path + 1);
            /* E o caminho tem que TERMINAR dentro dela — ver `jk_sob_a_raiz`.
             * Sem isto o `..` no path saía da pasta. */
            char raiz[PS_CAMINHO_MAX];
            int nraiz = snprintf(raiz, sizeof(raiz), "%s/static", base);
            char seguro[PS_CAMINHO_MAX];
            char idx_pasta[PS_CAMINHO_MAX];
            struct stat st;
            const char *serve = NULL;
            if (ncam >= 0 && (size_t)ncam < sizeof(cam) && nraiz >= 0 && (size_t)nraiz < sizeof(raiz)
                && jk_sob_a_raiz(raiz, cam, seguro, sizeof(seguro))
                && stat(seguro, &st) == 0) {
                if (S_ISREG(st.st_mode)) serve = seguro;
                else if (S_ISDIR(st.st_mode) && jk_index_da_pasta(raiz, seguro, idx_pasta, sizeof(idx_pasta))) {
                    if (!jk_termina_em_barra(hr->path)) {
                        jk_redireciona_pasta(c, hr);
                        return hr->keep_alive;
                    }
                    serve = idx_pasta;
                }
            }
            if (serve) {
                char extra[128]; snprintf(extra, sizeof(extra), "Access-Control-Allow-Origin: *\r\n");
                int rs = ph_jk_serve_arquivo(c, hr, serve, ph_jk_mime(serve), extra, hr->keep_alive);
                if (rs != -2) return rs == 0 ? hr->keep_alive : 0;
            }
            char m404[700]; snprintf(m404, sizeof(m404), "arquivo não encontrado: %s", hr->path);
            jk_erro_json(c, 404, m404, hr->keep_alive, "*");
            return hr->keep_alive;
        }
        /* SPA static_folder: só arquivo físico (ou pasta com index.html dele) */
        if (j->static_folder) {
            /* static_url = prefixo de montagem. Default "/" (vazio) = raiz, como
             * sempre foi (não obrigatório). "/app" monta os arquivos só sob ele;
             * fora do prefixo, o static_folder não responde (cai no 404). */
            const char *su = j->static_url ? j->static_url : "/";
            char prefixo[256]; size_t pl = 0;
            for (const char *q = su; *q && pl < sizeof(prefixo) - 1; q++) prefixo[pl++] = *q;
            while (pl > 0 && prefixo[pl - 1] == '/') pl--;   /* rstrip '/' */
            prefixo[pl] = '\0';
            const char *rel = NULL;
            if (pl == 0)                                       rel = hr->path + (hr->path[0] == '/' ? 1 : 0);
            else if (strcmp(hr->path, prefixo) == 0)           rel = "";
            else if (strncmp(hr->path, prefixo, pl) == 0 && hr->path[pl] == '/') rel = hr->path + pl + 1;

            char base[PS_CAMINHO_MAX]; int achou_base = 0;
            /* caminho ABSOLUTO vale como está: `acha_em` sempre junta com uma
             * raiz, e "/dir/x" + "/tmp/front" nunca existe — antes um
             * static_folder absoluto caía calado no 404. */
            if (rel && ps_caminho_absoluto(j->static_folder)) {
                struct stat sb;
                if (stat(j->static_folder, &sb) == 0 && S_ISDIR(sb.st_mode)) {
                    snprintf(base, sizeof(base), "%s", j->static_folder);
                    achou_base = 1;
                }
            }
            if (!achou_base && rel) {
                if (vm->dir_script[0] && acha_em(vm->dir_script, j->static_folder, 1, base, sizeof(base), 0) == 0) achou_base = 1;
                else { char cwd[PS_CAMINHO_MAX]; if (getcwd(cwd, sizeof(cwd)) && acha_em(cwd, j->static_folder, 1, base, sizeof(base), 0) == 0) achou_base = 1; }
            }
            if (achou_base) {
                /* cortado, o pedido resolveria OUTRO arquivo da pasta: o que
                 * não cabe é URL desconhecida */
                char cam[PS_CAMINHO_MAX];
                int cabe = ps_vm_junta_caminho(cam, sizeof(cam), base, rel) == 0;
                struct stat st;
                const char *serve = NULL; char seguro[PS_CAMINHO_MAX];
                /* mesma trava do `/static/`: o pedido tem que RESOLVER dentro
                 * do static_folder. */
                char idx_pasta[PS_CAMINHO_MAX];
                if (cabe && jk_sob_a_raiz(base, cam, seguro, sizeof(seguro)) && stat(seguro, &st) == 0) {
                    if (S_ISREG(st.st_mode)) serve = seguro;
                    else if (S_ISDIR(st.st_mode) && jk_index_da_pasta(base, seguro, idx_pasta, sizeof(idx_pasta))) {
                        /* a raiz da montagem (`/app` com static_url="/app", ou
                         * `/`) serve o index.html sem redirecionar, como o
                         * static_url.md promete; o 301 é pra pasta de dentro */
                        if (rel[0] && !jk_termina_em_barra(hr->path)) {
                            jk_redireciona_pasta(c, hr);
                            return hr->keep_alive;
                        }
                        serve = idx_pasta;
                    }
                }
                if (serve) {
                    char extra[128]; snprintf(extra, sizeof(extra), "Access-Control-Allow-Origin: *\r\n");
                    int rs = ph_jk_serve_arquivo(c, hr, serve, ph_jk_mime(serve), extra, hr->keep_alive);
                    if (rs != -2) return rs == 0 ? hr->keep_alive : 0;
                }
            }
        }
    }

    /* Fase 3: rota com parâmetro (`:id`, `<id>`) — o catch-all e as dinâmicas. */
    const char *metodos_tenta[2] = { hr->metodo, NULL };
    if (strcmp(hr->metodo, "HEAD") == 0) metodos_tenta[1] = "GET";
    for (int t = 0; t < 2 && !rota; t++) {
        const char *met = metodos_tenta[t];
        if (!met) break;
        for (int i = 0; i < j->nrotas; i++) {
            const char *pat = j->rotas[i].path;
            if (!strchr(pat, ':') && !strchr(pat, '<')) continue;
            /* método tem que casar (como o _find_route) */
            int mok = 0;
            for (int k = 0; k < j->rotas[i].nmetodos; k++)
                if (strcasecmp(j->rotas[i].metodos[k], met) == 0) { mok = 1; break; }
            if (!mok) continue;
            if (!params) {
                params = ps_vm_novo_dict(vm, 2);
                pv = params ? MK_OBJ(params) : MK_NULL();
                if (params && ps_vm_fixa_raiz(vm, pv) != 0) return 0;
            } else dict_limpa(params);
            if (jk_casa(vm, pat, hr->path, params)) { rota = &j->rotas[i]; break; }
        }
    }

    /* Nenhuma rota casou método E path. Se o PATH existe com OUTRO método, a
     * resposta é 405, não 404 — e o motivo é prático: o front escreveu
     * `fetch(url)` (GET) numa rota que o back declarou `post`, e o 404 mandava
     * ele procurar a URL errada, quando a URL estava certa e o método não. O
     * `Allow:` diz o que a rota aceita (RFC 9110 exige o cabeçalho no 405), e
     * a mensagem repete no corpo pra quem lê o JSON e não o header.
     *
     * A varredura é por PATH só, juntando os métodos de TODAS as rotas que
     * casam — um mesmo path pode estar em duas rotas (`get` numa, `post` na
     * outra), e o `Allow` tem que listar as duas. */
    if (!rota && j->nrotas > 0 && j->rotas != NULL) {
        char permitidos[256]; int wp = 0; permitidos[0] = '\0';
        for (int i = 0; i < j->nrotas; i++) {
            const char *pat = j->rotas[i].path;
            if (!strchr(pat, ':') && !strchr(pat, '<')) {
                if (strcmp(pat, hr->path) != 0) continue;
            } else {
                if (!params) {
                    params = ps_vm_novo_dict(vm, 2);
                    pv = params ? MK_OBJ(params) : MK_NULL();
                    if (params && ps_vm_fixa_raiz(vm, pv) != 0) return 0;
                } else dict_limpa(params);
                if (!jk_casa(vm, pat, hr->path, params)) continue;
            }
            for (int k = 0; k < j->rotas[i].nmetodos; k++) {
                const char *m = j->rotas[i].metodos[k];
                /* sem repetir: `GET` de duas rotas no mesmo path entra uma vez */
                int ja = 0;
                for (const char *p = permitidos; *p && !ja; ) {
                    size_t lm = strlen(m);
                    if (strncasecmp(p, m, lm) == 0 && (p[lm] == ',' || p[lm] == '\0')) ja = 1;
                    p = strchr(p, ',');
                    if (!p) break;
                    p += 2;                                   /* pula ", " */
                }
                if (ja || wp >= (int)sizeof(permitidos) - 2) continue;
                wp += snprintf(permitidos + wp, sizeof(permitidos) - wp, "%s%s", wp ? ", " : "", m);
            }
        }
        if (wp > 0) {
            if (params) vm->sp--;
            char msg[600];
            snprintf(msg, sizeof(msg), "método inválido: %s %s — a rota aceita %s",
                     hr->metodo, hr->path, permitidos);
            char cab[320];
            snprintf(cab, sizeof(cab), "Allow: %s\r\nAccess-Control-Allow-Methods: %s\r\n",
                     permitidos, permitidos);
            jk_erro_json_h(c, 405, msg, hr->keep_alive, "*", cab);
            return hr->keep_alive;
        }
    }

    /* Fase 4: fallback SPA — URL desconhecida do `static_folder` vira o
     * `index.html` da raiz (só com static_folder), antes do 404. */
    if (!rota && j->static_folder) {
        char base[PS_CAMINHO_MAX]; int achou_base = 0;
        const char *su = j->static_url ? j->static_url : "/";
        char prefixo[256]; size_t pl = 0;
        for (const char *q = su; *q && pl < sizeof(prefixo) - 1; q++) prefixo[pl++] = *q;
        while (pl > 0 && prefixo[pl - 1] == '/') pl--;
        prefixo[pl] = '\0';
        int sob = (pl == 0) || (strcmp(hr->path, prefixo) == 0)
                  || (strncmp(hr->path, prefixo, pl) == 0 && hr->path[pl] == '/');
        if (sob) {
            if (ps_caminho_absoluto(j->static_folder)) {
                struct stat sb;
                if (stat(j->static_folder, &sb) == 0 && S_ISDIR(sb.st_mode)) {
                    snprintf(base, sizeof(base), "%s", j->static_folder);
                    achou_base = 1;
                }
            }
            if (!achou_base && vm->dir_script[0] && acha_em(vm->dir_script, j->static_folder, 1, base, sizeof(base), 0) == 0) achou_base = 1;
            if (!achou_base) { char cwd[PS_CAMINHO_MAX]; if (getcwd(cwd, sizeof(cwd)) && acha_em(cwd, j->static_folder, 1, base, sizeof(base), 0) == 0) achou_base = 1; }
        }
        if (achou_base) {
            char idx[PS_CAMINHO_MAX]; struct stat st;
            if (ps_vm_junta_caminho(idx, sizeof(idx), base, "index.html") == 0 && stat(idx, &st) == 0) {
                char extra[128]; snprintf(extra, sizeof(extra), "Access-Control-Allow-Origin: *\r\n");
                int rs = ph_jk_serve_arquivo(c, hr, idx, ph_jk_mime(idx), extra, hr->keep_alive);
                if (rs != -2) return rs == 0 ? hr->keep_alive : 0;
            }
        }
    }

    if (!rota) {
        if (params) vm->sp--;
        char msg[600]; snprintf(msg, sizeof(msg), "rota não encontrada: %s %s", hr->metodo, hr->path);
        jk_erro_json(c, 404, msg, hr->keep_alive, "*");
        return hr->keep_alive;
    }

    /* origem permitida? A lista é a da rota (`auth=`, ou a do cors do app
     * copiada no registro); o modo (`local=`) é o da config do app NA HORA
     * do pedido. */
    const char *sec = ph_jk_header(hr, "Sec-Fetch-Site");
    Value cfgv = jk_cors_do_app(vm, MK_OBJ(j));
    int local = EH_JCORS(cfgv) ? COMO_JCORS(cfgv)->local : 1;
    if (!jk_origem_ok(rota->auth, rota->nauth, local, origin, sec)) {
        if (params) vm->sp--;
        char msg[600]; snprintf(msg, sizeof(msg), "Origem não autorizada: %s", origin[0] ? origin : "(sem origin)");
        /* NULL = sem Access-Control-Allow-Origin: saía `*` numa recusa de origem */
        jk_erro_json(c, 403, msg, hr->keep_alive, NULL);
        return hr->keep_alive;
    }

    char acao[512]; jk_acao_origin(rota, local, origin, acao, sizeof(acao));

    /* monta a requisição */
    PSJReq *req = jk_monta_req(vm, hr, params);
    if (!req) { if (params) vm->sp--; jk_erro_json(c, 500, "Erro interno do servidor", hr->keep_alive, "*"); return hr->keep_alive; }
    Value reqv = MK_OBJ(req);
    if (ps_vm_fixa_raiz(vm, reqv) != 0) { if (params) vm->sp--; return 0; }

    /* middleware da rota, se houver: roda mw(req, res); barra devolvendo um
     * JinkerResponse ou a tupla (corpo, status). Deixa passar com `pass` (ou
     * qualquer retorno que não seja resposta).
     *
     * `middleware=app.middleware` é a forma da doc, e ela chega aqui como o
     * MÉTODO LIGADO `app.middleware` — chamar isso devolveria um registrador,
     * não uma resposta, e o middleware nunca barrava nada. Resolve pro handler
     * que o `@app.middleware()` guardou. */
    Value mw = rota->middleware;
    if (EH_METNAT(mw)) {
        PSMetodoNat *bm = (PSMetodoNat *)mw.as.obj;
        if (bm->tabela == T_MET_JINKER && EH_JINKER(bm->alvo)
            && METODOS_JINKER[bm->idx].fn == met_jk_middleware)
            mw = COMO_JINKER(bm->alvo)->mw_handler;
    }
    if (mw.t != V_NULL && mw.t != V_UNSET && !EH_JINKER(mw)) {
        /* 0 args, igual à rota: o middleware lê `jinker.request` do contexto.
         * Antes ele era chamado com (req, res) e a assinatura da doc não tem
         * parâmetro — dava "argumentos demais" e o erro morria aqui, calado. */
        Value mret;
        int chamou = (jk_chama_handler(vm, mw, req, &mret) == 0);
        /* a doc promete `return jsonify(...), 401`: a tupla (corpo, status)
         * barra igual à de uma rota, pela mesma função; a que não vira
         * resposta é erro do middleware (jinker-6) */
        if (chamou && EH_TUPLA(mret) && COMO_LIST(mret)->len == 2
            && jk_resposta_da_tupla(vm, mret, &mret) != 0)
            chamou = 0;
        if (!chamou) {
            /* Middleware que ERRA não deixa a requisição passar: é a checagem
             * de acesso da rota. Antes o erro só aparecia com `debug` e o
             * handler rodava como se o middleware tivesse aprovado. */
            fprintf(stderr, "[jinker] erro no middleware %s: %s\n", rota->path, vm->erro);
            fflush(stderr);
            vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';
            vm->sp--;
            jk_erro_json(c, 500, "Erro interno do servidor", hr->keep_alive, "*");
            return hr->keep_alive;
        }
        if (EH_JRESP(mret)) {
            PSJResp *r = COMO_JRESP(mret);
            const char *corpo = EH_STRING(r->corpo) ? COMO_STRING(r->corpo)->chars
                              : EH_BYTES(r->corpo) ? COMO_BYTES(r->corpo)->chars : "";
            size_t nco = EH_STRING(r->corpo) ? (size_t)COMO_STRING(r->corpo)->len
                       : EH_BYTES(r->corpo) ? (size_t)COMO_BYTES(r->corpo)->len : 0;
            char extra[256];
            snprintf(extra, sizeof(extra),
                     "Access-Control-Allow-Origin: *\r\n"
                     "Access-Control-Allow-Methods: GET, POST, PUT, PATCH, DELETE, OPTIONS\r\n"
                     "Access-Control-Allow-Headers: Content-Type, Authorization\r\n");
            ph_jk_responde(c, r->status, r->ctype, corpo, nco, extra, hr->keep_alive);
            vm->sp--; if (params) { }
            return hr->keep_alive;
        }
    }

    /* MODEL: valida o corpo ANTES do handler.
     *
     * A linguagem já tem `model` com validação no `==`; aqui ela vira a porta
     * de entrada da rota. Corpo torto responde 422 dizendo QUAL campo e por
     * quê, e o handler nem roda — que é o ponto: sem isto, toda rota começa
     * com o mesmo bloco de `if` conferindo o que já está declarado no model. */
    if (EH_MODEL(rota->model)) {
        Value corpo_json = MK_NULL();
        PSJReq *rq = req;
        if (rq && EH_BYTES(rq->corpo) && COMO_BYTES(rq->corpo)->len > 0) {
            /* MESMO caminho do `request.get_json()` — uma segunda leitura de
             * JSON aqui poderia aceitar o que aquele recusa. */
            Value um[1] = { jk_str_val(vm, COMO_BYTES(rq->corpo)->chars) };
            /* JSON inválido não é erro de model: é 400, e quem diz é o parser */
            if (ps_vm_json_parse_texto(vm, um, 1, &corpo_json) != 0) {
                vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';
                vm->sp--;
                jk_erro_json(c, 400, "corpo nao e JSON valido", hr->keep_alive, "*");
                return hr->keep_alive;
            }
        }
        char campo[128], motivo[192];
        if (!model_valida_detalhe(COMO_MODEL(rota->model), &corpo_json,
                                  campo, sizeof(campo), motivo, sizeof(motivo))) {
            char msg[400];
            if (campo[0]) snprintf(msg, sizeof(msg), "campo '%.100s': %.200s", campo, motivo);
            else          snprintf(msg, sizeof(msg), "%.300s", motivo);
            vm->sp--;
            jk_erro_json(c, 422, msg, hr->keep_alive, "*");
            return hr->keep_alive;
        }
    }

    /* chama o handler */
    Value ret;
    int rc = jk_chama_handler(vm, rota->handler, req, &ret);
    /* Handler que devolve Null = sucesso SEM CORPO -> 204, que é o que a doc
     * promete e o que o HTTP quer dizer. Antes saía 400 "Requisição inválida",
     * que culpa o CLIENTE por algo que foi decisão do handler. */
    if (rc == 0 && (ret.t == V_NULL || ret.t == V_UNSET)) {
        vm->sp--;
        char extra204[600];
        snprintf(extra204, sizeof(extra204), "Access-Control-Allow-Origin: %s\r\n", acao);
        ph_jk_responde(c, 204, NULL, "", 0, extra204, hr->keep_alive);
        return hr->keep_alive;
    }

    /* o erro do handler e o retorno que não vira resposta saem do mesmo
     * jeito: a frase no terminal e 500 */
    int status; const char *ctype = "text/plain; charset=utf-8";
    const char *corpo = ""; size_t ncorpo = 0;
    Value guarda = MK_NULL(); Value *extra_h = NULL; Value *cookies = NULL;
    if (rc != 0 || jk_converte_retorno(vm, ret, &status, &ctype, &corpo, &ncorpo, &guarda, &extra_h, &cookies) != 0) {
        fprintf(stderr, "[jinker] erro no handler %s: %s\n", rota->path, vm->erro);
        vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';
        vm->sp--;
        jk_erro_json(c, 500, "Erro interno do servidor", hr->keep_alive, "*");
        return hr->keep_alive;
    }
    (void)guarda;

    /* método join pros headers */
    char metodos[256]; int w = 0; metodos[0] = '\0';
    for (int i = 0; i < rota->nmetodos && w < (int)sizeof(metodos)-2; i++)
        w += snprintf(metodos + w, sizeof(metodos) - w, "%s%s", i ? ", " : "", rota->metodos[i]);
    /* O `extra` é montado em três pedaços, nesta ordem:
     *   1) o que o HANDLER devolveu (pode repetir nome: vale o dele);
     *   2) o `Set-Cookie`, um por cookie;
     *   3) a CORS do RODAPÉ — vem por último pra não sobrescrever nada que o
     *      handler escolheu, e só a linha que ele não devolveu.
     * Nome repetido no fim é riscado: o valor que fica é o de cima. */
    char extra[1400];
    w = 0;
    if (extra_h && EH_DICT(*extra_h)) {
        PSDict *hd = COMO_DICT(*extra_h);
        for (int i = 0; i < hd->usados && w < (int)sizeof(extra)-2; i++) {
            if (hd->entradas[i].estado != 1) continue;
            if (EH_STRING(hd->entradas[i].chave) && EH_STRING(hd->entradas[i].valor))
                w += snprintf(extra + w, sizeof(extra) - w, "%s: %s\r\n",
                              COMO_STRING(hd->entradas[i].chave)->chars,
                              COMO_STRING(hd->entradas[i].valor)->chars);
        }
    }
    /* Um `Set-Cookie` POR COOKIE — é o único cabeçalho de resposta que se
     * repete, e por isso ele não passa pelo dict acima. */
    if (cookies && EH_SEQ(*cookies)) {
        PSList *cl = COMO_LIST(*cookies);
        for (int i = 0; i < cl->len && w < (int)sizeof(extra) - 2; i++) {
            if (!EH_STRING(cl->itens[i])) continue;
            w += snprintf(extra + w, sizeof(extra) - w, "Set-Cookie: %s\r\n",
                          COMO_STRING(cl->itens[i])->chars);
        }
    }
    /* 3) a CORS do servidor, no rodapé: só a linha que o handler não devolveu */
    {
        const char *cors_srv[3] = { acao, metodos, "Content-Type, Authorization" };
        const char *cors_nome[3] = { "Access-Control-Allow-Origin", "Access-Control-Allow-Methods",
                                     "Access-Control-Allow-Headers" };
        for (int k = 0; k < 3; k++) {
            size_t ln = strlen(cors_nome[k]);
            int repetido = 0;
            for (char *p = extra; p < extra + w && *p; ) {
                char *fim = strstr(p, "\r\n");
                if (!fim) break;
                char *col = memchr(p, ':', (size_t)(fim - p));
                if (col && (size_t)(col - p) == ln && strncasecmp(p, cors_nome[k], ln) == 0) { repetido = 1; break; }
                p = fim + 2;
            }
            if (!repetido && w < (int)sizeof(extra) - 2)
                w += snprintf(extra + w, sizeof(extra) - w, "%s: %s\r\n", cors_nome[k], cors_srv[k]);
        }
    }
    /* `snprintf` devolve o que a string TERIA — se estourou, o buffer está
     * truncado no meio de um cabeçalho. Mandar isso é resposta malformada;
     * cortar no último `\r\n` inteiro é o pior caso honesto. */
    if (w >= (int)sizeof(extra)) {
        int corte = (int)sizeof(extra) - 1;
        while (corte > 0 && !(extra[corte - 1] == '\n' && corte >= 2 && extra[corte - 2] == '\r')) corte--;
        extra[corte] = '\0';
    }
    ph_jk_responde(c, status, ctype, corpo, ncorpo, extra, hr->keep_alive);
    vm->sp--;   /* solta req */
    return hr->keep_alive;
}


/* ── epoll: readiness O(1) pra segurar MUITA conexão ociosa ───────────────
 * poll() é O(n): relê a lista inteira a cada evento -> com milhares de
 * keep-alive ociosas o throughput despenca (medido: 4300->213 rps com 8k
 * ociosas). O epoll registra o fd UMA vez e só devolve os PRONTOS -> conexão
 * ociosa não custa nada. É a mesma peça que o libuv/Node usa.
 * (os tipos EPW_ e g_jk_epfd ficam mais acima, junto das estruturas da jinker.) */
static int g_ep_lhttp = EPW_LHTTP;          /* watcher do listen HTTP (só o tipo importa) */

typedef struct HttpConn {
    int    tipo;             /* EPW_HTTP — PRIMEIRO campo: dispatch por data.ptr */
    PhJkConn *c;
    char   ip[64];
    time_t visto;
    Fiber *fib;              /* fibra servindo esta conexão (NULL = ociosa) */
    int    armado;          /* 1 = registrado com EPOLLIN */
    int    na_fila;         /* 1 = esperando fibra livre (pool cheio) */
    int    idx;             /* posição em conns[] (remoção O(1)) */
} HttpConn;

typedef struct {
    int epfd;
    PSJinker *j;
    void *ssl_ctx;
    int fd;
    HttpConn **conns; int nconns, cap_conns;   /* TODAS as conns HTTP (sweep de ocioso) */
    HttpConn **fila;  int nfila,  cap_fila;    /* conns esperando fibra (pool cheio) */
} SrvLoop;

static void http_arma(SrvLoop *s, HttpConn *h, int on)
{
    ps_ev_arma(s->epfd, ph_jk_fd(h->c), h, on);
    h->armado = on;
}

static void http_remove(SrvLoop *s, HttpConn *h)
{
    if (h->tipo == EPW_MORTO) return;          /* já enterrado nesta volta */
    ps_ev_tira(s->epfd, ph_jk_fd(h->c));
    ph_jk_close(h->c);
    int i = h->idx;
    s->conns[i] = s->conns[--s->nconns];
    s->conns[i]->idx = i;
    /* marca e adia: o lote de eventos desta volta ainda pode apontar pra cá, e
     * a fila de espera (`fila`) também guarda o ponteiro */
    h->tipo = EPW_MORTO;
    ep_morre(h);
}

/* Põe a conexão na fila dos que esperam vez. Devolve 0, ou -1 se a fila não
 * cabe. A fila é drenada a cada volta do laço (`http_drena_fila`). */
static int http_enfileira(SrvLoop *s, HttpConn *h)
{
    if (h->na_fila) return 0;
    if (s->nfila + 1 > s->cap_fila) {
        int nc = s->cap_fila ? s->cap_fila * 2 : 32;
        HttpConn **nf = realloc(s->fila, sizeof(HttpConn *) * (size_t)nc);
        if (nf) { s->fila = nf; s->cap_fila = nc; }
    }
    if (s->nfila >= s->cap_fila) return -1;
    s->fila[s->nfila++] = h; h->na_fila = 1;
    return 0;
}

/* depois de rodar/retomar a fibra `f` (dona = h): se terminou, re-arma
 * (keep-alive) ou fecha; se cedeu (sleep), segue ocupada. */
static void http_pos_fibra(SrvLoop *s, HttpConn *h, Fiber *f)
{
    if (f->status != FIB_PRONTA) return;      /* cedeu: segue ocupada */
    int fechar = (!f->leu) || (!f->rc) || (!f->keep_alive);
    h->fib = NULL; fib_libera(f);
    if (fechar) { http_remove(s, h); return; }

    h->visto = time(NULL);
    /* PIPELINING: duas requisições num único `write` chegam juntas; a primeira
     * foi consumida e a segunda está NO BUFFER. Re-armar no epoll e esperar
     * dados novos é esperar pra sempre — o dado já saiu do socket. Era isso
     * que fazia duas requisições coladas renderem UMA resposta, enquanto as
     * mesmas duas em writes separados rendiam as duas.
     *
     * Vai pra fila em vez de servir aqui: a fila é drenada nesta mesma volta
     * do laço e não empilha quadro de pilha por requisição do pipeline. */
    if (ph_jk_conn_pendente(h->c)) {
        http_arma(s, h, 0);                   /* desarma: não depende do epoll */
        if (http_enfileira(s, h) != 0) http_remove(s, h);   /* fila cheia: fecha */
        return;
    }
    ph_jk_conn_solta_buf(h->c);               /* ociosa: solta o buffer de 16KB */
    http_arma(s, h, 1);
}

/* serve UMA requisição de `h` numa fibra. Pool cheio -> enfileira (back-pressure). */
static void http_serve(VM *vm, SrvLoop *s, HttpConn *h)
{
    Fiber *f = fib_pega(vm, s->j, h->c, h->ip);
    if (!f) {
        http_arma(s, h, 0);       /* desarma: não re-dispara enquanto espera slot */
        http_enfileira(s, h);
        return;
    }
    h->fib = f; f->dono = h; http_arma(s, h, 0);   /* ocupada: desarma durante o serve */
    fib_resume(vm, f);
    http_pos_fibra(s, h, f);
}

/* drena a fila de pendentes enquanto houver slot de fibra livre */
static void http_drena_fila(VM *vm, SrvLoop *s)
{
    while (s->nfila > 0) {
        int livre = 0;
        for (int i = 0; i < g_nfibs; i++) if (!g_fibs[i]->usada) { livre = 1; break; }
        if (g_nfibs < FIB_HARD) livre = 1;   /* pode crescer o pool */
        if (!livre) break;
        HttpConn *h = s->fila[--s->nfila]; h->na_fila = 0;
        if (h->tipo == EPW_MORTO) continue;    /* fechou antes de chegar a vez */
        http_serve(vm, s, h);
    }
}

static int jk_app_run(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    PSJinker *j = COMO_JINKER(alvo);
    /* debug, host, port, reload, workers: o tipo de cada um já vem conferido
     * pela linha do `app` em JK_CHAMAVEIS; aqui, a faixa. A porta tem 16
     * bits, como no `sockets`: 70000 escutava na 4464 e o terminal dizia
     * 70000 (jinker-14). `workers` acima de 256 virava 256, calado. */
    int64_t porta64 = 2000, workers64 = 1;
    if (n >= 3 && args[2].t != V_UNSET) ps_vm_arg_inteiro(args[2], &porta64);
    if (porta64 < 0 || porta64 > 65535) MERRO(vm, "OverflowError", "app(): port must be 0-65535");
    if (n >= 5 && args[4].t != V_UNSET) ps_vm_arg_inteiro(args[4], &workers64);
    if (workers64 < 1 || workers64 > 256)
        MERRO(vm, "ValueError", "app(): workers fora da faixa 1..256: %lld", (long long)workers64);
    j->debug = (n >= 1 && args[0].t == V_BOOL && args[0].as.b);
    const char *host = (n >= 2 && EH_STRING(args[1])) ? COMO_STRING(args[1])->chars : "127.0.0.1";
    int porta = (int)porta64;

    /* TLS */
    void *ssl_ctx = NULL;
    const char *proto = "http";
    if (j->usa_tls) {
        /* do tamanho do sistema: o `Jinker()` já recusa cert e key maiores, e
         * em 1024 bytes um caminho maior carregava OUTRO arquivo */
        char cert[PS_CAMINHO_MAX], key[PS_CAMINHO_MAX], erro[256];
        if (j->cert && j->cert[0]) {
            snprintf(cert, sizeof(cert), "%s", j->cert);
            if (j->key && j->key[0]) {
                /* chave explícita — o caso do Let's Encrypt (privkey.pem) */
                snprintf(key, sizeof(key), "%s", j->key);
            } else {
                /* sem key=: procura <mesmo_nome sem ext>.key ao lado (como o
                 * interpretador); se não achar, assume cert+chave no MESMO PEM. */
                snprintf(key, sizeof(key), "%s", j->cert);
                const char *ponto = strrchr(j->cert, '.');
                const char *barra = ps_ultimo_sep(j->cert);
                if (ponto && (!barra || ponto > barra)) {
                    char cand[PS_CAMINHO_MAX];
                    int base = (int)(ponto - j->cert);
                    int nc = snprintf(cand, sizeof(cand), "%.*s.key", base, j->cert);
                    struct stat ks;
                    if (nc > 0 && (size_t)nc < sizeof(cand) && stat(cand, &ks) == 0)
                        snprintf(key, sizeof(key), "%s", cand);
                }
            }
        } else {
            snprintf(cert, sizeof(cert), ".jinkerTls");
            snprintf(key, sizeof(key), ".jinkerTls.key");
            struct stat st;
            if (stat(cert, &st) != 0) {
                fprintf(stderr, "[Jinker:warn] Certificado TLS não encontrado. Gerando self-signed.\n");
                if (ph_jk_tls_autogera(cert, key, erro, sizeof(erro)) != 0)
                    fprintf(stderr, "[Jinker:erro] %s\n", erro);
            }
        }
        ssl_ctx = ph_jk_tls_ctx(cert, key, erro, sizeof(erro));
        if (ssl_ctx) proto = "https";
        else fprintf(stderr, "[Jinker:erro] %s\n", erro);
    }

    char erro[256];
#if defined(PS_SO_WINDOWS)
    /* worker no Windows: o socket de escuta vem do pai (não há fork) */
    int w_indice = -1;
    int fd = ps_w_jk_socket_herdado(&w_indice);
    if (fd == -2) {
        int e = errno;
        if (ssl_ctx) ph_jk_tls_ctx_solta(ssl_ctx);
        BERRO(vm, "NetworkError", "worker do jinker: o socket de escuta nao chegou (%s)", strerror(e));
    }
    if (fd < 0) fd = ph_jk_listen(host, porta, erro, sizeof(erro));
#else
    int fd = ph_jk_listen(host, porta, erro, sizeof(erro));
#endif
    if (fd < 0) { if (ssl_ctx) ph_jk_tls_ctx_solta(ssl_ctx); BERRO(vm, "NetworkError", "%s", erro); }
    /* Multi-processo (prefork): workers>1 forka N processos que dividem o
     * socket HTTP (o kernel balanceia o accept()). Cada worker tem a PRÓPRIA
     * VM (o fork copia tudo) — sem thread, sem GC concorrente, sem corrida. */
    int workers = (int)workers64;

#if defined(PS_SO_WINDOWS)
    /* Sem fork: cada worker é o programa rodado de novo, que chega até aqui e
     * recebe o socket (acima). O pai só supervisiona. */
    if (workers > 1 && w_indice >= 0) {
        /* worker: cai pro laço de servir */
    } else if (workers > 1) {
        printf("[jinker] multi-processo: %d workers em %s://%s:%d\n", workers, proto, host, porta);
        fflush(stdout);
        PsWProc kids[256];
        int nk = 0;
        for (int w = 0; w < workers; w++) {
            if (ps_w_jk_worker(fd, w, &kids[nk]) != 0) break;
            nk++;
        }
        signal(SIGINT, jk_sigint);
        signal(SIGBREAK, jk_sigint);
        g_jk_parar = 0;
        ps_w_jk_espera_workers(kids, nk, &g_jk_parar);
        ps_sock_fecha(fd);
        if (ssl_ctx) ph_jk_tls_ctx_solta(ssl_ctx);
        *out = MK_NULL();
        return 0;
    }
#else
    if (workers > 1) {
        printf("[jinker] multi-processo: %d workers em %s://%s:%d\n", workers, proto, host, porta);
        fflush(stdout);
        pid_t kids[256]; int nk = 0, eh_filho = 0;
        for (int w = 0; w < workers; w++) {
            pid_t pid = fork();
            if (pid < 0) break;
            if (pid == 0) {
                eh_filho = 1;
                /* fork() só copia a thread que chamou: as threads do pool NÃO
                 * vêm junto. Zera o estado pra cada worker recriar o seu pool
                 * na 1ª query (senão jobs submetidos nunca rodariam). */
                ps_vm_fib_pool_reset_apos_fork();
                break;
            }
            kids[nk++] = pid;
        }
        if (!eh_filho) {
            /* PAI: só supervisiona; Ctrl+C/TERM derruba os filhos. */
            struct sigaction sp; memset(&sp, 0, sizeof(sp));
            sp.sa_handler = jk_sigint; sigaction(SIGINT, &sp, NULL); sigaction(SIGTERM, &sp, NULL);
            g_jk_parar = 0;
            while (!g_jk_parar) { int st; if (waitpid(-1, &st, 0) < 0 && errno != EINTR) break; }
            for (int i = 0; i < nk; i++) kill(kids[i], SIGTERM);
            for (int i = 0; i < nk; i++) { int st; waitpid(kids[i], &st, 0); }
            close(fd);
            if (ssl_ctx) ph_jk_tls_ctx_solta(ssl_ctx);
            *out = MK_NULL();
            return 0;
        }
        /* FILHO: cai pro loop de servir abaixo. */
    }
#endif

    /* o `Server` da resposta sai daqui pra a lib, uma vez, antes de escutar */
    ph_jk_servidor(j->servidor);
    /* injeta o proxy request no slot global correspondente */
    int slot_req = jk_slot_global(vm, "request");
    if (slot_req >= 0) vm->globals[slot_req] = jk_proxy_singleton(vm);

    if (workers == 1) {
        printf("[jinker] servidor rodando em %s://%s:%d\n", proto, host, porta);
        if (j->poolip_on) printf("[jinker] PoolIp ativo — rate: %lld req/min, ban: %lld dia(s)\n",
                                 (long long)j->ip_rate, (long long)j->ip_bloq);
        if (j->debug) printf("[jinker] modo debug ativado\n");
    }
    fflush(stdout);

#if defined(PS_SO_WINDOWS)
    /* o Ctrl+C e o Ctrl+Break do console (o Windows não manda SIGTERM) */
    signal(SIGINT, jk_sigint);
    signal(SIGBREAK, jk_sigint);
#else
    struct sigaction sa; memset(&sa, 0, sizeof(sa));
    sa.sa_handler = jk_sigint; sigaction(SIGINT, &sa, NULL); sigaction(SIGTERM, &sa, NULL);
#endif
    g_jk_parar = 0;

    /* auto-reload (dev): vigia o mtime do .pr de entrada e RE-EXECUTA o processo
     * quando ele muda. Só single-process (é feature de dev; com workers>1 é prod
     * e não faz sentido). Antes era um param MORTO no binário. */
    int reload = (n >= 4 && args[3].t == V_BOOL && args[3].as.b && workers == 1);
    time_t src_mtime = 0;
    if (reload) {
        struct stat st0;
        if (vm->nome_script[0] && stat(vm->nome_script, &st0) == 0) src_mtime = st0.st_mtime;
        printf("[jinker] auto-reload ativado (vigiando %s)\n", vm->nome_script); fflush(stdout);
    }

    /* Event loop com EPOLL + FIBRAS. epoll = readiness O(1): conexão OCIOSA não
     * custa nada (segura milhares de keep-alive sem o colapso do poll). Cada
     * requisição HTTP roda numa FIBRA; se o handler cede numa I/O (hoje: sleep),
     * a fibra suspende e o loop atende outras, retomando no timer. Pool de fibras
     * cheio -> back-pressure (desarma a fd e enfileira; nunca bloqueia). */
    /* O epoll pode JÁ EXISTIR: nasce com a primeira tarefa (`async funct`), e
     * uma tarefa criada antes do servidor subir registrou nele a espera da I/O
     * dela. Trocar por um epoll novo largava esses registros, e a tarefa
     * esperava pra sempre. Reaproveita; só fecha no fim o que criou aqui. */
    int epfd_meu = g_jk_epfd < 0;
    int epfd = epfd_meu ? ps_ev_cria() : g_jk_epfd;
    if (epfd < 0) {
        ps_sock_fecha(fd); if (ssl_ctx) ph_jk_tls_ctx_solta(ssl_ctx);
        BERRO(vm, "NetworkError", "laco de eventos: %s", strerror(errno));
    }
    g_jk_epfd = epfd;
    SrvLoop S; memset(&S, 0, sizeof(S));
    S.epfd = epfd; S.j = j; S.ssl_ctx = ssl_ctx; S.fd = fd;
    ps_ev_poe(epfd, fd, &g_ep_lhttp, 1);

    PsEvento evs[256];
    time_t ultimo_sweep = time(NULL);
    while (!g_jk_parar) {
        struct timespec agora_m;
        /* (1) roda TODA fibra pronta: async nunca-iniciada, timer vencido, ou que
         * esperava um future já resolvido. É o escalonador unificado — handler e
         * async correm no mesmo loop. Fixpoint: uma que termina pode destravar
         * outra que a aguardava (await). */
        int mexeu = 1;
        while (mexeu) {
            mexeu = 0;
            clock_gettime(CLOCK_MONOTONIC, &agora_m);
            for (int i = 0; i < g_nfibs; i++) {
                Fiber *f = g_fibs[i];
                if (!f->usada || f->status != FIB_SUSPENSA) continue;
                if (f->wait_fd >= 0) continue;                    /* espera DB (fd) */
                if (f->wait_fut && !f->wait_fut->done) continue;  /* espera future */
                if (f->tem_timer) {
                    long ms = (long)(f->wake_at.tv_sec - agora_m.tv_sec) * 1000
                            + (f->wake_at.tv_nsec - agora_m.tv_nsec) / 1000000;
                    if (ms > 0) continue;                         /* ainda dormindo */
                }
                HttpConn *h = (f->kind == FIB_HTTP) ? (HttpConn *)f->dono : NULL;
                fib_resume(vm, f);
                mexeu = 1;
                if (f->kind == FIB_HTTP) http_pos_fibra(&S, h, f);
                else if (f->status == FIB_PRONTA) fib_libera(f);
            }
        }

        /* timeout = até o próximo despertar por timer (o resto já rodou acima) */
        int timeout = 500;
        clock_gettime(CLOCK_MONOTONIC, &agora_m);
        for (int i = 0; i < g_nfibs; i++) if (g_fibs[i]->usada && g_fibs[i]->status == FIB_SUSPENSA && g_fibs[i]->tem_timer) {
            long ms = (long)(g_fibs[i]->wake_at.tv_sec - agora_m.tv_sec) * 1000
                    + (g_fibs[i]->wake_at.tv_nsec - agora_m.tv_nsec) / 1000000;
            if (ms < 0) ms = 0;
            if (ms < timeout) timeout = (int)ms;
        }
        int nready = ps_ev_espera(epfd, evs, 256, timeout);
        time_t agora = time(NULL);
        clock_gettime(CLOCK_MONOTONIC, &agora_m);

        /* (2) fds prontos: cada ptr começa com `int tipo` */
        for (int e = 0; e < nready; e++) {
            int tipo = *(int *)evs[e].ptr;
            /* a conexão morreu atendendo um evento ANTERIOR deste mesmo lote:
             * o objeto continua vivo só pra esta leitura (ver `ep_morre`) */
            if (tipo == EPW_MORTO) continue;
            /* espera do principal (`sched_roda`) não vive além dela; se um dia
             * sobrar registro no epoll compartilhado, não é conexão HTTP */
            if (tipo == EPW_PRINCIPAL) continue;
            if (tipo == EPW_LHTTP) {
                /* drena TODO o backlog de accept (o listen é não-bloqueante) */
                for (;;) {
                    char ip[64] = "";
                    PhJkConn *c = ph_jk_accept(fd, ssl_ctx, ip, sizeof(ip));
                    if (!c) break;
                    HttpConn *h = calloc(1, sizeof(HttpConn));
                    if (!h) { ph_jk_close(c); break; }
                    h->tipo = EPW_HTTP; h->c = c; snprintf(h->ip, sizeof(h->ip), "%s", ip);
                    h->visto = agora; h->fib = NULL; h->na_fila = 0;
                    if (S.nconns + 1 > S.cap_conns) {
                        int nc = S.cap_conns ? S.cap_conns * 2 : 64;
                        HttpConn **nn = realloc(S.conns, sizeof(HttpConn *) * (size_t)nc);
                        if (!nn) { ph_jk_close(c); free(h); break; }
                        S.conns = nn; S.cap_conns = nc;
                    }
                    h->idx = S.nconns; S.conns[S.nconns++] = h;
                    if (ps_ev_poe(epfd, ph_jk_fd(c), h, 1) == 0) h->armado = 1;
                    else http_remove(&S, h);
                }
            } else if (tipo == EPW_FIBWAIT) {
                /* uma thread do pool terminou a I/O bloqueante -> retoma a fibra
                 * (pode ser handler HTTP ou fibra async — trata por kind) */
                Fiber *f = ((EpFibW *)evs[e].ptr)->f;
                HttpConn *h = (f->kind == FIB_HTTP) ? (HttpConn *)f->dono : NULL;
                fib_resume(vm, f);
                if (f->kind == FIB_HTTP) http_pos_fibra(&S, h, f);
                else if (f->status == FIB_PRONTA) fib_libera(f);
            } else {   /* EPW_HTTP */
                HttpConn *h = (HttpConn *)evs[e].ptr;
                if (h->fib) { /* ocupada: não deveria disparar (fd desarmada) */ }
                else if (evs[e].leu) http_serve(vm, &S, h);
                else if (evs[e].hup) http_remove(&S, h);
            }
        }

        /* (3) drena a fila de pendentes conforme as fibras liberam slot */
        http_drena_fila(vm, &S);

        /* (4) sweep de keep-alive ociosa (a cada ~5s; O(n) mas raro). Não mexe em
         * conexão com fibra ativa nem enfileirada. */
        if (agora - ultimo_sweep >= 5) {
            ultimo_sweep = agora;
            for (int i = S.nconns - 1; i >= 0; i--) {
                HttpConn *h = S.conns[i];
                if (!h->fib && !h->na_fila && agora - h->visto > 75) http_remove(&S, h);
            }
        }

        /* auto-reload: o .pr mudou -> RE-EXECUTA `pool <script> [args]`. */
        if (reload) {
            struct stat st;
            if (stat(vm->nome_script, &st) == 0 && src_mtime && st.st_mtime != src_mtime) {
                printf("\n[jinker] %s alterado — recarregando...\n", vm->nome_script); fflush(stdout);
                for (int i = 0; i < S.nconns; i++) ph_jk_close(S.conns[i]->c);
                ps_ev_fecha(epfd); if (fd >= 0) ps_sock_fecha(fd);
#if defined(PS_SO_WINDOWS)
                /* Sem `execv`: o filho do supervisor pede o reload e sai; o
                 * primeiro processo (o que o terminal espera) vira o supervisor
                 * e roda o programa de novo a cada pedido. Sai como o `execv`
                 * troca o processo: sem rodar o fim do programa atual. */
                fflush(NULL);
                if (ps_w_jk_pede_recarga()) _exit(0);
                int codigo = ps_w_jk_supervisiona();
                if (codigo >= 0) { fflush(NULL); _exit(codigo); }
#else
                char exe[1024];
                if (ps_meu_executavel(exe, sizeof(exe)) == 0) {
                    char **av = malloc(sizeof(char *) * (size_t)(3 + vm->argc_user));
                    if (av) {
                        int k = 0; av[k++] = exe; av[k++] = vm->nome_script;
                        for (int i = 0; i < vm->argc_user; i++) av[k++] = vm->argv_user[i];
                        av[k] = NULL;
                        execv(exe, av);   /* só retorna se falhar */
                    }
                }
#endif
                fprintf(stderr, "[jinker] falha no re-exec do reload\n");
                src_mtime = st.st_mtime;   /* evita loop de tentativa */
            }
        }

        if (vm->alocado > vm->proximo_gc) gc_coleta(vm);

        /* (5) o lote de eventos acabou: agora dá pra liberar quem morreu nele */
        ep_enterra();
    }
    for (int i = 0; i < S.nconns; i++) {
        ps_ev_tira(epfd, ph_jk_fd(S.conns[i]->c));
        ph_jk_close(S.conns[i]->c); free(S.conns[i]);
    }
    free(S.conns); free(S.fila);
    ep_enterra();
    /* Os fds de escuta saem do laço antes do close. O epoll esqueceria
     * sozinho; a tabela do WSAPoll (Windows) guardaria o número, e um socket
     * novo com o mesmo número viraria "escuta do jinker". */
    ps_ev_tira(epfd, fd);
    if (epfd_meu) { ps_ev_fecha(epfd); g_jk_epfd = -1; }

    ps_sock_fecha(fd);
    if (ssl_ctx) ph_jk_tls_ctx_solta(ssl_ctx);
    *out = MK_NULL();
    return 0;
}


/* módulo jinker: Jinker, cors, jsonify, render, request, JinkerResponse, JinkerRequest */
static int mod_jk_new_request(VM *vm, Value *args, int n, Value *out)
{
    (void)args; (void)n;
    PSJReq *r = calloc(1, sizeof(PSJReq));
    if (!r) BERRO(vm, "MemoryError", "sem memoria");
    r->obj.type = OBJ_JREQ; r->obj.marked = 0;
    r->obj.next = vm->objetos; vm->objetos = (Obj *)r;
    r->metodo[0] = '\0'; r->path = strdup("");
    r->headers = MK_NULL(); r->corpo = MK_NULL(); r->query = MK_NULL();
    r->params = MK_NULL();
    vm->alocado += sizeof(PSJReq);
    *out = MK_OBJ(r);
    return 0;
}
const MembroMod MOD_JINKER[] = {
    { "Jinker", mod_jk_Jinker, 0, "name=Null,oauth=Null,static_folder=Null,static_url=Null,route_prefix=Null,servidor=Null" },
    { "cors", mod_jk_cors, 1, NULL },
    { "jsonify", mod_jk_jsonify, 0, "data" },
    { "render", mod_jk_render, 0, "folder_or_file,file=Null" },
    { "request", mod_jk_request, 1, NULL },
    { "JinkerResponse", mod_jk_new_response, 0, NULL },
    { "JinkerRequest", mod_jk_new_request, 0, NULL },
};

/* ── os objetos da jinker que se chamam ──────────────────────────────────────
 * O `app` (sobe o servidor) e o `cors`. Uma linha por tipo: o nome da chamada
 * (o das frases de erro), os parâmetros com o padrão que a doc mostra e o
 * tipo de cada um, na mesma ordem. Quem lê: as três chamadas (o CALL, o
 * CALL_KW e a indireta, `chama_valor`), todas pelo `jk_chama_obj`, e o
 * `--metadata` do valor de módulo que se chama (`jinker.cors`), que o editor
 * usa.
 *
 * Antes cada chamada tinha a sua lista, sem padrão nem tipo, e o argumento a
 * mais ou de outro tipo passava calado: `app(port="8080")` subia na porta
 * 2000, e o texto no lugar da lista de origens do `cors` deixava o servidor
 * aberto a toda origem (jinker-14).
 *
 * O tipo: `bool`, `int`, `str`, `list`, `tup`, `Null` ou `any`, com `|`
 * entre as escolhas. O `*` na frente do primeiro parâmetro junta os
 * posicionais numa tup (o `*apps` do `cors`), conferida por quem atende. */

static const JkChamavel JK_CHAMAVEIS[] = {
    { OBJ_JINKER, "Jinker", "app",
      "debug=False,host=\"127.0.0.1\",port=2000,reload=False,workers=1",
      "bool,str,int,bool,int", jk_app_run },
    { OBJ_JCORS, "CorsConfig", "cors",
      "*apps,options=Null,origins=Null,permiser=Null,local=True",
      "any,list|tup|Null,list|tup|Null,any,bool", jcors_call },
};
#define N_JK_CHAMAVEIS ((int)(sizeof(JK_CHAMAVEIS) / sizeof(JK_CHAMAVEIS[0])))

const JkChamavel *ps_jk_chamavel_de(Value alvo)
{
    if (alvo.t != V_OBJ) return NULL;
    for (int i = 0; i < N_JK_CHAMAVEIS; i++)
        if ((int)alvo.as.obj->type == JK_CHAMAVEIS[i].tipo) return &JK_CHAMAVEIS[i];
    return NULL;
}

/* A linha do tipo de nome `rotulo` ("CorsConfig"), ou NULL: o `--metadata`
 * pergunta pelo tipo que o valor de módulo devolve. */
const JkChamavel *ps_jk_chamavel_do_tipo(const char *rotulo)
{
    for (int i = 0; i < N_JK_CHAMAVEIS; i++)
        if (strcmp(JK_CHAMAVEIS[i].rotulo, rotulo) == 0) return &JK_CHAMAVEIS[i];
    return NULL;
}

/* O valor é de uma das escolhas (`tam` bytes de "str|Null")? */
static int jk_tipo_aceita(const char *escolhas, size_t tam, Value v)
{
    const char *q = escolhas, *fim = escolhas + tam;
    while (q < fim) {
        const char *bar = memchr(q, '|', (size_t)(fim - q));
        size_t n = bar ? (size_t)(bar - q) : (size_t)(fim - q);
        if ((n == 3 && !memcmp(q, "any", 3))
            || (n == 4 && !memcmp(q, "bool", 4) && v.t == V_BOOL)
            || (n == 3 && !memcmp(q, "int", 3) && (v.t == V_INT || EH_BIGINT(v)))
            || (n == 3 && !memcmp(q, "str", 3) && EH_STRING(v))
            || (n == 4 && !memcmp(q, "list", 4) && EH_LIST(v))
            || (n == 3 && !memcmp(q, "tup", 3) && EH_TUPLA(v))
            || (n == 4 && !memcmp(q, "Null", 4) && v.t == V_NULL))
            return 1;
        q = bar ? bar + 1 : fim;
    }
    return 0;
}

/* "list|tup|Null" -> "list, tup or Null", pra frase */
static void jk_tipo_frase(char *buf, size_t cap, const char *escolhas, size_t tam)
{
    size_t w = 0;
    int partes = 1;
    for (size_t i = 0; i < tam; i++) if (escolhas[i] == '|') partes++;
    int k = 0;
    const char *q = escolhas, *fim = escolhas + tam;
    buf[0] = '\0';
    while (q < fim && w + 1 < cap) {
        const char *bar = memchr(q, '|', (size_t)(fim - q));
        size_t n = bar ? (size_t)(bar - q) : (size_t)(fim - q);
        const char *sep = k == 0 ? "" : (k == partes - 1 ? " or " : ", ");
        int e = snprintf(buf + w, cap - w, "%s%.*s", sep, (int)n, q);
        if (e < 0 || (size_t)e >= cap - w) break;
        w += (size_t)e;
        k++;
        q = bar ? bar + 1 : fim;
    }
}

/* Os argumentos de uma chamada a objeto da jinker, pela linha dele: os
 * posicionais já em `pos` (16 lugares), os nomeados no lugar do parâmetro de
 * cada um, a quantidade, e o tipo de cada um que veio. O que não veio fica
 * UNSET, e o padrão é de quem atende. As frases são as dos nativos (as do
 * `liga_nomeados_nat` e do `erro_aridade`), e por isso as mesmas que o
 * `--check` dá antes de rodar. Devolve quantas posições valem, ou -1. */
static int jk_liga_args(VM *vm, const JkChamavel *ch, Value *pos, int npos,
                        const Value *nomes, const Value *vals, int nkw, Value *raiz)
{
    int npar = 1, minimo = 0, obrigatorios = 1;
    for (const char *q = ch->params; *q; q++) if (*q == ',') npar++;
    for (const char *q = ch->params; *q && obrigatorios; ) {
        const char *fim = strchr(q, ',');
        size_t tam = fim ? (size_t)(fim - q) : strlen(q);
        if (q[0] == '*' || memchr(q, '=', tam)) obrigatorios = 0; else minimo++;
        q = fim ? fim + 1 : q + tam;
    }
    int estrela = ch->params[0] == '*';
    if (!estrela && npos > npar) return ps_vm_erro_aridade(vm, ch->nome, minimo, npar, npos);
    int usados = npos;
    if (estrela && jk_empacota_estrela(vm, ch->params, pos, npos, &usados, raiz) < 0)
        MERRO(vm, "MemoryError", "sem memoria");
    for (int k = 0; k < nkw; k++) {
        if (!EH_STRING(nomes[k])) MERRO(vm, "TypeError", "nome de argumento invalido");
        const char *alvo = COMO_STRING(nomes[k])->chars;
        size_t lalvo = (size_t)COMO_STRING(nomes[k])->len;
        int idx = 0, achou = -1;
        for (const char *q = ch->params; *q; idx++) {
            const char *fim = strchr(q, ',');
            size_t tam = fim ? (size_t)(fim - q) : strlen(q);
            if (q[0] != '*' && par_nome_tam(q, tam) == lalvo && !memcmp(q, alvo, lalvo)) { achou = idx; break; }
            q = fim ? fim + 1 : q + tam;
        }
        if (achou < 0)
            MERRO(vm, "TypeError", "'%s' is an invalid keyword argument for %s()", alvo, ch->nome);
        if (pos[achou].t != V_UNSET)
            MERRO(vm, "TypeError", "%s() got multiple values for argument '%s'", ch->nome, alvo);
        pos[achou] = vals[k];
        if (achou + 1 > usados) usados = achou + 1;
    }
    int idx = 0;
    const char *t = ch->tipos;
    for (const char *q = ch->params; *q && idx < usados; idx++) {
        const char *fim = strchr(q, ',');
        size_t tam = fim ? (size_t)(fim - q) : strlen(q);
        const char *tf = strchr(t, ',');
        size_t ttam = tf ? (size_t)(tf - t) : strlen(t);
        if (q[0] != '*') {
            if (pos[idx].t == V_UNSET && idx < minimo)
                MERRO(vm, "TypeError", "%s() missing required argument '%.*s'", ch->nome, (int)tam, q);
            if (pos[idx].t != V_UNSET && !jk_tipo_aceita(t, ttam, pos[idx])) {
                char esc[64];
                jk_tipo_frase(esc, sizeof(esc), t, ttam);
                MERRO(vm, "TypeError", "%s() argument '%.*s' must be %s, not %s", ch->nome,
                      (int)par_nome_tam(q, tam), q, esc, ps_vm_nome_do_tipo_valor(pos[idx]));
            }
        }
        q = fim ? fim + 1 : q + tam;
        t = tf ? tf + 1 : t + ttam;
    }
    return usados;
}

/* Chama o objeto da jinker `alvo` (a linha dele é `jc`): liga os argumentos
 * e chama quem atende. Os três caminhos de chamada passam por aqui, e o mesmo
 * erro sai com a mesma frase em qualquer um. */
__attribute__((noinline)) int ps_jk_chama_obj(VM *vm, const JkChamavel *jc, Value alvo,
                                                 const Value *posv, int npos, const Value *nomes,
                                                 const Value *vals, int nkw, Value *out)
{
    Value pos[16];
    if (npos > 16 && jc->params[0] == '*')
        MERRO(vm, "TypeError", "%s() takes at most 16 positional arguments (%d given)", jc->nome, npos);
    for (int k = 0; k < npos && k < 16; k++) pos[k] = posv[k];
    for (int k = npos; k < 16; k++) pos[k] = MK_UNSET();
    Value raiz = MK_UNSET();
    int usados = jk_liga_args(vm, jc, pos, npos, nomes, vals, nkw, &raiz);
    if (usados < 0) return -1;
    /* a tup dos `*apps` não está na pilha: fixa durante a chamada */
    if (raiz.t != V_UNSET && ps_vm_fixa_raiz(vm, raiz) != 0)
        MERRO(vm, "RecursionError", "maximum recursion depth exceeded");
    vm->erro_tipo[0] = '\0';
    int rc = jc->fn(vm, alvo, pos, usados, out);
    if (raiz.t != V_UNSET) vm->sp--;
    return rc;
}

