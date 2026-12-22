/*
 * vm/drv_mail.c — o driver do módulo `mail`.
 *
 * Fase 3b do PLANO-VM-MODULAR.md: este código morava em `jinga_vm.c` (o bloco
 * `── módulo mail`, o bloco `── MailServer`/`── MailReader` e os finalizers
 * MailServer/MailMessage/MailReader) e veio pra cá como MOVIMENTO — nenhuma
 * linha de lógica mudou. O que mudou é só o que atravessa a fronteira:
 * `static` dentro do TU virou `ps_vm_*` (string/dict/lista da VM, raiz,
 * erro), declarado em `jinga_vm_interno.h`, e as tabelas de membros e de
 * métodos ganharam nome próprio para o núcleo consultar.
 *
 * Continuam no núcleo, de propósito (D2, "movimento não reescrita"):
 *  - `fin_mailmsg` fecha o ciclo e vive com a GC (`GC_INFO`), mas o corpo
 *    dele é do driver: a tabela aponta para cá por `extern`.
 *  - a resolução `alvo.nome` (`TABELAS[]`/`TAM_TABELA[]`) aponta para
 *    `METODOS_MAILSRV`/`METODOS_MAILMSG`/`METODOS_MAILRD` daqui, na MESMA
 *    posição dos dois arrays (leia a nota deles em jinga_vm.c).
 *
 * Uma sub-fase por PR (regra 5 do plano): este arquivo move SÓ o mail.
 */
#include "jinga_vm_interno.h"
#include "helpers/ps_helper.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
/* Os nomes do núcleo, com os nomes da fronteira: as macros moram no
 * jinga_vm_interno.h e aqui só ganham o apelido curto que o bloco movido usa. */
#define MERRO        PS_VM_BERRO
#define BERRO        PS_VM_BERRO
#define ARGS_MET     PS_VM_ARGS_MET
#define CAMINHO_SEM_NUL(vm, s, oque) ps_vm_sem_byte_nulo((vm), (s), (oque), "nome de arquivo")

/* ── módulo mail ────────────────────────────────────────────────────────── */
/* SMTP/IMAP/MIME em C (libmail.c). O `conn` recebe o HOST como está escrito,
 * sem tabela de provedores. Sem porta, usa a do modo: 25/143 em texto puro,
 * 587/993 com TLS. */
#define MAIL_PORTA_SMTP 25
#define MAIL_PORTA_SMTP_TLS 587
#define MAIL_PORTA_IMAP 143
#define MAIL_PORTA_IMAP_TLS 993

/* Erro de rede vira OSError; erro de uso (ordem errada de chamada) vira
 * RuntimeError — é a divisão entre erro de rede e erro de uso. */
#define MAIL_ERRO_REDE(vm, msg) do { \
    snprintf((vm)->erro, sizeof((vm)->erro), "%s", msg); \
    snprintf((vm)->erro_tipo, sizeof((vm)->erro_tipo), "OSError"); \
    return -1; \
} while (0)

/* ── MailMessage: construção ────────────────────────────────────────────── */

int sb_txt(SBuf *b, const char *txt)
{
    return sb_bytes(b, txt, (int)strlen(txt));
}

int ps_mail_msg_add_cab(VM *vm, PSMailMsg *m, const char *nome, const char *valor)
{
    /* CR/LF num header abre um header NOVO: `subject("Oi\r\nBcc: x@y")` saia
     * com um Bcc de verdade. O sb_header ja blindava o caso nao-ASCII via RFC
     * 2047 — so o ASCII puro passava cru, e os dois ramos discordavam. */
    if (strpbrk(valor, "\r\n")) {
        char *r = ps_vm_repr_str_dup(valor, (int)strlen(valor));
        char v[180];
        snprintf(v, sizeof(v), "%s", r ? r : "");
        free(r);
        MERRO(vm, "ValueError",
              "header value appears to contain an embedded header: %s", v);
    }
    if (m->ncabs >= m->cap_cabs) {
        int nc = m->cap_cabs < 4 ? 4 : m->cap_cabs * 2;
        MailCab *nn = realloc(m->cabs, sizeof(MailCab) * (size_t)nc);
        if (!nn) MERRO(vm, "MemoryError", "sem memoria");
        m->cabs = nn; m->cap_cabs = nc;
    }
    m->cabs[m->ncabs].nome = strdup(nome);
    m->cabs[m->ncabs].valor = strdup(valor);
    if (!m->cabs[m->ncabs].nome || !m->cabs[m->ncabs].valor) {
        /* ncabs ainda não andou: a limpeza do chamador não alcança ESTE par. */
        free(m->cabs[m->ncabs].nome); free(m->cabs[m->ncabs].valor);
        m->cabs[m->ncabs].nome = NULL; m->cabs[m->ncabs].valor = NULL;
        MERRO(vm, "MemoryError", "sem memoria");
    }
    m->ncabs++;
    return 0;
}

int ps_mail_msg_add_parte(VM *vm, PSMailMsg *m, int anexo, const char *ct,
                             const char *dados, size_t n)
{
    if (m->npartes >= m->cap_partes) {
        int nc = m->cap_partes < 4 ? 4 : m->cap_partes * 2;
        MailParte *nn = realloc(m->partes, sizeof(MailParte) * (size_t)nc);
        if (!nn) MERRO(vm, "MemoryError", "sem memoria");
        m->partes = nn; m->cap_partes = nc;
    }
    MailParte *p = &m->partes[m->npartes];
    p->anexo = anexo;
    p->ct = strdup(ct);
    p->dados = malloc(n + 1);
    if (!p->ct || !p->dados) {
        free(p->ct); free(p->dados);
        p->ct = NULL; p->dados = NULL;
        MERRO(vm, "MemoryError", "sem memoria");
    }
    memcpy(p->dados, dados, n);
    p->dados[n] = '\0';
    p->ndados = n;
    m->npartes++;
    return 0;
}

static int texto_tem_nao_ascii(const char *s, int n)
{
    for (int i = 0; i < n; i++) if ((unsigned char)s[i] >= 0x80) return 1;
    return 0;
}

/* base64 quebrado em linhas de 76, como o email lib. */
static int sb_base64_76(SBuf *b, const char *dados, size_t n)
{
    char *tmp = malloc(((n + 2) / 3) * 4 + 4);
    if (!tmp) return -1;
    size_t nb = ps_base64_encode((const unsigned char *)dados, n, tmp);
    for (size_t i = 0; i < nb; i += 76) {
        size_t linha = nb - i < 76 ? nb - i : 76;
        if (sb_bytes(b, tmp + i, (int)linha) != 0 || sb_bytes(b, "\n", 1) != 0) {
            free(tmp); return -1;
        }
    }
    free(tmp);
    return 0;
}

/* Header, com RFC 2047 (=?utf-8?b?..?=) só quando tem byte não-ASCII. */
static int sb_header(SBuf *b, const char *nome, const char *valor)
{
    if (sb_bytes(b, nome, (int)strlen(nome)) != 0 || sb_bytes(b, ": ", 2) != 0) return -1;
    int nv = (int)strlen(valor);
    if (!texto_tem_nao_ascii(valor, nv))
        return sb_bytes(b, valor, nv) != 0 || sb_bytes(b, "\n", 1) != 0 ? -1 : 0;
    char *tmp = malloc(((size_t)nv + 2) / 3 * 4 + 4);
    if (!tmp) return -1;
    size_t nb = ps_base64_encode((const unsigned char *)valor, (size_t)nv, tmp);
    int rc = sb_bytes(b, "=?utf-8?b?", 10) != 0
          || sb_bytes(b, tmp, (int)nb) != 0
          || sb_bytes(b, "?=\n", 3) != 0;
    free(tmp);
    return rc ? -1 : 0;
}

/* Monta o MIME multipart/mixed. `boundary` fixo — quem compara normaliza. */
#define MAIL_BOUNDARY "===============0000000000000000000=="

int ps_mail_msg_monta(VM *vm, PSMailMsg *m, SBuf *b)
{
    if (sb_txt(b, "Content-Type: multipart/mixed; boundary=\"" MAIL_BOUNDARY "\"\n") != 0)
        MERRO(vm, "MemoryError", "sem memoria");
    if (sb_txt(b, "MIME-Version: 1.0\n") != 0) MERRO(vm, "MemoryError", "sem memoria");
    for (int i = 0; i < m->ncabs; i++)
        if (sb_header(b, m->cabs[i].nome, m->cabs[i].valor) != 0)
            MERRO(vm, "MemoryError", "sem memoria");
    if (sb_bytes(b, "\n", 1) != 0) MERRO(vm, "MemoryError", "sem memoria");

    for (int i = 0; i < m->npartes; i++) {
        MailParte *p = &m->partes[i];
        if (sb_txt(b, "--" MAIL_BOUNDARY "\n") != 0) MERRO(vm, "MemoryError", "sem memoria");
        if (p->anexo) {
            char cd[512];
            /* nome de arquivo com \r\n injetava header MIME na parte; sem
             * aspas, nome com espaco ja saia quebrado. Nome de anexo vem de
             * upload (request.file) ou de diretorio de terceiro. */
            char nomeseg[300];
            size_t nj = 0;
            for (const char *q = p->ct; *q && nj + 1 < sizeof(nomeseg); q++)
                if (*q != '\r' && *q != '\n' && *q != '"' && *q != '\\') nomeseg[nj++] = *q;
            nomeseg[nj] = '\0';
            snprintf(cd, sizeof(cd),
                     "Content-Type: application/octet-stream\n"
                     "MIME-Version: 1.0\n"
                     "Content-Transfer-Encoding: base64\n"
                     "Content-Disposition: attachment; filename=\"%s\"\n\n", nomeseg);
            if (sb_txt(b, cd) != 0) MERRO(vm, "MemoryError", "sem memoria");
        } else {
            char ph[128];
            snprintf(ph, sizeof(ph),
                     "Content-Type: %s; charset=\"utf-8\"\n"
                     "MIME-Version: 1.0\n"
                     "Content-Transfer-Encoding: base64\n\n", p->ct);
            if (sb_txt(b, ph) != 0) MERRO(vm, "MemoryError", "sem memoria");
        }
        if (sb_base64_76(b, p->dados, p->ndados) != 0) MERRO(vm, "MemoryError", "sem memoria");
        if (sb_bytes(b, "\n", 1) != 0) MERRO(vm, "MemoryError", "sem memoria");
    }
    if (sb_txt(b, "--" MAIL_BOUNDARY "--\n") != 0) MERRO(vm, "MemoryError", "sem memoria");
    return 0;
}

int ps_mail_met_mm_from(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "fromAddress", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "fromAddress() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    if (ps_mail_msg_add_cab(vm, COMO_MAILMSG(alvo), "From", COMO_STRING(args[0])->chars) != 0) return -1;
    *out = alvo;
    return 0;
}
int ps_mail_met_mm_to(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "toAddress", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "toAddress() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    if (ps_mail_msg_add_cab(vm, COMO_MAILMSG(alvo), "To", COMO_STRING(args[0])->chars) != 0) return -1;
    *out = alvo;
    return 0;
}
int ps_mail_met_mm_subject(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "subject", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "subject() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    if (ps_mail_msg_add_cab(vm, COMO_MAILMSG(alvo), "Subject", COMO_STRING(args[0])->chars) != 0) return -1;
    *out = alvo;
    return 0;
}
int ps_mail_met_mm_body(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 1 || n > 2) return ps_vm_erro_aridade(vm, "body", 1, 2, n);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "body() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    int html = (n == 2) && ps_vm_truthy(&args[1]);
    PSString *c = COMO_STRING(args[0]);
    if (ps_mail_msg_add_parte(vm, COMO_MAILMSG(alvo), 0, html ? "text/html" : "text/plain",
                          c->chars, (size_t)c->len) != 0) return -1;
    *out = alvo;
    return 0;
}
int ps_mail_met_mm_attach(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "attach", 1);
    PSMailMsg *m = COMO_MAILMSG(alvo);
    if (EH_PFILE(args[0])) {
        PSPoolFile *pf = COMO_PFILE(args[0]);
        PSString *by = EH_BYTES(pf->conteudo) ? COMO_BYTES(pf->conteudo) : NULL;
        if (ps_mail_msg_add_parte(vm, m, 1, pf->nome, by ? by->chars : "",
                              by ? (size_t)by->len : 0) != 0) return -1;
        *out = MK_BOOL(1);
        return 0;
    }
    /* O QRPoolFile é a imagem do QR ainda em memória (`qrcode.gen` e
     * `QRImage.to_file`), com nome e bytes como o PoolFile. A página do
     * `attach` promete anexá-lo, e o `to_file` ensina exatamente isso:
     * aceitar aqui evita o desvio de gravar em disco só pra anexar. */
    if (EH_QRFILE(args[0])) {
        PSQRFile *q = COMO_QRFILE(args[0]);
        PSString *by = EH_BYTES(q->conteudo) ? COMO_BYTES(q->conteudo) : NULL;
        if (ps_mail_msg_add_parte(vm, m, 1, q->nome, by ? by->chars : "",
                              by ? (size_t)by->len : 0) != 0) return -1;
        *out = MK_BOOL(1);
        return 0;
    }
    if (EH_STRING(args[0])) {
        if (CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o caminho") != 0) return -1;
        const char *caminho = COMO_STRING(args[0])->chars;
        /* Pasta é recusada ANTES de abrir, como no `open()` e no `os.readFile`:
         * no Linux e no macOS o fopen de pasta sucede e quem falha é o fread
         * (EISDIR), e no Windows o próprio abrir recusa com EACCES — o mesmo
         * anexo dava dois erros conforme o sistema. */
        struct stat st_anexo;
        if (stat(caminho, &st_anexo) == 0 && S_ISDIR(st_anexo.st_mode))
            BERRO(vm, "IOError", "[Errno %d] %s: '%.190s'", EISDIR, strerror(EISDIR), caminho);
        FILE *f = fopen(caminho, "rb");
        if (!f) {
            int er = errno;
            char fr[256];
            if (ps_vm_frase_caminho_texto(fr, sizeof(fr), "o caminho", caminho)) BERRO(vm, "IOError", "%s", fr);
            BERRO(vm, "IOError", "[Errno %d] %s: '%.190s'", er, strerror(er), caminho);
        }
        SBUF_AUTO b = {0};
        char ped[4096];
        size_t k;
        while ((k = fread(ped, 1, sizeof(ped), f)) > 0)
            if (sb_bytes(&b, ped, (int)k) != 0) { fclose(f); MERRO(vm, "MemoryError", "sem memoria"); }
        if (ferror(f)) {
            /* fopen de PASTA sucede no Linux, quem falha e o fread (EISDIR):
             * o anexo saia com ZERO byte e o attach devolvia True */
            int er = errno;
            fclose(f);
            BERRO(vm, "IOError", "[Errno %d] %s: '%.190s'", er, strerror(er), caminho);
        }
        fclose(f);
        const char *base = ps_ultimo_sep(caminho);
        base = base ? base + 1 : caminho;
        int rc = ps_mail_msg_add_parte(vm, m, 1, base, b.b ? b.b : "", (size_t)b.n);
        if (rc != 0) return -1;
        *out = MK_BOOL(1);
        return 0;
    }
    MERRO(vm, "TypeError", "attach() argument 1 must be str, not %s",
          ps_vm_nome_do_tipo_valor(args[0]));
}
int ps_mail_met_mm_asstring(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "get_as_string", 0, 0, n);
    SBUF_AUTO b = {0};
    if (ps_mail_msg_monta(vm, COMO_MAILMSG(alvo), &b) != 0) { return -1; }
    PSString *s = ps_vm_nova_string(vm, b.b ? b.b : "", b.n);
    if (!s) MERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(s);
    return 0;
}
/* ── MailServer ─────────────────────────────────────────────────────────── */

/* SMTP offloadado: a I/O de rede bloqueante (connect/login/envia) roda numa
 * thread do pool e a fibra cede — igual banco e HTTP, pra `await` no mail não
 * travar o worker. Só dados C viajam pra thread. */
/* o `ps_vm_fib_offload` (a I/O de rede cede a fibra) está declarado no
 * jinga_vm_interno.h: antes era um `static` repetido aqui em cada bloco. */
typedef struct { const char *host; int porta, tls; char *erro; size_t cap; PSMailConn *conn; } SmtpConnOff;
static void smtp_conn_off(void *p){ SmtpConnOff *o = (SmtpConnOff *)p;
    o->conn = ps_smtp_conecta(o->host, o->porta, o->tls, o->erro, o->cap); }
typedef struct { PSMailConn *c; const char *user, *senha; char *erro; size_t cap; int rc; } SmtpLoginOff;
static void smtp_login_off(void *p){ SmtpLoginOff *o = (SmtpLoginOff *)p;
    o->rc = ps_smtp_login(o->c, o->user, o->senha, o->erro, o->cap); }
typedef struct { PSMailConn *c; const char *de, *para, *msg; size_t n; char *erro; size_t cap; int rc; } SmtpSendOff;
static void smtp_send_off(void *p){ SmtpSendOff *o = (SmtpSendOff *)p;
    o->rc = ps_smtp_envia(o->c, o->de, o->para, o->msg, o->n, o->erro, o->cap); }
/* IMAP (leitura de mail) offloadado — reusa as structs conn/login do SMTP */
static void imap_conn_off(void *p){ SmtpConnOff *o = (SmtpConnOff *)p;
    o->conn = ps_imap_conecta(o->host, o->porta, o->tls, o->erro, o->cap); }
static void imap_login_off(void *p){ SmtpLoginOff *o = (SmtpLoginOff *)p;
    o->rc = ps_imap_login(o->c, o->user, o->senha, o->erro, o->cap); }
typedef struct { PSMailConn *c; const char *pasta; int readonly; char *erro; size_t cap; int rc; } ImapSelOff;
static void imap_sel_off(void *p){ ImapSelOff *o = (ImapSelOff *)p;
    o->rc = ps_imap_select(o->c, o->pasta, o->readonly, o->erro, o->cap); }
/* Escreve `chave: valor` (os dois texto) num dict recém-criado. Existe pra o
 * search() não repetir cinco vezes a criação das duas strings. */
static int mail_poe_str(VM *vm, PSDict *d, const char *chave, const char *valor)
{
    PSString *ck = ps_vm_nova_string(vm, chave, (int)strlen(chave));
    if (!ck) return -1;
    Value cv = MK_OBJ(ck);
    if (ps_vm_fixa_raiz(vm, cv) != 0) return -1;
    PSString *vs = ps_vm_nova_string(vm, valor, (int)strlen(valor));
    if (!vs) { vm->sp--; return -1; }
    Value vv = MK_OBJ(vs);
    int rc = ps_vm_dict_set(vm, d, &cv, &vv);
    vm->sp--;
    return rc;
}

typedef struct { PSMailConn *c; const char *crit; const char *termo;
                 char **ids; char *erro; size_t cap; int rc; } ImapSearchOff;
static void imap_search_off(void *p){ ImapSearchOff *o = (ImapSearchOff *)p;
    o->rc = ps_imap_search(o->c, o->crit, o->termo, o->ids, o->erro, o->cap); }
typedef struct { PSMailConn *c; const char *id; int corpo; char **msg; size_t *n;
                 char *erro; size_t cap; int rc; } ImapFetchOff;
static void imap_fetch_off(void *p){ ImapFetchOff *o = (ImapFetchOff *)p;
    o->rc = ps_imap_fetch(o->c, o->id, o->corpo, o->msg, o->n, o->erro, o->cap); }

int ps_mail_met_ms_conn(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 1 || n > 3) return ps_vm_erro_aridade(vm, "conn", 1, 3, n);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "conn() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    int porta_in = (n >= 2 && args[1].t == V_INT) ? (int)args[1].as.i : 0;
    int tls = (n >= 3) && ps_vm_truthy(&args[2]);
    char host[256];
    snprintf(host, sizeof(host), "%s", COMO_STRING(args[0])->chars);
    int porta = porta_in > 0 ? porta_in : (tls ? MAIL_PORTA_SMTP_TLS : MAIL_PORTA_SMTP);
    PSMailSrv *m = COMO_MAILSRV(alvo);
    if (m->conn) { ps_mail_solta(m->conn); m->conn = NULL; }
    char e[180];
    SmtpConnOff co = { host, porta, tls, e, sizeof(e), NULL };
    ps_vm_fib_offload(vm, smtp_conn_off, &co);   /* connect+TLS na thread: não trava */
    PSMailConn *c = co.conn;
    if (!c) MAIL_ERRO_REDE(vm, e);
    m->conn = c;
    *out = MK_BOOL(1);
    return 0;
}
int ps_mail_met_ms_login(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "login", 2);
    if (!EH_STRING(args[0]) || !EH_STRING(args[1]))
        MERRO(vm, "TypeError", "login() argument %d must be str, not %s",
              EH_STRING(args[0]) ? 2 : 1,
              ps_vm_nome_do_tipo_valor(EH_STRING(args[0]) ? args[1] : args[0]));
    PSMailSrv *m = COMO_MAILSRV(alvo);
    if (!m->conn) MERRO(vm, "RuntimeError", "erro de execução: chame .conn() antes de .login()");
    char e[180];
    SmtpLoginOff lo = { m->conn, COMO_STRING(args[0])->chars, COMO_STRING(args[1])->chars, e, sizeof(e), 0 };
    ps_vm_fib_offload(vm, smtp_login_off, &lo);   /* AUTH na thread: não trava */
    if (lo.rc != 0)
        MAIL_ERRO_REDE(vm, e);
    free(m->user);
    m->user = strdup(COMO_STRING(args[0])->chars);
    *out = MK_BOOL(1);
    return 0;
}
int ps_mail_met_ms_send(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 1 || n > 4) return ps_vm_erro_aridade(vm, "send", 1, 4, n);
    PSMailSrv *m = COMO_MAILSRV(alvo);
    if (!m->conn) MERRO(vm, "RuntimeError", "erro de execução: chame .conn() antes de .send()");

    SBuf b = {0};
    const char *para = NULL;
    if (EH_MAILMSG(args[0])) {
        PSMailMsg *msg = COMO_MAILMSG(args[0]);
        /* From padrão = usuário logado, se a mensagem não tiver um */
        int tem_from = 0;
        for (int i = 0; i < msg->ncabs; i++)
            if (strcmp(msg->cabs[i].nome, "From") == 0) tem_from = 1;
        if (!tem_from && m->user && ps_mail_msg_add_cab(vm, msg, "From", m->user) != 0) return -1;
        for (int i = 0; i < msg->ncabs; i++)
            if (strcmp(msg->cabs[i].nome, "To") == 0) para = msg->cabs[i].valor;
        if (ps_mail_msg_monta(vm, msg, &b) != 0) { sb_solta(&b); return -1; }
    } else {
        if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "send() argument 1 must be str, not %s",
                                      ps_vm_nome_do_tipo_valor(args[0]));
        const char *dest = COMO_STRING(args[0])->chars;
        const char *subj = (n >= 2 && EH_STRING(args[1])) ? COMO_STRING(args[1])->chars : "";
        const char *corpo = (n >= 3 && EH_STRING(args[2])) ? COMO_STRING(args[2])->chars : "";
        int html = (n >= 4) && ps_vm_truthy(&args[3]);
        PSMailMsg tmp = {0};
        /* o retorno era jogado fora: header recusado seguia pro envio */
        int rc = 0;
        if (m->user) rc = ps_mail_msg_add_cab(vm, &tmp, "From", m->user);
        if (rc == 0) rc = ps_mail_msg_add_cab(vm, &tmp, "To", dest);
        if (rc == 0) rc = ps_mail_msg_add_cab(vm, &tmp, "Subject", subj);
        if (rc == 0) rc = ps_mail_msg_add_parte(vm, &tmp, 0, html ? "text/html" : "text/plain",
                                            corpo, strlen(corpo));
        if (rc == 0) rc = ps_mail_msg_monta(vm, &tmp, &b);
        para = dest;
        for (int k = 0; k < tmp.ncabs; k++) { free(tmp.cabs[k].nome); free(tmp.cabs[k].valor); }
        free(tmp.cabs);
        for (int k = 0; k < tmp.npartes; k++) { free(tmp.partes[k].ct); free(tmp.partes[k].dados); }
        free(tmp.partes);
        if (rc != 0) { sb_solta(&b); return -1; }
    }
    char e[180];
    SmtpSendOff so = { m->conn, m->user ? m->user : "", para ? para : "",
                       b.b ? b.b : "", (size_t)b.n, e, sizeof(e), 0 };
    ps_vm_fib_offload(vm, smtp_send_off, &so);   /* MAIL/RCPT/DATA na thread: não trava */
    int rc = so.rc;
    if (rc != 0) { sb_solta(&b); MAIL_ERRO_REDE(vm, e); }
    sb_solta(&b);
    *out = MK_BOOL(1);
    return 0;
}
int ps_mail_met_ms_quit(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    PSMailSrv *m = COMO_MAILSRV(alvo);
    if (m->conn) { ps_smtp_quit(m->conn); m->conn = NULL; }
    *out = MK_BOOL(1);
    return 0;
}

/* ── MailReader ─────────────────────────────────────────────────────────── */

int ps_mail_met_mr_conn(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n < 1 || n > 3) return ps_vm_erro_aridade(vm, "conn", 1, 3, n);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "conn() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    int porta_in = (n >= 2 && args[1].t == V_INT) ? (int)args[1].as.i : 0;
    int tls = (n >= 3) && ps_vm_truthy(&args[2]);
    char host[256];
    snprintf(host, sizeof(host), "%s", COMO_STRING(args[0])->chars);
    int porta = porta_in > 0 ? porta_in : (tls ? MAIL_PORTA_IMAP_TLS : MAIL_PORTA_IMAP);
    PSMailMsg_reader *m = COMO_MAILRD(alvo);
    if (m->conn) { ps_mail_solta(m->conn); m->conn = NULL; }
    char e[180];
    SmtpConnOff co = { host, porta, tls, e, sizeof(e), NULL };
    ps_vm_fib_offload(vm, imap_conn_off, &co);   /* connect+TLS IMAP na thread: não trava */
    PSMailConn *c = co.conn;
    if (!c) MAIL_ERRO_REDE(vm, e);
    m->conn = c;
    *out = MK_BOOL(1);
    return 0;
}
int ps_mail_met_mr_login(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "login", 2);
    if (!EH_STRING(args[0]) || !EH_STRING(args[1]))
        MERRO(vm, "TypeError", "login() argument %d must be str, not %s",
              EH_STRING(args[0]) ? 2 : 1,
              ps_vm_nome_do_tipo_valor(EH_STRING(args[0]) ? args[1] : args[0]));
    PSMailMsg_reader *m = COMO_MAILRD(alvo);
    if (!m->conn) MERRO(vm, "RuntimeError", "erro de execução: chame .conn() antes de .login()");
    char e[180];
    SmtpLoginOff lo = { m->conn, COMO_STRING(args[0])->chars, COMO_STRING(args[1])->chars, e, sizeof(e), 0 };
    ps_vm_fib_offload(vm, imap_login_off, &lo);   /* AUTH IMAP na thread: não trava */
    if (lo.rc != 0)
        MAIL_ERRO_REDE(vm, e);
    *out = MK_BOOL(1);
    return 0;
}
int ps_mail_met_mr_select(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n > 2) return ps_vm_erro_aridade(vm, "select", 0, 2, n);
    PSMailMsg_reader *m = COMO_MAILRD(alvo);
    if (!m->conn) MERRO(vm, "RuntimeError", "erro de execução: chame .conn() e .login() antes de .select()");
    const char *pasta = (n >= 1 && EH_STRING(args[0])) ? COMO_STRING(args[0])->chars : "INBOX";
    int readonly = (n >= 2) ? ps_vm_truthy(&args[1]) : 1;
    char e[180];
    ImapSelOff so = { m->conn, pasta, readonly, e, sizeof(e), 0 };
    ps_vm_fib_offload(vm, imap_sel_off, &so);   /* SELECT IMAP na thread: não trava */
    if (so.rc != 0)
        MAIL_ERRO_REDE(vm, e);
    m->teve_select = 1;
    *out = alvo;
    return 0;
}
int ps_mail_met_mr_search(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    if (n > 4) return ps_vm_erro_aridade(vm, "search", 0, 4, n);
    PSMailMsg_reader *m = COMO_MAILRD(alvo);
    /* dois passos, duas frases: sem conexão o conselho ".select()" só leva a
     * outro erro */
    if (!m->conn) MERRO(vm, "RuntimeError", "erro de execução: chame .conn() e .login() antes de .search()");
    if (!m->teve_select)
        MERRO(vm, "RuntimeError", "erro de execução: chame .select() antes de .search()");
    const char *crit = (n >= 1 && EH_STRING(args[0])) ? COMO_STRING(args[0])->chars : "ALL";
    const char *termo = (n >= 2 && EH_STRING(args[1])) ? COMO_STRING(args[1])->chars : NULL;
    int64_t limite = (n >= 3 && args[2].t == V_INT) ? args[2].as.i : -1;
    int com_corpo = (n >= 4) ? ps_vm_truthy(&args[3]) : 0;

    char e[220];
    char *ids = NULL;
    ImapSearchOff so = { m->conn, crit, termo, &ids, e, sizeof(e), 0 };
    ps_vm_fib_offload(vm, imap_search_off, &so);
    if (so.rc != 0) MAIL_ERRO_REDE(vm, e);

    /* O SEARCH devolve os ids em ordem CRESCENTE (mais antigo primeiro) e o
     * `limit` pede os MAIS RECENTES — então a lista é lida de trás pra frente
     * e o resultado sai do mais novo pro mais velho. */
    int cap_id = 16, nid = 0;
    char **lista = malloc(sizeof(char *) * (size_t)cap_id);
    if (!lista) { free(ids); MERRO(vm, "MemoryError", "sem memoria em search()"); }
    for (char *tok = strtok(ids, " \t\r\n"); tok; tok = strtok(NULL, " \t\r\n")) {
        if (nid >= cap_id) {
            cap_id *= 2;
            char **nl = realloc(lista, sizeof(char *) * (size_t)cap_id);
            if (!nl) { free(lista); free(ids); MERRO(vm, "MemoryError", "sem memoria em search()"); }
            lista = nl;
        }
        lista[nid++] = tok;
    }

    int quantos = nid;
    if (limite >= 0 && limite < quantos) quantos = (int)limite;

    vm->sp = vm->sp;   /* estado publicado: o laço abaixo aloca e pode coletar */
    PSList *res = ps_vm_lista_com_cap(vm, quantos > 0 ? quantos : 1, OBJ_LIST);
    if (!res) { free(lista); free(ids); MERRO(vm, "MemoryError", "sem memoria em search()"); }
    if (ps_vm_fixa_raiz(vm, MK_OBJ(res)) != 0) { free(lista); free(ids);
        MERRO(vm, "RuntimeError", "estouro da pilha em search()"); }

    for (int k = 0; k < quantos; k++) {
        const char *id = lista[nid - 1 - k];        /* do mais recente pro mais antigo */
        char *msg = NULL; size_t nmsg = 0;
        ImapFetchOff fo = { m->conn, id, com_corpo, &msg, &nmsg, e, sizeof(e), 0 };
        ps_vm_fib_offload(vm, imap_fetch_off, &fo);
        if (fo.rc != 0) { vm->sp--; free(lista); free(ids); MAIL_ERRO_REDE(vm, e); }

        PSDict *d = ps_vm_novo_dict(vm, 8);
        if (!d) { free(msg); vm->sp--; free(lista); free(ids);
                  MERRO(vm, "MemoryError", "sem memoria em search()"); }
        Value dv = MK_OBJ(d);
        if (ps_vm_fixa_raiz(vm, dv) != 0) { free(msg); vm->sp--; free(lista); free(ids);
            MERRO(vm, "RuntimeError", "estouro da pilha em search()"); }

        mail_poe_str(vm, d, "id", id);
        /* From/Subject podem vir codificados (RFC 2047) — decodifica pra UTF-8 */
        static const char *CAMPO[3] = { "from", "subject", "date" };
        static const char *HDR[3]   = { "From", "Subject", "Date" };
        for (int q = 0; q < 3; q++) {
            char *v = ps_mime_header(msg, nmsg, HDR[q]);
            char *dec = v ? ps_mime_decodifica_header(v, strlen(v)) : NULL;
            mail_poe_str(vm, d, CAMPO[q], dec ? dec : (v ? v : ""));
            free(dec); free(v);
        }
        if (com_corpo) {
            char *corpo = ps_mime_corpo(msg, nmsg);
            mail_poe_str(vm, d, "body", corpo ? corpo : "");
            free(corpo);
        }
        free(msg);
        vm->sp--;                                    /* solta o dict */
        if (res->len >= res->cap && ps_vm_cresce_lista(vm, res) != 0) {
            vm->sp--; free(lista); free(ids);
            MERRO(vm, "MemoryError", "sem memoria em search()");
        }
        res->itens[res->len++] = dv;
    }
    vm->sp--;
    free(lista);
    free(ids);
    *out = MK_OBJ(res);
    return 0;
}
int ps_mail_met_mr_body(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "body", 1);
    PSMailMsg_reader *m = COMO_MAILRD(alvo);
    if (!m->conn) MERRO(vm, "RuntimeError", "erro de execução: chame .conn() e .login() antes de .body()");
    if (!m->teve_select)
        MERRO(vm, "RuntimeError", "erro de execução: chame .select() antes de .body()");
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "body() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    const char *id = COMO_STRING(args[0])->chars;

    char e[220];
    char *msg = NULL; size_t nmsg = 0;
    /* RFC822 inteiro (corpo=1): o `.search()` sem `include_body` traz só o
     * header, então quem quer o texto vem aqui com o id daquele e-mail. */
    ImapFetchOff fo = { m->conn, id, 1, &msg, &nmsg, e, sizeof(e), 0 };
    ps_vm_fib_offload(vm, imap_fetch_off, &fo);
    if (fo.rc != 0) MAIL_ERRO_REDE(vm, e);

    char *corpo = ps_mime_corpo(msg, nmsg);
    free(msg);
    PSString *r = ps_vm_nova_string(vm, corpo ? corpo : "", corpo ? (int)strlen(corpo) : 0);
    free(corpo);
    if (!r) MERRO(vm, "MemoryError", "sem memoria em body()");
    *out = MK_OBJ(r);
    return 0;
}
int ps_mail_met_mr_close(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    PSMailMsg_reader *m = COMO_MAILRD(alvo);
    if (m->conn) { ps_imap_close(m->conn, m->teve_select); m->conn = NULL; m->teve_select = 0; }
    *out = MK_BOOL(1);
    return 0;
}

/* ── construtores do módulo ─────────────────────────────────────────────── */

int ps_mail_mod_server(VM *vm, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "MailServer", 0, 0, n);
    PSMailSrv *m = calloc(1, sizeof(PSMailSrv));
    if (!m) BERRO(vm, "MemoryError", "sem memoria");
    m->obj.type = OBJ_MAILSRV; m->obj.marked = 0;
    m->obj.next = vm->objetos; vm->objetos = (Obj *)m;
    vm->alocado += sizeof(PSMailSrv);
    *out = MK_OBJ(m);
    return 0;
}
int ps_mail_mod_message(VM *vm, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "MailMessage", 0, 0, n);
    PSMailMsg *m = calloc(1, sizeof(PSMailMsg));
    if (!m) BERRO(vm, "MemoryError", "sem memoria");
    m->obj.type = OBJ_MAILMSG; m->obj.marked = 0;
    m->obj.next = vm->objetos; vm->objetos = (Obj *)m;
    vm->alocado += sizeof(PSMailMsg);
    *out = MK_OBJ(m);
    return 0;
}
int ps_mail_mod_reader(VM *vm, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "MailReader", 0, 0, n);
    PSMailMsg_reader *m = calloc(1, sizeof(PSMailMsg_reader));
    if (!m) BERRO(vm, "MemoryError", "sem memoria");
    m->obj.type = OBJ_MAILRD; m->obj.marked = 0;
    m->obj.next = vm->objetos; vm->objetos = (Obj *)m;
    vm->alocado += sizeof(PSMailMsg_reader);
    *out = MK_OBJ(m);
    return 0;
}

const MembroMod MOD_MAIL[3] = {
    { "MailServer", ps_mail_mod_server, 0, NULL },
    { "MailMessage", ps_mail_mod_message, 0, NULL },
    { "MailReader", ps_mail_mod_reader, 0, NULL },
};



/* As tabelas de métodos. `extern` no header com o tamanho NO declarador
 * (`[4]`, `[6]`, `[6]`): o `sizeof` funciona no núcleo e o compilador recusa
 * aqui um array com outra contagem. A ordem delas e o índice que
 * `TABELAS[]`/`TAM_TABELA[]` de jinga_vm.c leem — não muda sem mudar lá. */
const MetodoNat METODOS_MAILSRV[4] = {
    { "conn", ps_mail_met_ms_conn, "host,port=Null,tls=False" }, { "login", ps_mail_met_ms_login, "usuario,senha" },
    { "send", ps_mail_met_ms_send, "to_or_msg,subject=Null,body=Null,html=False" }, { "quit", ps_mail_met_ms_quit, NULL },
};
const MetodoNat METODOS_MAILMSG[6] = {
    { "fromAddress", ps_mail_met_mm_from, "endereco" }, { "toAddress", ps_mail_met_mm_to, "endereco" },
    { "subject", ps_mail_met_mm_subject, "titulo" }, { "body", ps_mail_met_mm_body, "conteudo,is_html=False" },
    { "attach", ps_mail_met_mm_attach, "arquivo_ou_caminho" }, { "get_as_string", ps_mail_met_mm_asstring, NULL },
};
const MetodoNat METODOS_MAILRD[6] = {
    { "conn", ps_mail_met_mr_conn, "host,port=Null,tls=False" }, { "login", ps_mail_met_mr_login, "usuario,senha" },
    { "select", ps_mail_met_mr_select, "folder=\"INBOX\",readonly=True" },
    { "search", ps_mail_met_mr_search, "criterion_type=\"ALL\",term=Null,limit=Null,include_body=False" },
    { "body", ps_mail_met_mr_body, "id" }, { "close", ps_mail_met_mr_close, NULL },
};

/* Os finalizers (a entrada da GC_INFO aponta pra cá). Cada um faz o
 * `vm->alocado -=` (a entrada da tabela põe tam=0) + libera os buffers. */
void ps_mail_fin_srv(VM *vm, Obj *o) {
    PSMailSrv *m = (PSMailSrv *)o;
    if (m->conn) ps_mail_solta(m->conn);   /* socket órfão: só fecha */
    free(m->user);
    vm->alocado -= sizeof(PSMailSrv);
}
void ps_mail_fin_rd(VM *vm, Obj *o) {
    PSMailMsg_reader *m = (PSMailMsg_reader *)o;
    if (m->conn) ps_mail_solta(m->conn);
    vm->alocado -= sizeof(PSMailMsg_reader);
}
void ps_mail_fin_msg(VM *vm, Obj *o) {
    PSMailMsg *m = (PSMailMsg *)o;
    for (int k = 0; k < m->ncabs; k++) { free(m->cabs[k].nome); free(m->cabs[k].valor); }
    free(m->cabs);
    for (int k = 0; k < m->npartes; k++) { free(m->partes[k].ct); free(m->partes[k].dados); }
    free(m->partes);
    vm->alocado -= sizeof(PSMailMsg);
}
