/* O que o MOTOR usa, e só isso.
 *
 * O `jinga_vm.c` não inclui header de lib e não conhece layout de lib: inclui
 * este arquivo e chama estas funções. Nome, tipo e constante usados pelo motor
 * moram aqui — NOME DO MOTOR (`PhJkConn`, `PhJkReq`, `PH_JK_OK`…) — e o
 * `ps_jinker.h` continua sendo a superfície da lib, dela e de mais ninguém.
 *
 * Os tipos aqui são APELIDOS dos tipos da lib (`libs/ps_jinker_api.h` faz a
 * liga): o motor não tem um struct "dele" pra copiar — ele carrega o mesmo
 * objeto que a lib criou, sem conversão e sem duas versões do layout que
 * podem divergir. Trocando o que responde (a lib em C hoje, otra coisa
 * amanhã), a troca é só em `ps_helper.c` e neste header: o motor não muda.
 */
#include "jk_types.h"        /* os tipos da lib: PSJkConn, PSJkReq, PSJkParte… */
#ifndef PS_HELPER_H
#define PS_HELPER_H

/* ── conexão ────────────────────────────────────────────────────────────── */
/* Opaca: o layout é da lib; o motor só carrega o ponteiro. */
typedef PJConn PhJkConn;

int  ph_jk_listen(const char *host, int porta, char *erro, size_t ecap);
PhJkConn *ph_jk_accept(int fd_escuta, void *ssl_ctx, char *ip, size_t ipcap);
int  ph_jk_fd(const PhJkConn *c);
void ph_jk_close(PhJkConn *c);
void ph_jk_conn_solta_buf(PhJkConn *c);
int  ph_jk_conn_pendente(const PhJkConn *c);

/* ── requisição HTTP ────────────────────────────────────────────────────── */
typedef PJHdr PhJkHdr;

/* O mesmo objeto da lib (`PJReq`): o motor lê `metodo`, `path`, `query`,
 * `cabs`/`ncabs`, `corpo`/`ncorpo`, `keep_alive` e o `ar` (arena, dona: a lib). */
typedef PJReq PhJkReq;

#define PH_JK_OK        0
#define PH_JK_FECHA    (-1)
#define PH_JK_MALFORM  (-2)
#define PH_JK_NAOIMPL  (-3)

int  ph_jk_le_request(PhJkConn *c, PhJkReq *r);
void ph_jk_req_solta(PhJkReq *r);
const char *ph_jk_header(const PhJkReq *r, const char *nome);

/* ── resposta HTTP ──────────────────────────────────────────────────────── */
/* Valor do header `Server`. NULL/vazio = o header não é emitido. */
void ph_jk_servidor(const char *nome);

/* `extra` são linhas "Nome: valor\r\n" já prontas (ou NULL). Manda sempre
 * `Date` e `Content-Length`; `Server` conforme ph_jk_servidor().
 * 0 ok, -1 erro de escrita. */
int ph_jk_responde(PhJkConn *c, int status, const char *ctype,
                   const char *corpo, size_t ncorpo,
                   const char *extra, int keep_alive);

/* 0 servido; -1 a conexão caiu; -2 o arquivo não abriu (nada foi escrito). */
int ph_jk_serve_arquivo(PhJkConn *c, const PhJkReq *r, const char *caminho,
                        const char *ctype, const char *extra, int keep_alive);

const char *ph_jk_mime(const char *caminho);
void ph_jk_urldecode(char *s);
void ph_jk_urldecode_qs(char *s);

/* ── multipart/form-data ────────────────────────────────────────────────── */
/* O mesmo objeto da lib (`PJParte`). */
typedef PJParte PhJkParte;

int  ph_jk_multipart(const char *corpo, size_t n, const char *boundary,
                     PhJkParte **partes);
void ph_jk_partes_solta(PhJkParte *p, int n);

/* ── WebSocket CLIENTE (o `ws_connect` do módulo request) ───────────────── */
int ph_jk_ws_le_frame(PhJkConn *c, char **msg, size_t *n);
int ph_jk_ws_envia_close(PhJkConn *c, int codigo, const char *motivo);
PhJkConn *ph_jk_ws_conecta(const char *host, int porta, const char *path,
                           char *erro, size_t ecap);
int ph_jk_ws_envia_texto_cli(PhJkConn *c, const char *msg, size_t n);
int ph_jk_ws_tem_dados(PhJkConn *c, int timeout_ms);

/* ── TLS ────────────────────────────────────────────────────────────────── */
void *ph_jk_tls_ctx(const char *cert, const char *key, char *erro, size_t ecap);
void  ph_jk_tls_ctx_solta(void *ctx);
int ph_jk_tls_autogera(const char *cert_path, const char *key_path,
                       char *erro, size_t ecap);

#endif /* PS_HELPER_H */
