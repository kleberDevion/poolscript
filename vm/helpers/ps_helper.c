/* O que o MOTOR usa das libs — ver ps_helper.h.
 *
 * Cada função daqui faz o que o motor precisa e fala com a lib por dentro,
 * com o nome que a lib escolheu. Nome de tipo, de função e de constante da
 * lib não atravessa para o motor: `PSJkReq` e `ps_jk_*` existem só neste
 * arquivo, abaixo desta linha.
 *
 * A exceção é `ph_jk_servidor`: o `Server` das respostas é escolhido aqui e
 * repassado pra lib — nunca escrito como literal em C, nem na lib nem no
 * motor. String vazia = o header não é emitido (é o "ofuscar").
 */
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "ps_helper.h"    /* o que o motor usa */
#include "jk_types.h" /* a cara da lib: ps_jinker.h + ps_so.h + ps_hash.h */

/* ── conexão ────────────────────────────────────────────────────────────── */

int ph_jk_listen(const char *host, int porta, char *erro, size_t ecap)
{
    return ps_jk_listen(host, porta, erro, ecap);
}

PhJkConn *ph_jk_accept(int fd_escuta, void *ssl_ctx, char *ip, size_t ipcap)
{
    return ps_jk_accept(fd_escuta, ssl_ctx, ip, ipcap);
}

int ph_jk_fd(const PhJkConn *c) { return ps_jk_fd(c); }
void ph_jk_close(PhJkConn *c) { ps_jk_close(c); }
void ph_jk_conn_solta_buf(PhJkConn *c) { ps_jk_conn_solta_buf(c); }
int ph_jk_conn_pendente(const PhJkConn *c) { return ps_jk_conn_pendente(c); }

/* ── requisição HTTP ────────────────────────────────────────────────────── */

int ph_jk_le_request(PhJkConn *c, PhJkReq *r)
{
    memset(r, 0, sizeof(*r));
    return ps_jk_le_request(c, r);
}

void ph_jk_req_solta(PhJkReq *r) { ps_jk_req_solta(r); }

const char *ph_jk_header(const PhJkReq *r, const char *nome)
{
    if (!r->cabs)
        return NULL;
    for (int i = 0; i < r->ncabs; i++)
        if (r->cabs[i].nome && strcasecmp(r->cabs[i].nome, nome) == 0)
            return r->cabs[i].valor;
    return NULL;
}

/* ── resposta HTTP ──────────────────────────────────────────────────────── */

/* O `Server` vale até o fim do processo: a lib guarda o ponteiro, não copia.
 * Por isso a cópia é feita aqui — o valor pode vir de um objeto da VM, que o
 * coletor libera. */
void ph_jk_servidor(const char *nome)
{
    static char copia[192];
    if (!nome || !nome[0]) { ps_jk_servidor(NULL); return; }
    snprintf(copia, sizeof(copia), "%s", nome);
    ps_jk_servidor(copia);
}

int ph_jk_responde(PhJkConn *c, int status, const char *ctype,
                   const char *corpo, size_t ncorpo,
                   const char *extra, int keep_alive)
{
    return ps_jk_responde(c, status, ctype, corpo, ncorpo, extra, keep_alive);
}

int ph_jk_serve_arquivo(PhJkConn *c, const PhJkReq *r, const char *caminho,
                        const char *ctype, const char *extra, int keep_alive)
{
    return ps_jk_serve_arquivo(c, r, caminho, ctype, extra, keep_alive);
}

/* ── utilidades ─────────────────────────────────────────────────────────── */

const char *ph_jk_mime(const char *caminho) { return ps_jk_mime(caminho); }
void ph_jk_urldecode(char *s) { ps_jk_urldecode(s); }
void ph_jk_urldecode_qs(char *s) { ps_jk_urldecode_qs(s); }

/* ── multipart/form-data ────────────────────────────────────────────────── */

int ph_jk_multipart(const char *corpo, size_t n, const char *boundary,
                    PhJkParte **partes)
{
    return ps_jk_multipart(corpo, n, boundary, partes);
}

void ph_jk_partes_solta(PhJkParte *p, int n) { ps_jk_partes_solta(p, n); }

/* ── WebSocket CLIENTE ──────────────────────────────────────────────────── */

int ph_jk_ws_le_frame(PhJkConn *c, char **msg, size_t *n) { return ps_jk_ws_le_frame(c, msg, n); }
int ph_jk_ws_envia_close(PhJkConn *c, int codigo, const char *motivo)
{
    return ps_jk_ws_envia_close(c, codigo, motivo);
}
PhJkConn *ph_jk_ws_conecta(const char *host, int porta, const char *path,
                           char *erro, size_t ecap)
{
    return ps_jk_ws_conecta(host, porta, path, erro, ecap);
}
int ph_jk_ws_envia_texto_cli(PhJkConn *c, const char *msg, size_t n)
{
    return ps_jk_ws_envia_texto_cli(c, msg, n);
}
int ph_jk_ws_tem_dados(PhJkConn *c, int timeout_ms) { return ps_jk_ws_tem_dados(c, timeout_ms); }

/* ── TLS ────────────────────────────────────────────────────────────────── */

void *ph_jk_tls_ctx(const char *cert, const char *key, char *erro, size_t ecap)
{
    return ps_jk_tls_ctx(cert, key, erro, ecap);
}
void ph_jk_tls_ctx_solta(void *ctx) { ps_jk_tls_ctx_solta(ctx); }
int ph_jk_tls_autogera(const char *cert_path, const char *key_path,
                       char *erro, size_t ecap)
{
    return ps_jk_tls_autogera(cert_path, key_path, erro, ecap);
}
