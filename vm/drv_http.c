/*
 * vm/drv_http.c — o driver do módulo `request` (HTTP/HTTPS por libhttp.c, o
 * Response, o WebSocket cliente e o multipart do `fields=`/`file=`).
 *
 * Fase 3e do PLANO-VM-MODULAR.md: este código morava em `jinga_vm.c` (o bloco
 * `modulo request` inteiro: req_ua/req_accept, resp_filename, resp_corpo,
 * met_resp_*, monta_response, ReqOffload/request_comum, mod_req_*, o WS
 * cliente ws_recv_off/ws_drena/ws_send_off/met_ws_*, ws_conn_offload/ws_connect,
 * MOD_REQUEST) e veio pra cá como MOVIMENTO — nenhuma linha de lógica mudou.
 *
 * Continuam em jinga_vm.c, de propósito: a entrada `request` em MODULOS[], as
 * entradas de TABELAS[]/TAM_TABELA[] (por `extern`), o GET_MEMBER dos campos
 * do Response (status, headers, url, content, text, size, ok, filename), o
 * `sai_agora` (que fecha os corpos do motor) e o `sleep` que drena os WS
 * vivos. Os finalizers do Response e do WsConn atravessam como `ps_http_fin_*`;
 * os helpers do núcleo que este driver chama ganharam nome `ps_vm_*`
 * (ps_vm_minusculo, ps_vm_nova_string, ps_vm_novo_bytes, ...).
 */
#include "jinga_vm_interno.h"
#include "helpers/ps_helper.h"
#include "h_http.h"
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
/* Os nomes do núcleo, com os nomes da fronteira: as macros moram no
 * jinga_vm_interno.h e aqui só ganham o apelido curto que o bloco movido usa. */
#define MERRO        PS_VM_BERRO
#define BERRO        PS_VM_BERRO
#define ARGS_MET     PS_VM_ARGS_MET
#define EXIGE_ARGS(vm, nome, quant) do { \
    if (n != (quant)) return ps_vm_erro_aridade(vm, (nome), (quant), (quant), n); \
} while (0)
#define REERRO(vm, tipo) do { \
    snprintf((vm)->erro_tipo, sizeof((vm)->erro_tipo), "%s", (tipo)); \
    return -1; \
} while (0)
#define CAMINHO_SEM_NUL(vm, s, oque) ps_vm_sem_byte_nulo((vm), (s), (oque), "nome de arquivo")

/* ── módulo request ─────────────────────────────────────────────────────── */
/* HTTP/HTTPS por libhttp.c (socket + OpenSSL, sem libcurl). O Response guarda
 * status/headers/corpo; text/content/size/ok/filename são CAMPOS (sem
 * parêntese), como uma propriedade. */

static const char *req_ua =
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
    "AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/120.0.0.0 Safari/537.36 Jinga/0.3";
static const char *req_accept = "application/json, text/plain, */*";

/* Content-Disposition ou o fim da URL → nome de arquivo. */
void ps_http_resp_filename(PSResponse *rp, char *saida, size_t cap)
{
    if (EH_DICT(rp->headers)) {
        PSDict *d = COMO_DICT(rp->headers);
        for (int i = 0; i < d->usados; i++) {
            if (d->entradas[i].estado != 1) continue;
            Value k = d->entradas[i].chave, v = d->entradas[i].valor;
            if (!EH_STRING(k) || !EH_STRING(v)) continue;
            char low[64];
            ps_vm_minusculo(COMO_STRING(k)->chars, low, sizeof(low));
            if (strcmp(low, "content-disposition") != 0) continue;
            const char *fn = strstr(COMO_STRING(v)->chars, "filename");
            if (!fn) break;
            fn = strchr(fn, '=');
            if (!fn) break;
            fn++;
            char aspas = (*fn == '"') ? *fn++ : 0;
            size_t j = 0;
            while (*fn && j < cap - 1 && (aspas ? *fn != aspas : (*fn != ';' && *fn != ' '))) saida[j++] = *fn++;
            saida[j] = '\0';
            if (j > 0) return;
        }
    }
    /* fim do caminho da URL */
    const char *u = EH_STRING(rp->url) ? COMO_STRING(rp->url)->chars : "";
    const char *p = u;
    const char *dbarra = strstr(u, "://");
    if (dbarra) p = dbarra + 3;
    const char *barra = strrchr(p, '/');
    const char *tail = barra ? barra + 1 : "";
    /* corta query string */
    char tmp[512];
    snprintf(tmp, sizeof(tmp), "%s", tail);
    char *q = strchr(tmp, '?');
    if (q) *q = '\0';
    snprintf(saida, cap, "%s", tmp[0] ? tmp : "download");
}

/* O corpo em bytes — lido do arquivo NA HORA em que alguém pede, e só então.
 * Todo consumidor do corpo (`.content`, `.text`, `.json()`, `.decode()`…)
 * passa por aqui: é o único ponto que traz o corpo pra memória, e ele só roda
 * porque o programa pediu. Depois da primeira leitura o resultado fica em
 * `corpo`, então pedir duas vezes lê uma. Devolve NULL com o erro posto. */
static PSString *resp_corpo(VM *vm, PSResponse *rp)
{
    if (EH_BYTES(rp->corpo)) return COMO_BYTES(rp->corpo);
    if (!rp->arquivo && !rp->anon) {
        PSString *vazio = ps_vm_novo_bytes(vm, "", 0);
        if (vazio) rp->corpo = MK_OBJ(vazio);
        return vazio;
    }
    if (rp->nbytes > (size_t)INT_MAX) {
        snprintf(vm->erro, sizeof(vm->erro),
                 "o corpo tem %zu bytes e nao cabe numa string. Use .save() ou o "
                 "arquivo em que ele ja esta", rp->nbytes);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "MemoryError");
        return NULL;
    }
    /* o corpo mora no arquivo do `save=` (nome) ou no anônimo do motor */
    FILE *f;
    int fecha = 0;
    if (rp->arquivo) {
        f = fopen(rp->arquivo, "rb");
        if (!f) { ps_vm_erro_sistema(vm, errno, rp->arquivo, NULL); return NULL; }
        fecha = 1;
    } else {
        f = rp->anon;
        if (fseeko(f, 0, SEEK_SET) != 0) {
            ps_vm_erro_sistema(vm, errno, "arquivo temporario", NULL);
            return NULL;
        }
    }
    PSString *b = malloc(sizeof(PSString) + rp->nbytes + 1);
    if (!b) { if (fecha) fclose(f); snprintf(vm->erro, sizeof(vm->erro), "sem memoria");
              snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "MemoryError"); return NULL; }
    size_t lidos = fread(b->chars, 1, rp->nbytes, f);
    if (fecha) fclose(f);
    b->obj.type = OBJ_BYTES; b->obj.marked = 0;
    b->obj.next = vm->objetos; vm->objetos = (Obj *)b;
    b->len = (int)lidos;
    b->chars[lidos] = '\0';
    b->hash = 0;                       /* preguiçoso: ver str_hash */
    b->ncp1 = 0; b->cache_cp = 0; b->cache_byte = 0;
    vm->alocado += sizeof(PSString) + rp->nbytes + 1;
    rp->corpo = MK_OBJ(b);
    return b;
}

/* A fronteira do `resp_corpo`: o GET_MEMBER do `.content` (núcleo) e o
 * `met_resp_text` chamam; `*out` recebe o PSString (NULL + erro posto na
 * falha). */
int ps_http_resp_corpo(VM *vm, PSResponse *rp, PSString **out)
{
    PSString *b = resp_corpo(vm, rp);
    *out = b;
    return b ? 0 : -1;
}

int ps_http_resp_text(VM *vm, Value alvo, Value *out)
{
    PSResponse *rp = COMO_RESP(alvo);
    PSString *b = resp_corpo(vm, rp);
    if (!b) return -1;
    PSString *s = ps_vm_nova_string(vm, b->chars, b->len);
    if (!s) { snprintf(vm->erro, sizeof(vm->erro), "sem memoria");
              snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "MemoryError"); return -1; }
    *out = MK_OBJ(s);
    return 0;
}

int ps_http_resp_decode(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    /* o encoding é aceito e ignorado — a linguagem é UTF-8; devolver outro
     * seria mudar os bytes. Mesmo contrato do `.encode()` de string. */
    if (n > 1) return ps_vm_erro_aridade(vm, "decode", 0, 1, n);
    if (ps_http_resp_text(vm, alvo, out) != 0) return -1;   /* erro já posto por resp_corpo */
    return 0;
}

int ps_http_resp_content_type(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "content_type", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "content_type() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSResponse *rp = COMO_RESP(alvo);
    char atual[256] = "";
    if (EH_DICT(rp->headers)) {
        PSDict *d = COMO_DICT(rp->headers);
        for (int i = 0; i < d->usados; i++) {
            if (d->entradas[i].estado != 1) continue;
            Value k = d->entradas[i].chave, v = d->entradas[i].valor;
            if (!EH_STRING(k) || !EH_STRING(v)) continue;
            char low[64];
            ps_vm_minusculo(COMO_STRING(k)->chars, low, sizeof(low));
            if (strcmp(low, "content-type") == 0) { snprintf(atual, sizeof(atual), "%s", COMO_STRING(v)->chars); break; }
        }
    }
    /* compara só a parte antes do ';', minúscula */
    char a[128], e[128];
    ps_vm_minusculo(atual, a, sizeof(a));
    ps_vm_minusculo(COMO_STRING(args[0])->chars, e, sizeof(e));
    char *pa = strchr(a, ';'); if (pa) *pa = '\0';
    char *pe = strchr(e, ';'); if (pe) *pe = '\0';
    /* apara espaços das pontas */
    char *ini = a; while (*ini == ' ') ini++;
    char *fim = ini + strlen(ini); while (fim > ini && fim[-1] == ' ') *--fim = '\0';
    char *ini2 = e; while (*ini2 == ' ') ini2++;
    char *fim2 = ini2 + strlen(ini2); while (fim2 > ini2 && fim2[-1] == ' ') *--fim2 = '\0';
    if (strcmp(ini, ini2) != 0)
        MERRO(vm, "TypeError", "Content-Type inesperado — esperado '%s', veio '%s'",
              COMO_STRING(args[0])->chars, atual[0] ? atual : "(vazio)");
    *out = alvo;
    return 0;
}

int ps_http_resp_get(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "get", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "get() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    PSResponse *rp = COMO_RESP(alvo);
    char alvo_k[128];
    ps_vm_minusculo(COMO_STRING(args[0])->chars, alvo_k, sizeof(alvo_k));
    /* 1) header case-insensitive */
    if (EH_DICT(rp->headers)) {
        PSDict *d = COMO_DICT(rp->headers);
        for (int i = 0; i < d->usados; i++) {
            if (d->entradas[i].estado != 1) continue;
            Value k = d->entradas[i].chave;
            if (!EH_STRING(k)) continue;
            char low[128];
            ps_vm_minusculo(COMO_STRING(k)->chars, low, sizeof(low));
            if (strcmp(low, alvo_k) == 0) { *out = d->entradas[i].valor; return 0; }
        }
    }
    /* 2) chave do corpo JSON */
    Value txt;
    if (ps_http_resp_text(vm, alvo, &txt) != 0) return -1;   /* erro já posto por resp_corpo */
    if (ps_vm_fixa_raiz(vm, txt) != 0) MERRO(vm, "RuntimeError", "estouro da pilha");
    Value dados;
    char antes[sizeof(vm->erro)];
    memcpy(antes, vm->erro, sizeof(antes));
    Value um[1] = { txt };
    if (ps_vm_json_parse_texto(vm, um, 1, &dados) == 0 && EH_DICT(dados)) {
        vm->sp--;
        if (ps_vm_dict_get(COMO_DICT(dados), &args[0], out) == 0) return 0;
        *out = MK_NULL();
        return 0;
    }
    memcpy(vm->erro, antes, sizeof(antes)); vm->erro_tipo[0] = '\0';
    vm->sp--;
    *out = MK_NULL();
    return 0;
}

int ps_http_resp_get_json(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n > 1) return ps_vm_erro_aridade(vm, "get_json", 0, 1, n);
    Value txt;
    if (ps_http_resp_text(vm, alvo, &txt) != 0) return -1;   /* erro já posto por resp_corpo */
    if (ps_vm_fixa_raiz(vm, txt) != 0) MERRO(vm, "RuntimeError", "estouro da pilha");
    Value dados;
    char antes[sizeof(vm->erro)];
    memcpy(antes, vm->erro, sizeof(antes));
    Value um[1] = { txt };
    int ok = ps_vm_json_parse_texto(vm, um, 1, &dados) == 0;
    vm->sp--;
    if (!ok) { memcpy(vm->erro, antes, sizeof(antes)); vm->erro_tipo[0] = '\0'; *out = MK_NULL(); return 0; }
    if (n == 0) { *out = dados; return 0; }
    if (!EH_DICT(dados)) { *out = MK_NULL(); return 0; }
    if (ps_vm_dict_get(COMO_DICT(dados), &args[0], out) != 0) *out = MK_NULL();
    return 0;
}

int ps_http_resp_json(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "json", 0, 0, n);
    return ps_http_resp_get_json(vm, alvo, NULL, 0, out);
}

int ps_http_resp_save(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n > 1) return ps_vm_erro_aridade(vm, "save", 0, 1, n);
    PSResponse *rp = COMO_RESP(alvo);
    if (n == 1 && args[0].t != V_NULL && !EH_STRING(args[0]))
        BERRO(vm, "TypeError", "save() argument 1 must be str, not %s", ps_vm_nome_do_tipo_valor(args[0]));
    if (n == 1 && EH_STRING(args[0]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o caminho") != 0)
        return -1;
    const char *destino = (n == 1 && EH_STRING(args[0])) ? COMO_STRING(args[0])->chars : ".";
    char caminho[PS_CAMINHO_MAX];
    /* pasta ('.', '..', termina em barra, ou é diretório) → deriva o nome */
    struct stat st;
    int eh_pasta = (strcmp(destino, ".") == 0 || strcmp(destino, "..") == 0
                    || ps_termina_em_sep(destino)
                    || (stat(destino, &st) == 0 && S_ISDIR(st.st_mode)));
    char nome[512];
    if (eh_pasta) ps_http_resp_filename(rp, nome, sizeof(nome));
    if (ps_vm_junta_caminho(caminho, sizeof(caminho), destino, eh_pasta ? nome : NULL) != 0)
        return ps_vm_erro_sistema(vm, ENAMETOOLONG, destino, NULL);
    ps_vm_cria_pais(caminho);

    /* O CORPO NÃO PASSA PELA MEMÓRIA. Ele já está num arquivo; `.save()` só
     * decide onde esse arquivo fica:
     *   - arquivo do motor (sem `save=`): MOVE. `rename` é atômico e não copia
     *     nada; entre sistemas de arquivos cai na cópia + apaga, o mesmo que
     *     `PoolFile.move()` faz. Depois o arquivo é do usuário.
     *   - arquivo do usuário (`save=` ou já salvo antes): COPIA. Mover apagaria
     *     o que ele pediu explicitamente.
     *   - sem corpo: cria o arquivo vazio, porque `.save()` sempre produz um.
     * Antes isto gravava do buffer e depois RELIA o arquivo inteiro pra
     * memória, duas vezes. */
    if (!rp->arquivo) {
        /* Corpo anônimo (sem `save=`): o arquivo FINAL só passa a existir
         * porque o programa chamou `.save()`. Escreve direto nele, de uma vez.
         * Sem corpo nenhum, cria o arquivo vazio — `.save()` sempre produz um. */
        FILE *f = fopen(caminho, "wb");
        if (!f) return ps_vm_erro_sistema(vm, errno, caminho, NULL);
        int e = 0;
        if (rp->anon) {
            if (fseeko(rp->anon, 0, SEEK_SET) != 0) e = errno ? errno : EIO;
            char buf[65536]; size_t lidos;
            while (!e && (lidos = fread(buf, 1, sizeof buf, rp->anon)) > 0)
                if (fwrite(buf, 1, lidos, f) != lidos) e = errno ? errno : EIO;
            if (!e && ferror(rp->anon)) e = errno ? errno : EIO;
        }
        if (!e && fclose(f) != 0) e = errno ? errno : EIO;
        else if (e) fclose(f);
        if (e) return ps_vm_erro_sistema(vm, e, caminho, NULL);
    } else {
        char dest_abs[PS_CAMINHO_MAX];
        if (rp->temporario) {
            if (rename(rp->arquivo, caminho) != 0) {
                if (ps_vm_copia_ou_erro(vm, rp->arquivo, caminho) != 0) return -1;
                unlink(rp->arquivo);
            }
            ps_vm_caminho_abs(caminho, dest_abs, sizeof dest_abs);
            char *novo = strdup(dest_abs);
            if (!novo) BERRO(vm, "MemoryError", "sem memoria");
            free(rp->arquivo);
            rp->arquivo = novo;
            rp->temporario = 0;
        } else {
            ps_vm_caminho_abs(caminho, dest_abs, sizeof dest_abs);
            if (strcmp(dest_abs, rp->arquivo) != 0) {      /* mesmo arquivo: nada a fazer */
                if (ps_vm_copia_ou_erro(vm, rp->arquivo, caminho) != 0) return -1;
            }
        }
    }

    /* Devolve o PoolFile FECHADO, por caminho — o mesmo objeto do `open()`
     * depois do `.close()`. `.name`, `.ext`, `.size`, `.path()`, `.move()`,
     * `.copy()`, `.delete()` operam pelo caminho; `.bytes()` lê do disco só se
     * for chamado. Nada é carregado aqui. */
    PSArquivo *a = calloc(1, sizeof(PSArquivo));
    if (!a) BERRO(vm, "MemoryError", "sem memoria");
    a->obj.type = OBJ_ARQUIVO; a->obj.marked = 0;
    a->obj.next = vm->objetos; vm->objetos = (Obj *)a;
    a->f = NULL;
    a->fechado = 1;
    a->binario = 1;
    snprintf(a->caminho, sizeof(a->caminho), "%s", caminho);   /* os dois têm PS_CAMINHO_MAX */
    vm->alocado += sizeof(PSArquivo);
    *out = MK_OBJ(a);
    return 0;
}

/* Constrói o Response a partir do que o ps_http devolveu. */
static int monta_response(VM *vm, PSHttpResp *hr, const char *arquivo, int temporario,
                          FILE *anon, Value *out)
{
    PSResponse *rp = calloc(1, sizeof(PSResponse));
    if (!rp) { if (anon) fclose(anon); BERRO(vm, "MemoryError", "sem memoria"); }
    rp->obj.type = OBJ_RESPONSE; rp->obj.marked = 0;
    rp->obj.next = vm->objetos; vm->objetos = (Obj *)rp;
    rp->anon = anon;   /* o Response é dono do fd anônimo a partir daqui */
    rp->status = hr->status;
    rp->headers = MK_NULL();
    rp->url = MK_NULL();
    rp->corpo = MK_NULL();
    vm->alocado += sizeof(PSResponse);
    *out = MK_OBJ(rp);
    if (ps_vm_fixa_raiz(vm, *out) != 0) BERRO(vm, "RuntimeError", "estouro da pilha");

    /* O CORPO NÃO ENTRA AQUI. Ele já está em `arquivo` (o do `save=` ou o do
     * motor), e `corpo` fica Null até alguém pedir — aí `resp_corpo` lê. O que
     * havia aqui era um `novo_bytes` do buffer inteiro: a segunda cópia do
     * corpo, e a razão de 237 MB custarem 480 MB. */
    rp->dono = getpid();
    if (arquivo) {
        char ab[PS_CAMINHO_MAX];
        ps_vm_caminho_abs(arquivo, ab, sizeof ab);   /* `os.chdir()` depois não pode perder o corpo */
        rp->arquivo = strdup(ab[0] ? ab : arquivo);
        if (!rp->arquivo) { vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
        rp->temporario = temporario;
    }
    rp->nbytes = hr->nbaixado;
    PSString *u = ps_vm_nova_string(vm, hr->url_final ? hr->url_final : "", (int)strlen(hr->url_final ? hr->url_final : ""));
    if (u) rp->url = MK_OBJ(u);

    PSDict *d = ps_vm_novo_dict(vm, 8);
    if (!d) { vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
    rp->headers = MK_OBJ(d);
    /* header cru "Nome: valor\n" → dict, na ordem; dup sobrescreve */
    for (char *p = hr->headers ? hr->headers : ""; *p; ) {
        char *fim = strchr(p, '\n');
        size_t tam = fim ? (size_t)(fim - p) : strlen(p);
        char *dois = memchr(p, ':', tam);
        if (dois) {
            int nk = (int)(dois - p);
            const char *vv = dois + 1;
            while (*vv == ' ' || *vv == '\t') vv++;
            int nv = (int)(tam - (size_t)(vv - p));
            PSString *ck = ps_vm_nova_string(vm, p, nk);
            PSString *cv = ck ? ps_vm_nova_string(vm, vv, nv) : NULL;
            if (ck && cv) {
                Value kk = MK_OBJ(ck), vvl = MK_OBJ(cv);
                if (ps_vm_dict_set(vm, d, &kk, &vvl) != 0) { vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
            }
        }
        if (!fim) break;
        p = fim + 1;
    }
    vm->sp--;
    return 0;
}

/* Uma corrida do padrão nomeado: url[, headers, body, timeout, stream, max_size] */
/* request de SAÍDA offloada: a I/O de rede (DNS+connect+TLS+send+recv) roda numa
 * thread do pool pra NÃO travar o worker — mesmíssimo mecanismo do banco. Só
 * dados C viajam pra thread; nenhum acesso à VM (por isso é seguro). */
typedef struct {
    const char *metodo, *url, *cabs, *corpo;
    size_t ncorpo; int timeout; long teto;
    FILE *destino;                 /* `save=`: o corpo vai direto pro disco */
    PSHttpResp *hr; int rc;
} ReqOffload;
static void req_http_offload(void *p)
{
    ReqOffload *r = (ReqOffload *)p;
    r->rc = ps_http_baixa(r->metodo, r->url, r->cabs, r->corpo, r->ncorpo,
                          r->timeout, r->teto, r->destino, r->hr);
}

/* `nome` é o membro que o usuário chamou (get/post/…/head) e vai nos erros;
 * `metodo` é o verbo HTTP e vai só pro pedido. Os erros saíam "GET() …",
 * nome de função que não existe na linguagem. */
static int request_comum(VM *vm, const char *nome, const char *metodo, Value *args, int n, Value *out)
{
    if (n < 1) return ps_vm_erro_aridade(vm, nome, 1, 99, n);
    if (!EH_STRING(args[0]))
        BERRO(vm, "TypeError", "%s() argument 1 must be str, not %s",
              nome, ps_vm_nome_do_tipo_valor(args[0]));
    Value headers = n > 1 ? args[1] : MK_NULL();
    Value body    = n > 2 ? args[2] : MK_NULL();
    int timeout   = (n > 3 && args[3].t == V_INT) ? (int)args[3].as.i : 30;
    /* `max_size` só limita quando `stream` é true — sem stream o interpretador
     * lê o corpo inteiro e ignora o teto. Copiar essa regra é o que faz
     * `get(url, max_size=1000)` (sem stream) devolver o arquivo todo nos dois. */
    int stream    = (n > 4) && ps_vm_truthy(&args[4]);
    long teto     = 0;
    if (stream && n > 5 && args[5].t == V_INT) teto = args[5].as.i;

    /* multipart/form-data: fields= (campos simples) e file= ({campo: {"name":
     * caminho}}). Quando presentes, o corpo é
     * montado aqui e o Content-Type (com o boundary gerado) é da lib. */
    Value fields = n > 6 ? args[6] : MK_NULL();
    Value vfile  = n > 7 ? args[7] : MK_NULL();

    /* `save=caminho`: o corpo vai pra ESTE arquivo, que é do usuário — o motor
     * não o apaga. Sem `save=`, vai pra um arquivo do motor, que some junto com
     * o Response. Nos dois casos o corpo nunca fica na memória do motor: só
     * vira bytes se o programa pedir (`.content`, `.text`, `.json()`), e
     * `.content` com `save=` lê do arquivo salvo. Antes, baixar 237 MB custava
     * 480 MB de RSS (medido): o corpo virava `char*` e depois string da
     * linguagem, duas cópias. */
    /* Só o NOME aqui; o arquivo é aberto lá embaixo, encostado no envio. Entre
     * este ponto e o offload há 14 caminhos que voltam por erro (tipo errado em
     * `fields=`, arquivo do `file=` inexistente, falta de memória no
     * multipart): abrir agora deixaria o descritor aberto e um arquivo vazio no
     * disco em cada um deles. */
    const char *save_cam = NULL;
    if (n > 8 && EH_STRING(args[8])) {
        if (CAMINHO_SEM_NUL(vm, COMO_STRING(args[8]), "o caminho do save=") != 0) return -1;
        save_cam = COMO_STRING(args[8])->chars;
    } else if (n > 8 && args[8].t != V_NULL && args[8].t != V_UNSET)
        BERRO(vm, "TypeError", "%s() save must be str, not %s",
              metodo, ps_vm_nome_do_tipo_valor(args[8]));
    int multipart = 0;
    if (fields.t != V_NULL && fields.t != V_UNSET) {
        if (!EH_DICT(fields))
        BERRO(vm, "TypeError", "fields= argument must be dict, not %s",
              ps_vm_nome_do_tipo_valor(fields));
        multipart = 1;
    }
    if (vfile.t != V_NULL && vfile.t != V_UNSET) {
        if (!EH_DICT(vfile))
        BERRO(vm, "TypeError", "file= argument must be dict, not %s",
              ps_vm_nome_do_tipo_valor(vfile));
        multipart = 1;
    }

    /* headers do usuário + defaults */
    SBUF_AUTO cabs = {0};
    int tem_ua = 0, tem_accept = 0, tem_ct = 0;
    if (EH_DICT(headers)) {
        PSDict *d = COMO_DICT(headers);
        for (int i = 0; i < d->usados; i++) {
            if (d->entradas[i].estado != 1) continue;
            Value k = d->entradas[i].chave, v = d->entradas[i].valor;
            if (!EH_STRING(k)) continue;
            char low[64];
            ps_vm_minusculo(COMO_STRING(k)->chars, low, sizeof(low));
            /* multipart: o Content-Type carrega o boundary gerado — um manual
             * não serviria (o interp descarta igual) */
            if (multipart && strcmp(low, "content-type") == 0) continue;
            if (strcmp(low, "user-agent") == 0) tem_ua = 1;
            if (strcmp(low, "accept") == 0) tem_accept = 1;
            if (strcmp(low, "content-type") == 0) tem_ct = 1;
            TXTBUF_AUTO vt = {0};
            if (ps_vm_valor_para_texto(&vt, &v, 0) != 0) BERRO(vm, "MemoryError", "sem memoria");
            sb_bytes(&cabs, COMO_STRING(k)->chars, COMO_STRING(k)->len);
            sb_bytes(&cabs, ": ", 2);
            sb_bytes(&cabs, vt.b ? vt.b : "", vt.n);
            sb_bytes(&cabs, "\r\n", 2);
        }
    }
    if (!tem_ua)     { sb_bytes(&cabs, "User-Agent: ", 12); sb_bytes(&cabs, req_ua, (int)strlen(req_ua)); sb_bytes(&cabs, "\r\n", 2); }
    if (!tem_accept) { sb_bytes(&cabs, "Accept: ", 8); sb_bytes(&cabs, req_accept, (int)strlen(req_accept)); sb_bytes(&cabs, "\r\n", 2); }

    /* corpo: dict/list → JSON; str → utf8; bytes → cru */
    char *corpo = NULL;
    size_t ncorpo = 0;
    int corpo_livre = 0;
    if (multipart && body.t != V_NULL && body.t != V_UNSET)
        BERRO(vm, "ValueError", "use body= OU fields=/file= (multipart) — não os dois juntos");
    if (body.t != V_NULL && body.t != V_UNSET) {
        if (EH_DICT(body) || EH_LIST(body) || EH_TUPLA(body)) {
            SBuf jb = {0};
            if (json_escreve(vm, &jb, &body, 0, 0) != 0) { free(jb.b); BERRO(vm, "TypeError", "corpo nao serializavel em json"); }
            corpo = jb.b; ncorpo = (size_t)jb.n; corpo_livre = 1;
            if (!tem_ct) { sb_bytes(&cabs, "Content-Type: application/json\r\n", 32); }
        } else if (EH_STRING(body) || EH_BYTES(body)) {
            PSString *s = COMO_STRING(body);
            corpo = s->chars; ncorpo = (size_t)s->len;
        } else {
            TxtBuf vt = {0};
            if (ps_vm_valor_para_texto(&vt, &body, 0) != 0) { free(vt.b); BERRO(vm, "MemoryError", "sem memoria"); }
            corpo = vt.b; ncorpo = (size_t)vt.n; corpo_livre = 1;
        }
    }

    if (multipart) {
        static unsigned mp_seq = 0;
        char boundary[80];
        snprintf(boundary, sizeof(boundary), "----jinga%08x%08x%08x",
                 (unsigned)getpid(), (unsigned)time(NULL), ++mp_seq);
        SBuf mp = {0};
        int falhou = 0;
        if (EH_DICT(fields)) {
            PSDict *d = COMO_DICT(fields);
            for (int i = 0; i < d->usados && !falhou; i++) {
                if (d->entradas[i].estado != 1) continue;
                Value k = d->entradas[i].chave, v = d->entradas[i].valor;
                if (!EH_STRING(k) || v.t == V_NULL || v.t == V_UNSET) continue;
                TXTBUF_AUTO vt = {0};
                if (ps_vm_valor_para_texto(&vt, &v, 0) != 0) { falhou = 1; break; }
                char cab_p[512];
                int np = snprintf(cab_p, sizeof(cab_p),
                                  "--%s\r\nContent-Disposition: form-data; name=\"%s\"\r\n\r\n",
                                  boundary, COMO_STRING(k)->chars);
                if (np < 0 || np >= (int)sizeof(cab_p)
                    || sb_bytes(&mp, cab_p, np) != 0
                    || sb_bytes(&mp, vt.b ? vt.b : "", vt.n) != 0
                    || sb_bytes(&mp, "\r\n", 2) != 0) falhou = 1;
            }
        }
        if (EH_DICT(vfile) && !falhou) {
            PSDict *d = COMO_DICT(vfile);
            for (int i = 0; i < d->usados && !falhou; i++) {
                if (d->entradas[i].estado != 1) continue;
                Value k = d->entradas[i].chave, v = d->entradas[i].valor;
                if (!EH_STRING(k)) continue;
                PSString *cs = NULL;
                if (EH_DICT(v)) {
                    PSDict *dv = COMO_DICT(v);
                    for (int q = 0; q < dv->usados; q++) {
                        if (dv->entradas[q].estado != 1) continue;
                        Value kk = dv->entradas[q].chave;
                        if (EH_STRING(kk) && strcmp(COMO_STRING(kk)->chars, "name") == 0
                                && EH_STRING(dv->entradas[q].valor)) {
                            cs = COMO_STRING(dv->entradas[q].valor);
                            break;
                        }
                    }
                } else if (EH_STRING(v)) {
                    cs = COMO_STRING(v);
                }
                if (cs && CAMINHO_SEM_NUL(vm, cs, "o caminho do file=") != 0) {
                    free(mp.b);
                    return -1;
                }
                const char *caminho = cs ? cs->chars : NULL;
                if (!caminho || !caminho[0]) {
                    free(mp.b);
                    BERRO(vm, "ValueError", "file=: campo \"%s\" sem \"name\" (o caminho do arquivo)",
                          COMO_STRING(k)->chars);
                }
                /* arquivo de ONDE o usuário quiser: absoluto | pasta do script | cwd */
                /* o caminho que não cabe não é o arquivo pedido: fica "não achado" */
                char cam[PS_CAMINHO_MAX]; cam[0] = '\0';
                struct stat st;
                if (ps_caminho_absoluto(caminho)) {
                    if (stat(caminho, &st) == 0 && S_ISREG(st.st_mode)
                            && (size_t)snprintf(cam, sizeof(cam), "%s", caminho) >= sizeof(cam)) cam[0] = '\0';
                } else {
                    if (vm->dir_script[0]) {
                        int nc = snprintf(cam, sizeof(cam), "%s/%s", vm->dir_script, caminho);
                        if (nc < 0 || (size_t)nc >= sizeof(cam)
                                || !(stat(cam, &st) == 0 && S_ISREG(st.st_mode))) cam[0] = '\0';
                    }
                    if (!cam[0] && stat(caminho, &st) == 0 && S_ISREG(st.st_mode)
                            && (size_t)snprintf(cam, sizeof(cam), "%s", caminho) >= sizeof(cam)) cam[0] = '\0';
                }
                if (!cam[0]) {
                    free(mp.b);
                    return ps_vm_erro_sistema(vm, ENOENT, caminho, NULL);
                }
                const char *nome_arq = ps_ultimo_sep(cam);
                nome_arq = nome_arq ? nome_arq + 1 : cam;
                FILE *f = fopen(cam, "rb");
                if (!f) { int e = errno; free(mp.b); return ps_vm_erro_sistema(vm, e, caminho, NULL); }
                fseek(f, 0, SEEK_END); long tam = ftell(f); fseek(f, 0, SEEK_SET);
                char *dados = malloc((size_t)(tam > 0 ? tam : 1));
                size_t rd = dados ? fread(dados, 1, (size_t)(tam > 0 ? tam : 0), f) : 0;
                fclose(f);
                if (!dados) { free(mp.b); BERRO(vm, "MemoryError", "sem memoria"); }
                char cab_p[1200];
                int np = snprintf(cab_p, sizeof(cab_p),
                                  "--%s\r\nContent-Disposition: form-data; name=\"%s\"; filename=\"%s\"\r\n"
                                  "Content-Type: application/octet-stream\r\n\r\n",
                                  boundary, COMO_STRING(k)->chars, nome_arq);
                if (np < 0 || np >= (int)sizeof(cab_p)
                    || sb_bytes(&mp, cab_p, np) != 0
                    || sb_bytes(&mp, dados, (int)rd) != 0
                    || sb_bytes(&mp, "\r\n", 2) != 0) falhou = 1;
                free(dados);
            }
        }
        char fecho[96];
        int nf = snprintf(fecho, sizeof(fecho), "--%s--\r\n", boundary);
        char ctl[160];
        int nct = snprintf(ctl, sizeof(ctl), "Content-Type: multipart/form-data; boundary=%s\r\n", boundary);
        if (falhou || sb_bytes(&mp, fecho, nf) != 0 || sb_bytes(&cabs, ctl, nct) != 0) {
            free(mp.b);
            BERRO(vm, "MemoryError", "sem memoria no multipart");
        }
        corpo = mp.b; ncorpo = (size_t)mp.n; corpo_livre = 1;
    }

    /* O ps_http lê `cabs` como C-string, mas SBuf não é NUL-terminado: sem
     * este byte final o cliente mandava LIXO do heap colado nos headers —
     * requests de tamanho errado que travavam o servidor esperando corpo
     * fantasma. Só aparecia quando o layout do heap deixava lixo não-nulo
     * logo após o buffer (dependia dos módulos rodados antes na suíte). */
    if (cabs.b && sb_bytes(&cabs, "\0", 1) != 0) { if (corpo_livre) free(corpo); BERRO(vm, "MemoryError", "sem memoria"); }

    /* estado já publicado pelo chamador -> seguro ceder no offload */
    /* agora sim: nada mais pode voltar por erro antes do envio.
     *
     * O CORPO NUNCA FICA NA MEMÓRIA DO MOTOR. Ele desce da rede direto pra um
     * arquivo: o que o usuário pediu com `save=`, ou um do motor, que some
     * junto com o Response. HEAD não tem corpo e não cria nada. */
    FILE *destino = NULL;
    char tmp[PS_CAMINHO_MAX] = "";
    int temporario = 0;
    const char *final = NULL;   /* `save=`: o caminho do usuário, ocupado só no fim */
    if (strcmp(metodo, "HEAD") != 0) {
        /* Com `save=`, o corpo desce num temporário NOMEADO na mesma pasta do
         * destino e só no sucesso vira o arquivo pedido (`rename` atômico).
         * Antes, com `save=`, o caminho do usuário era aberto com "wb" ANTES
         * de conectar: nome que não resolvia, conexão recusada ou timeout no
         * meio deixavam o arquivo dele zerado ou pela metade.
         *
         * SEM `save=`, o corpo desce num `tmpfile()` ANÔNIMO: sem nome em
         * pasta nenhuma, nada aparece num `os.ls` e nada sobra se o processo
         * for morto por sinal. */
        const char *dirs[3]; int nd = 0;
        char pasta[PS_CAMINHO_MAX];
        if (save_cam) {
            final = save_cam;
            const char *barra = ps_ultimo_sep(save_cam);
            if (barra && barra != save_cam) {
                /* cortada, a pasta do temporário seria OUTRA */
                size_t l = (size_t)(barra - save_cam);
                if (l >= sizeof pasta) {
                    if (corpo_livre) free(corpo);
                    return ps_vm_erro_sistema(vm, ENAMETOOLONG, save_cam, NULL);
                }
                memcpy(pasta, save_cam, l); pasta[l] = '\0';
            } else snprintf(pasta, sizeof pasta, "%s", barra ? "/" : ".");
            dirs[nd++] = pasta;
        }
        if (final) {
            /* `save=`: o arquivo do usuário é publicado por `rename` no fim, e
             * para isso o temporário precisa de NOME — vai pra mesma pasta do
             * destino, no mesmo sistema de arquivos, para o `rename` ser
             * atômico. Pedir isto é pedir um arquivo em disco: nada é
             * baixado sem alguém ter dito onde. O nome NÃO é `.ps_resposta_`:
             * esse padrão era o que aparecia na pasta por acidente. */
            int fd = -1;
            for (int i = 0; i < nd && fd < 0; i++)
                if (ps_vm_junta_caminho(tmp, sizeof tmp, dirs[i], ".jinga_save_XXXXXX") == 0)
                    fd = mkstemp(tmp);
            if (fd < 0) { int e = errno; if (corpo_livre) free(corpo);
                          return ps_vm_erro_sistema(vm, e, final, NULL); }
            destino = fdopen(fd, "wb");
            if (!destino) { int e = errno; close(fd); unlink(tmp); if (corpo_livre) free(corpo);
                            return ps_vm_erro_sistema(vm, e, tmp, NULL); }
        } else {
            /* SEM `save=` NADA NASCE NO DISCO, em pasta nenhuma. `tmpfile()`
             * devolve um arquivo anônimo (O_TMPFILE onde houver): não tem
             * nome, não aparece em `os.ls`, e o SO o apaga quando o fd fecha —
             * nem SIGKILL deixa sobra. Antes este ramo criava `.ps_resposta_*`
             * com `mkstemp` e dependia de um `unlink` logo em seguida; era o
             * que pingava um arquivo `.ps_resposta_XXXXXX` por `request.get()`
             * no diretório do projeto e em $TMPDIR. */
            destino = tmpfile();
            if (!destino) {
                /* `tmpfile()` da libc usa /tmp e ignora TMPDIR. Num sandbox com
                 * /tmp só de leitura (o bwrap dos portões) isso impede QUALQUER
                 * request sem `save=`, mesmo com TMPDIR apontando pra pasta
                 * gravável. Cai no mesmo anonimato por mkstemp+unlink: o nome
                 * some antes da rede, e o fd continua sendo o corpo. */
                int e_tmp = errno;
                const char *td = getenv("TMPDIR");
                if (td && *td && ps_vm_junta_caminho(tmp, sizeof tmp, td, ".jinga_resp_XXXXXX") == 0) {
                    int fd = mkstemp(tmp);
                    if (fd >= 0) {
                        destino = fdopen(fd, "wb");
                        if (destino) unlink(tmp);
                        else { int e = errno; close(fd); unlink(tmp); errno = e; }
                    }
                }
                if (!destino && !errno) errno = e_tmp;
            }
            if (destino) tmp[0] = '\0';    /* sem nome: nada a apagar depois */
        }
        if (!destino) { int e = errno; if (corpo_livre) free(corpo);
                        return ps_vm_erro_sistema(vm, e, final ? final : "arquivo temporario", NULL); }
        temporario = 1;
    }
    PSHttpResp hr;
    ReqOffload ro = { metodo, COMO_STRING(args[0])->chars, cabs.b ? cabs.b : "",
                      corpo, ncorpo, timeout, teto, destino, &hr, 0 };
    ps_vm_fib_offload(vm, req_http_offload, &ro);   /* rede numa thread: NÃO trava o worker */
    int rc = ro.rc;
    /* Disco cheio aparece no `fwrite` curto ou no flush do `fclose`. Ignorar os
     * dois era responder 200 com o arquivo truncado. */
    int e_io = 0;
    FILE *anon = NULL;   /* corpo sem `save=`: o fd anônimo VIRA o Response */
    int manter = 0;
    if (destino) {
        if (ferror(destino)) e_io = errno ? errno : EIO;
        if (!e_io && !final && rc == 0 && hr.nbaixado > 0) {
            /* Sem `save=`, o `tmpfile()` NÃO é fechado: ele é o corpo. O
             * `fflush` entrega os bytes e confere o disco cheio. */
            if (fflush(destino) != 0) e_io = errno ? errno : EIO;
            else { anon = destino; manter = 1; }
        }
        if (!manter && fclose(destino) != 0 && !e_io) e_io = errno ? errno : EIO;
    }
    if (corpo_livre) free(corpo);
    if (rc != 0) {
        char msg[300];
        snprintf(msg, sizeof(msg), "%s", hr.erro);
        char tp[32];
        snprintf(tp, sizeof(tp), "%s", hr.erro_tipo[0] ? hr.erro_tipo : "NetworkError");
        ps_http_resp_solta(&hr);
        if (anon) { fclose(anon); anon = NULL; }
        if (temporario && tmp[0]) unlink(tmp);
        snprintf(vm->erro, sizeof(vm->erro), "%.240s", msg);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "%.30s", tp);
        return -1;
    }
    if (e_io) {
        ps_http_resp_solta(&hr);
        if (anon) { fclose(anon); anon = NULL; }
        if (temporario && tmp[0]) unlink(tmp);
        return ps_vm_erro_sistema(vm, e_io, final ? final : "arquivo temporario", NULL);
    }
    /* Sucesso com `save=`: agora sim o arquivo do usuário é tocado — de uma
     * vez, pelo `rename` (o mesmo de `ps_http_resp_save`). Vale também pro corpo
     * vazio: foi ele que pediu o arquivo, e ele existe, vazio. */
    const char *arq = NULL;
    if (final) {
        if (rename(tmp, final) != 0) {
            int e = errno; unlink(tmp); ps_http_resp_solta(&hr);
            return ps_vm_erro_sistema(vm, e, final, NULL);
        }
        arq = final; temporario = 0;
    } else {
        /* Sem `save=`: o corpo é o `anon` (ou não há corpo). Nenhum nome em
         * disco, nada pra renomear, nada pra apagar no coletor. */
        temporario = 0;
    }
    int mrc = monta_response(vm, &hr, arq, temporario, anon, out);
    if (mrc != 0 && temporario && tmp[0]) unlink(tmp);
    ps_http_resp_solta(&hr);
    return mrc;
}

int ps_http_req_get(VM *v, Value *a, int n, Value *o)    { return request_comum(v, "get", "GET", a, n, o); }
int ps_http_req_post(VM *v, Value *a, int n, Value *o)   { return request_comum(v, "post", "POST", a, n, o); }
int ps_http_req_put(VM *v, Value *a, int n, Value *o)    { return request_comum(v, "put", "PUT", a, n, o); }
int ps_http_req_patch(VM *v, Value *a, int n, Value *o)  { return request_comum(v, "patch", "PATCH", a, n, o); }
int ps_http_req_delete(VM *v, Value *a, int n, Value *o) { return request_comum(v, "delete", "DELETE", a, n, o); }

/* head(url, headers, timeout) — só cabeçalhos, sem corpo. Remapeia pro layout
 * do request_comum (timeout é o 4º argumento lá). */
int ps_http_req_head(VM *v, Value *a, int n, Value *o)
{
    Value b[4];
    b[0] = n > 0 ? a[0] : MK_NULL();
    b[1] = n > 1 ? a[1] : MK_NULL();
    b[2] = MK_NULL();
    b[3] = n > 2 ? a[2] : MK_NULL();
    return request_comum(v, "head", "HEAD", b, n >= 3 ? 4 : n, o);
}

/* Drena as mensagens já chegadas e entrega ao on_message. Sem thread própria,
 * a entrega acontece aqui (chamado no send e no close) — o interpretador
 * entrega em background; o observável (mensagens processadas na ordem)
 * é o mesmo desde que o script dê uma chance à conexão antes de fechar.
 *
 * OFFLOAD (último pedaço do "async uniforme"): a ESPERA (poll com timeout) e a
 * LEITURA do frame (que pode bloquear no meio de um frame fatiado) rodam numa
 * thread do pool via fib_offload — a fibra cede e o worker atende outros
 * requests enquanto isso. Só dados C viajam pra thread; o callback on_message
 * (objetos da VM) roda de volta na fibra, na ordem de chegada. */
typedef struct { PhJkConn *c; int timeout_ms; int tem; int fr; char *raw; size_t nraw; } WsRecvOff;
static void ws_recv_off(void *p){ WsRecvOff *o = (WsRecvOff *)p;
    o->tem = ph_jk_ws_tem_dados(o->c, o->timeout_ms);
    if (o->tem) o->fr = ph_jk_ws_le_frame(o->c, &o->raw, &o->nraw); }

int ps_http_ws_drena(VM *vm, PSWsConn *w, int timeout_ms)
{
    /* `w` fica na pilha da VM enquanto o laço roda: o callback do usuário
     * (`chama_valor` abaixo) pode fechar esta mesma conexão — e aí ela sai
     * de `ws_vivos` e perde a raiz — ou disparar o GC por qualquer alocação.
     * Sem a raiz aqui, a volta seguinte do `for` lia `w->conn` de um objeto
     * já liberado. Toda saída faz o `vm->sp--` correspondente. */
    if (ps_vm_fixa_raiz(vm, MK_OBJ(w)) != 0) return -1;
    int rc = 0;
    for (;;) {
        if (!w->conn) break;
        WsRecvOff ro = { w->conn, timeout_ms, 0, 0, NULL, 0 };
        ps_vm_fib_offload(vm, ws_recv_off, &ro);
        if (!ro.tem) break;
        timeout_ms = 0;   /* só a primeira espera paga o timeout */
        char *raw = ro.raw;
        int fr = ro.fr;
        if (fr != 0) { free(raw); ph_jk_close(w->conn); w->conn = NULL; break; }
        if (w->on_msg.t == V_NULL || w->on_msg.t == V_UNSET) { free(raw); continue; }
        /* parseia como JSON; se falhar, entrega a string crua */
        Value sv = ps_vm_jk_str_val(vm, raw);
        free(raw);
        if (ps_vm_fixa_raiz(vm, sv) != 0) { rc = -1; break; }
        Value msg, um[1] = { sv };
        if (ps_vm_json_parse_texto(vm, um, 1, &msg) != 0) { vm->erro[0]='\0'; vm->erro_tipo[0]='\0'; msg = sv; }
        vm->stack[vm->sp - 1] = msg;   /* raiz troca pra mensagem final */
        Value ret;
        /* a drenagem ESPERA o callback: `async funct` roda aqui, em ordem, como
         * o handler do jinker — virar fibra solta deixaria a mensagem seguinte
         * passar na frente da que ainda está sendo tratada */
        int r = ps_vm_chama_valor_modo(vm, w->on_msg, &msg, 1, NULL, NULL, 0, 1, &ret);
        vm->sp--;                      /* a mensagem */
        if (r != 0) { rc = -1; break; }
    }
    vm->sp--;                          /* o `w` */
    return rc;
}

/* envio do WS cliente offloadado (o write pode bloquear se o buffer do peer
 * encher) — mesma thread do pool, a fibra cede. */
typedef struct { PhJkConn *c; const char *msg; size_t n; int rc; } WsSendOff;
static void ws_send_off(void *p){ WsSendOff *o = (WsSendOff *)p;
    if (!o->c) { o->rc = -1; return; }          /* conexão fechada no meio */
    o->rc = ph_jk_ws_envia_texto_cli(o->c, o->msg, o->n); }

int ps_http_ws_send(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "send", 1);
    PSWsConn *w = COMO_WSCONN(alvo);
    if (!w->conn) {
        /* o wrapper imprime e segue — não é erro capturável */
        printf("Error: não conectado\n");
        *out = MK_NULL();
        return 0;
    }
    /* mensagens pendentes primeiro, na ordem de chegada */
    if (ps_http_ws_drena(vm, w, 0) != 0) return -1;
    /* A drenagem roda o `on_message` do usuário, e ele pode FECHAR a conexão
     * (chamando `close`, ou porque o par desligou). Sem reconferir aqui, o
     * envio abaixo ia com o ponteiro nulo e o processo caía dentro do
     * `conn_escreve` — medido com o ASan na suíte do jinker. */
    if (!w->conn) {
        printf("Error: não conectado\n");
        *out = MK_NULL();
        return 0;
    }
    int rc;
    if (EH_STRING(args[0])) {
        PSString *s = COMO_STRING(args[0]);
        WsSendOff wo = { w->conn, s->chars, (size_t)s->len, 0 };
        ps_vm_fib_offload(vm, ws_send_off, &wo);
        rc = wo.rc;
    } else {
        SBUF_AUTO b = {0};
        if (json_escreve(vm, &b, &args[0], 0, 0) != 0) { REERRO(vm, "TypeError"); }
        WsSendOff wo = { w->conn, b.b ? b.b : "null", b.b ? (size_t)b.n : 4, 0 };
        ps_vm_fib_offload(vm, ws_send_off, &wo);
        rc = wo.rc;
    }
    if (rc != 0) { ph_jk_close(w->conn); w->conn = NULL; }
    *out = MK_NULL();
    return 0;
}

int ps_http_ws_on_message(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "on_message", 1);
    COMO_WSCONN(alvo)->on_msg = args[0];
    *out = MK_NULL();
    return 0;
}

int ps_http_ws_close(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args; (void)n;
    PSWsConn *w = COMO_WSCONN(alvo);
    if (w->conn) {
        /* última chance das mensagens em trânsito, como a thread do wrapper
         * teria processado antes do close */
        if (ps_http_ws_drena(vm, w, 200) != 0) return -1;
        if (w->conn) {
            ph_jk_ws_envia_close(w->conn, 1000, "");
            ph_jk_close(w->conn);
            w->conn = NULL;
        }
    }
    *out = MK_NULL();
    return 0;
}

/* connect+handshake do WebSocket de saída offloado (não trava o worker) */
typedef struct {
    const char *host; int porta; const char *path;
    char *erro; size_t nerro; PhJkConn *conn;
} WsConnOffload;
static void ws_conn_offload(void *p)
{
    WsConnOffload *o = (WsConnOffload *)p;
    o->conn = ph_jk_ws_conecta(o->host, o->porta, o->path, o->erro, o->nerro);
}

int ps_http_req_ws(VM *vm, Value *args, int n, Value *out)
{
    EXIGE_ARGS(vm, "ws_connect", 1);
    if (!EH_STRING(args[0])) BERRO(vm, "TypeError", "ws_connect() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    const char *url = COMO_STRING(args[0])->chars;

    /* parse ws://host[:porta][/path] — wss não suportado (o wrapper também
     * conecta sem TLS via websockets.connect pra ws://) */
    const char *p = url;
    if (strncmp(p, "ws://", 5) == 0) p += 5;
    char host[256]; int hi = 0;
    while (*p && *p != ':' && *p != '/' && hi < (int)sizeof(host) - 1) host[hi++] = *p++;
    host[hi] = '\0';
    int porta = 80;
    if (*p == ':') { p++; porta = 0; while (*p >= '0' && *p <= '9') porta = porta * 10 + (*p++ - '0'); }
    const char *path = *p ? p : "/";

    /* connect+handshake na thread do pool PRIMEIRO, objeto da VM DEPOIS —
     * a mesma ordem de `met_sk_accept`. O objeto nascia antes do offload, sem
     * raiz nenhuma; se outra fibra disparasse o GC durante o connect, `w` era
     * liberado e a linha `w->conn = wo.conn` escrevia em memória solta. O
     * offload só precisa de dados C (host, porta, path), então não há por que
     * o objeto existir antes. Falha de conexão NÃO erra: devolve o objeto
     * desconectado e o send avisa "não conectado". */
    char erro[256];
    WsConnOffload wo = { host, porta, path, erro, sizeof(erro), NULL };
    ps_vm_fib_offload(vm, ws_conn_offload, &wo);

    PSWsConn *w = calloc(1, sizeof(PSWsConn));
    if (!w) { if (wo.conn) ph_jk_close(wo.conn); BERRO(vm, "MemoryError", "sem memoria"); }
    w->obj.type = OBJ_WSCONN; w->obj.marked = 0;
    w->obj.next = vm->objetos; vm->objetos = (Obj *)w;
    w->url = strdup(url);
    w->on_msg = MK_NULL();
    w->conn = wo.conn;
    vm->alocado += sizeof(PSWsConn);
    /* entra na lista que o `sleep()` bombeia — e que o GC marca como raiz */
    if (vm->n_ws_vivos < 64) vm->ws_vivos[vm->n_ws_vivos++] = w;
    *out = MK_OBJ(w);
    return 0;
}

#define REQ_PARAMS "url,headers=Null,body=Null,timeout=Null,stream=Null,max_size=Null,fields=Null,file=Null,save=Null"
const MembroMod MOD_REQUEST[] = {
    { "get", ps_http_req_get, 0, REQ_PARAMS }, { "post", ps_http_req_post, 0, REQ_PARAMS },
    { "put", ps_http_req_put, 0, REQ_PARAMS }, { "patch", ps_http_req_patch, 0, REQ_PARAMS },
    { "delete", ps_http_req_delete, 0, REQ_PARAMS },
    { "head", ps_http_req_head, 0, "url,headers=Null,timeout=Null" },
    { "ws_connect", ps_http_req_ws, 0, "url" },
};
/* Os finalizers (a entrada da GC_INFO aponta pra cá). Cada um faz o
 * `vm->alocado -=` (a entrada da tabela põe tam=0) + libera os buffers. */
void ps_http_fin_response(VM *vm, Obj *o) {
    PSResponse *r = (PSResponse *)o;
    /* o arquivo do corpo é do motor quando ele mesmo o criou: some junto com a
     * resposta. O que o usuário pediu com `save=` é dele e fica. O corpo
     * anônimo (`anon`) some no `fclose`, sem nome em disco nenhum. */
    if (r->anon) { fclose(r->anon); r->anon = NULL; }
    if (r->arquivo) {
        if (r->temporario && r->dono == getpid()) unlink(r->arquivo);
        free(r->arquivo);
        r->arquivo = NULL;
    }
    vm->alocado -= sizeof(PSResponse);
}
void ps_http_fin_wsconn(VM *vm, Obj *o) {
    PSWsConn *w = (PSWsConn *)o;
    if (w->conn) ph_jk_close(w->conn);
    free(w->url);
    /* tira da lista do `sleep()`. Enquanto está nela é RAIZ do GC (ver
     * gc_coleta), então só chega aqui quem já foi fechado por `.close()` ou
     * quem está morrendo com a VM. */
    for (int i = 0; i < vm->n_ws_vivos; i++)
        if (vm->ws_vivos[i] == w) {
            vm->ws_vivos[i] = vm->ws_vivos[--vm->n_ws_vivos];
            break;
        }
    vm->alocado -= sizeof(PSWsConn);
}

/* As tabelas de métodos. `extern` no header com o tamanho NO declarador
 * (`[6]`/`[3]`): o `sizeof` funciona no núcleo e o compilador recusa aqui um
 * array com outra contagem. A ordem delas é o índice que TABELAS[]/
 * TAM_TABELA[] de jinga_vm.c leem — não muda sem mudar lá. */
const MetodoNat METODOS_RESP[6] = {
    { "decode", ps_http_resp_decode, "encoding=Null" }, { "content_type", ps_http_resp_content_type, "esperado" },
    { "get", ps_http_resp_get, "chave" }, { "get_json", ps_http_resp_get_json, "chave=Null" },
    { "json", ps_http_resp_json, NULL }, { "save", ps_http_resp_save, "caminho=Null" },
};
const MetodoNat METODOS_WSCONN[3] = {
    { "send", ps_http_ws_send, "data" },
    { "on_message", ps_http_ws_on_message, "callback" },
    { "close", ps_http_ws_close, NULL },
};
