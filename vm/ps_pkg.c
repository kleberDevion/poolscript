/*
 * Gerenciador de pacotes da Jinga — ver ps_pkg.h.
 *
 * A verdade do que está instalado é o SISTEMA DE ARQUIVOS (os arquivos em
 * commands/ e libs/); o installed.json é reescrito a partir dele a cada
 * operação, pra quem lê o estado de fora. config.json guarda o registry_url.
 */
#define _GNU_SOURCE 1
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <dirent.h>
#include <unistd.h>
#include "ps_win.h"     /* só no Windows: mkdir de um argumento, setenv */

#include "ps_pkg.h"

/* A pasta do usuário (a MESMA variável que o motor lê pro `import`, em
 * ps_so.h) e o separador do PATH mudam no Windows. */
#include "ps_so.h"
#define PKG_HOME_VAR  PS_HOME_VAR
#if defined(_WIN32)
#  define PKG_PATH_SEP  ';'
#else
#  define PKG_PATH_SEP  ':'
#endif
#include "h_http.h"
#include "ps_ext.h"
#include "h_hash.h"

/* ── caminhos ───────────────────────────────────────────────────────────── */

/* A pasta do usuário: `$JINGA_HOME` (ou `$POOLSCRIPT_HOME`, o nome de antes do
 * rename), senão `~/.jinga`. Uma `~/.poolscript` de antes é MOVIDA pra
 * `~/.jinga` na primeira chamada (`rename(2)`: mesmo sistema de arquivos),
 * com um aviso de uma linha — os comandos e libs instalados continuam
 * valendo. Se não der pra mover, ela continua sendo usada onde está. */
static int pkg_home(char *out, size_t cap)
{
    const char *over = getenv("JINGA_HOME");
    if (!over || !*over) over = getenv("POOLSCRIPT_HOME");
    if (over && *over) { snprintf(out, cap, "%s", over); return 0; }
    const char *h = getenv(PKG_HOME_VAR);
    if (!h || !*h) return -1;
    snprintf(out, cap, "%s/.jinga", h);
    char velha[1024];
    snprintf(velha, sizeof(velha), "%s/.poolscript", h);
    struct stat st;
    if (stat(out, &st) != 0 && stat(velha, &st) == 0 && S_ISDIR(st.st_mode)) {
        if (rename(velha, out) == 0)
            fprintf(stderr, "jpkg: %s virou %s (a pasta da Jinga mudou de nome)\n", velha, out);
        else
            snprintf(out, cap, "%s", velha);
    }
    return 0;
}

static void mkdirp(const char *caminho)
{
    /* cria cada nível; ignora "já existe" */
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", caminho);
    for (char *p = tmp + 1; *p; p++) {
        if (ps_eh_sep(*p)) { char s = *p; *p = '\0'; mkdir(tmp, 0755); *p = s; }
    }
    mkdir(tmp, 0755);
}

static int pkg_dirs(char *home, size_t cap)
{
    if (pkg_home(home, cap) != 0) {
        fprintf(stderr, "Erro: nao consegui achar a pasta do usuario (defina %s ou JINGA_HOME)\n", PKG_HOME_VAR);
        return -1;
    }
    char d[1200];
    snprintf(d, sizeof(d), "%s/commands", home); mkdirp(d);
    snprintf(d, sizeof(d), "%s/libs", home);     mkdirp(d);
    snprintf(d, sizeof(d), "%s/bin", home);      mkdirp(d);
    return 0;
}

/* ── E/S de arquivo ─────────────────────────────────────────────────────── */

static char *ler_txt(const char *caminho, size_t *tam)
{
    FILE *f = fopen(caminho, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
    if (n < 0) { fclose(f); return NULL; }
    char *b = malloc((size_t)n + 1);
    if (!b) { fclose(f); return NULL; }
    size_t lidos = fread(b, 1, (size_t)n, f);
    fclose(f);
    b[lidos] = '\0';
    if (tam) *tam = lidos;
    return b;
}

static int escrever_txt(const char *caminho, const char *dados, size_t n)
{
    FILE *f = fopen(caminho, "wb");
    if (!f) return -1;
    if (n && fwrite(dados, 1, n, f) != n) { fclose(f); return -1; }
    fclose(f);
    return 0;
}

static int existe(const char *caminho)
{
    struct stat st;
    return stat(caminho, &st) == 0 && S_ISREG(st.st_mode);
}
static int eh_dir(const char *caminho)
{
    struct stat st;
    return stat(caminho, &st) == 0 && S_ISDIR(st.st_mode);
}
/* pacote de pasta: diretorio com __init<ext> (o import do motor resolve
 * `import Nome` como libs/Nome/__init.pr e `from Nome.x` como libs/Nome/x.pr). */
static int eh_pacote_pasta(const char *caminho)
{
    if (!eh_dir(caminho)) return 0;
    char init[1400];
    for (int e = 0; e < 3; e++) {
        const char *ext = e == 0 ? PS_EXT : e == 1 ? PS_EXT_JG : PS_EXT_JIN;
        snprintf(init, sizeof(init), "%s/__init__%s", caminho, ext);
        if (existe(init)) return 1;
    }
    return 0;
}
/* copia arvore de diretorios (recursivo), sem system() */
static int copia_arvore(const char *src, const char *dst)
{
    struct stat st;
    if (stat(src, &st) != 0) return -1;
    if (S_ISDIR(st.st_mode)) {
        if (!eh_dir(dst)) mkdir(dst, 0755);
        DIR *d = opendir(src);
        if (!d) return -1;
        struct dirent *e; int rc = 0;
        while ((e = readdir(d)) != NULL) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char s2[1400], d2[1400];
            snprintf(s2, sizeof(s2), "%s/%s", src, e->d_name);
            snprintf(d2, sizeof(d2), "%s/%s", dst, e->d_name);
            if (copia_arvore(s2, d2) != 0) rc = -1;
        }
        closedir(d);
        return rc;
    }
    FILE *f = fopen(src, "rb");
    if (!f) return -1;
    FILE *g = fopen(dst, "wb");
    if (!g) { fclose(f); return -1; }
    char buf[8192]; size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0) {
        if (fwrite(buf, 1, n, g) != n) { fclose(f); fclose(g); return -1; }
    }
    fclose(f); fclose(g);
    return 0;
}
/* apaga uma arvore (pacote de pasta), sem seguir link simbolico de pasta */
static int apaga_arvore(const char *caminho)
{
    struct stat st;
    if (lstat(caminho, &st) != 0) return -1;
    if (S_ISDIR(st.st_mode)) {
        DIR *d = opendir(caminho);
        if (!d) return -1;
        struct dirent *e; int rc = 0;
        while ((e = readdir(d)) != NULL) {
            if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
            char sub[1400];
            int n = snprintf(sub, sizeof(sub), "%s/%s", caminho, e->d_name);
            if (n < 0 || (size_t)n >= sizeof(sub) || apaga_arvore(sub) != 0) rc = -1;
        }
        closedir(d);
        if (rmdir(caminho) != 0) rc = -1;
        return rc;
    }
    return unlink(caminho) == 0 ? 0 : -1;
}

/* nome base sem diretório e sem a extensão da linguagem */
static void derive_name(const char *target, char *out, size_t cap)
{
    /* `pasta/` também vira `pasta`: sem isto o separador final dava nome vazio
     * no `jpkg install Menu/ -asLib`. */
    size_t n = strlen(target);
    while (n > 1 && ps_eh_sep(target[n - 1])) n--;
    const char *base = target;
    for (size_t i = 0; i < n; i++)
        if (ps_eh_sep(target[i])) base = target + i + 1;
    size_t bl = (size_t)(target + n - base);
    if (bl >= cap) bl = cap - 1;
    memcpy(out, base, bl);
    out[bl] = '\0';
    ps_tira_ext(out);
}

/* Descreve uma entrada de commands/ ou libs/. Em libs, uma pasta com
 * __init__.pr também é um pacote instalado (pacote de pasta). Devolve 1 e o
 * nome sem extensão em `nome`; 0 se a entrada não é pacote instalado. */
static int nome_instalado(const char *dir, const char *entrada, int lib,
                          char *nome, size_t cap)
{
    if (ps_eh_fonte(entrada)) {
        snprintf(nome, cap, "%s", entrada);
        ps_tira_ext(nome);
        return 1;
    }
    if (!lib || !strcmp(entrada, ".") || !strcmp(entrada, "..")) return 0;
    char cam[1400];
    int n = snprintf(cam, sizeof(cam), "%s/%s", dir, entrada);
    if (n < 0 || (size_t)n >= sizeof(cam) || !eh_pacote_pasta(cam)) return 0;
    snprintf(nome, cap, "%s", entrada);
    return 1;
}

/* arquivo local da linguagem. A extensão velha entra aqui de propósito: o
 * `jpkg install x.ps` trata como arquivo local e o erro sai dizendo o conserto,
 * em vez de ele ir procurar `x.ps` no registry. */
static int termina_em_fonte(const char *s)
{
    return ps_eh_fonte(s) || ps_ext_velha(s) != NULL;
}

/* marcador na 1ª linha com conteúdo: "#!lib" -> 1, "#!cmd" -> 0, senão -1 */
static int peek_marker(const char *texto)
{
    const char *p = texto;
    while (*p) {
        while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
        if (!*p) break;
        const char *fim = p;
        while (*fim && *fim != '\n' && *fim != '\r') fim++;
        size_t n = (size_t)(fim - p);
        while (n && (p[n-1] == ' ' || p[n-1] == '\t')) n--;
        if (n == 5 && !strncmp(p, "#!lib", 5)) return 1;
        if (n == 5 && !strncmp(p, "#!cmd", 5)) return 0;
        return -1;   /* 1ª linha com conteúdo não é marcador */
    }
    return -1;
}

/* ── installed.json (derivado do filesystem, pro jpkg ver) ──────────────── */

static const char *agora_iso(char *buf, size_t cap)
{
    time_t t = time(NULL);
    struct tm g;
    gmtime_r(&t, &g);
    strftime(buf, cap, "%Y-%m-%dT%H:%M:%S+00:00", &g);
    return buf;
}

/* Ordem dos nomes na listagem. O `qsort` troca as linhas inteiras; a troca à
 * mão copiava de uma linha do vetor pra outra com `snprintf`, e o gcc sem
 * otimização acusava sobreposição (-Wrestrict) sem provar que as linhas eram
 * outras. */
static int compara_nome(const void *a, const void *b)
{
    return strcmp((const char *)a, (const char *)b);
}

/* Nomes dos pacotes instalados em `home/sub`, ordenados e sem repetição.
 * Em `libs`, pasta com `__init__.pr` também conta (pacote de pasta). */
static int coleta_instalados(const char *home, const char *sub,
                             char nomes[][256], int max)
{
    char dir[1200];
    snprintf(dir, sizeof(dir), "%s/%s", home, sub);
    int lib = strcmp(sub, "libs") == 0;
    int n = 0;
    DIR *d = opendir(dir);
    if (d) {
        struct dirent *e;
        while ((e = readdir(d)) != NULL && n < max) {
            char nome[256];
            if (nome_instalado(dir, e->d_name, lib, nome, sizeof(nome)))
                snprintf(nomes[n++], sizeof(nomes[0]), "%s", nome);
        }
        closedir(d);
    }
    qsort(nomes, (size_t)n, sizeof(nomes[0]), compara_nome);
    int m = 0;
    for (int i = 0; i < n; i++) {
        if (m > 0 && strcmp(nomes[i], nomes[m - 1]) == 0) continue;
        if (m != i) snprintf(nomes[m], sizeof(nomes[0]), "%s", nomes[i]);
        m++;
    }
    return m;
}

/* escreve um bloco {"nome": {"source": "local", "installed_at": "..."}} */
static void escreve_secao(FILE *f, const char *home, const char *sub)
{
    char nomes[512][256];
    int n = coleta_instalados(home, sub, nomes, 512);
    char ts[64]; agora_iso(ts, sizeof(ts));
    for (int i = 0; i < n; i++)
        fprintf(f, "%s\n    \"%s\": {\"source\": \"local\", \"installed_at\": \"%s\"}",
                i ? "," : "", nomes[i], ts);
    if (n) fprintf(f, "\n  ");
}

static void regen_installed(const char *home)
{
    char caminho[1200];
    snprintf(caminho, sizeof(caminho), "%s/installed.json", home);
    FILE *f = fopen(caminho, "wb");
    if (!f) return;
    fprintf(f, "{\n  \"commands\": {");
    escreve_secao(f, home, "commands");
    fprintf(f, "},\n  \"libs\": {");
    escreve_secao(f, home, "libs");
    fprintf(f, "}\n}\n");
    fclose(f);
}

/* ── PATH: garante ~/.jinga/bin no shell rc (Linux) ─────────────────────── */

static void ensure_bin_no_path(const char *home)
{
    char bindir[1200];
    snprintf(bindir, sizeof(bindir), "%s/bin", home);

    /* já no PATH da sessão? então nada a fazer */
    const char *path = getenv("PATH");
    if (path) {
        const char *p = path;
        size_t bl = strlen(bindir);
        while (p) {
            const char *sep = strchr(p, PKG_PATH_SEP);
            size_t seg = sep ? (size_t)(sep - p) : strlen(p);
            if (seg == bl && !strncmp(p, bindir, bl)) return;
            p = sep ? sep + 1 : NULL;
        }
    }
    if (getenv("JINGA_HOME") || getenv("POOLSCRIPT_HOME")) {
        printf("  (adicione %s ao seu PATH para usar os comandos)\n", bindir);
        return;
    }
#if defined(_WIN32)
    /* Windows: o PATH do USUÁRIO fica no registro; `setx` grava lá (vale pros
     * terminais novos). O PATH da sessão inteira não entra no `setx` — ele
     * truncaria o valor em 1024 caracteres —, só o que o usuário já tinha. */
    {
        char atual[8192] = "";
        HKEY k;
        if (RegOpenKeyExA(HKEY_CURRENT_USER, "Environment", 0, KEY_READ, &k) == ERROR_SUCCESS) {
            DWORD tam = sizeof(atual) - 1, tipo = 0;
            if (RegQueryValueExA(k, "Path", NULL, &tipo, (BYTE *)atual, &tam) != ERROR_SUCCESS) atual[0] = '\0';
            RegCloseKey(k);
        }
        char cmd[9400];
        snprintf(cmd, sizeof(cmd), "setx PATH \"%s%s%s\" >NUL",
                 bindir, atual[0] ? ";" : "", atual);
        if (system(cmd) == 0)
            printf("  %s adicionado ao PATH — abra um novo terminal para usar os comandos\n", bindir);
        else
            printf("  adicione %s ao seu PATH para usar os comandos instalados\n", bindir);
        return;
    }
#endif
    const char *h = getenv(PKG_HOME_VAR);
    if (!h) return;
    char linha[1400];
    snprintf(linha, sizeof(linha),
             "\n# Jinga — comandos instalados via `jpkg install`\nexport PATH=\"%s:$PATH\"\n",
             bindir);
    int add = 0;
    /* No macOS o shell padrão é o zsh: ele lê `.zshrc` (terminal) e
     * `.zprofile` (login), não o `.bashrc`. */
#if defined(__APPLE__)
    const char *rcs[2] = { ".zshrc", ".zprofile" };
#else
    const char *rcs[2] = { ".bashrc", ".profile" };
#endif
    for (int i = 0; i < 2; i++) {
        char rc[1100];
        snprintf(rc, sizeof(rc), "%s/%s", h, rcs[i]);
        size_t tam = 0;
        char *cont = ler_txt(rc, &tam);
        int tem = cont && strstr(cont, bindir);
        free(cont);
        if (tem) { add = 1; continue; }   /* já configurado antes */
        FILE *f = fopen(rc, "ab");
        if (f) { fwrite(linha, 1, strlen(linha), f); fclose(f); add = 1; }
    }
    if (add)
        printf("  %s adicionado ao PATH — abra um novo terminal para usar os comandos\n", bindir);
    else
        printf("  adicione %s ao seu PATH para usar os comandos instalados\n", bindir);
}

static void write_shim(const char *home, const char *name, const char *ps_path)
{
    /* O `snprintf` devolve o que TERIA escrito, não o que escreveu. Passar esse
     * número adiante num caso truncado fazia o `escrever_txt` ler ALÉM do
     * buffer — e o shim gravado apontaria pra um caminho cortado, que é um
     * comando quebrado em silêncio. Os dois são recusados. */
    char shim[1200];
#if defined(_WIN32)
    /* no Windows o atalho é um `.cmd` (o terminal acha `nome` por ele) */
    int ns = snprintf(shim, sizeof(shim), "%s/bin/%s.cmd", home, name);
#else
    int ns = snprintf(shim, sizeof(shim), "%s/bin/%s", home, name);
#endif
    if (ns < 0 || (size_t)ns >= sizeof(shim)) {
        fprintf(stderr, "caminho do comando '%s' longo demais — nao instalei\n", name);
        return;
    }
    /* O atalho chama `jinga`; numa máquina que só tem o nome de antes do
     * rename instalado (`pool`), cai nele — os dois são o mesmo binário. */
    char corpo[1400];
#if defined(_WIN32)
    int n = snprintf(corpo, sizeof(corpo),
                     "@echo off\r\nwhere jinga >NUL 2>&1 && (jinga \"%s\" %%* & exit /b)\r\n"
                     "pool \"%s\" %%*\r\n", ps_path, ps_path);
#else
    int n = snprintf(corpo, sizeof(corpo),
                     "#!/bin/sh\nif command -v jinga >/dev/null 2>&1; then exec jinga \"%s\" \"$@\"; fi\n"
                     "exec pool \"%s\" \"$@\"\n", ps_path, ps_path);
#endif
    if (n < 0 || (size_t)n >= sizeof(corpo)) {
        fprintf(stderr, "caminho '%s' longo demais para o comando '%s' — nao instalei\n",
                ps_path, name);
        return;
    }
    if (escrever_txt(shim, corpo, (size_t)n) == 0) chmod(shim, 0755);
}

/* ── config.json (registry_url) ─────────────────────────────────────────── */

/* extrai o valor de "registry_url" do config.json (parser mínimo) */
static int registry_url(const char *home, char *out, size_t cap)
{
    char caminho[1200];
    snprintf(caminho, sizeof(caminho), "%s/config.json", home);
    char *txt = ler_txt(caminho, NULL);
    if (!txt) return -1;
    char *k = strstr(txt, "\"registry_url\"");
    if (!k) { free(txt); return -1; }
    k = strchr(k + 14, ':');
    if (!k) { free(txt); return -1; }
    k++;
    while (*k == ' ' || *k == '\t') k++;
    if (*k != '"') { free(txt); return -1; }
    k++;
    size_t i = 0;
    while (*k && *k != '"' && i < cap - 1) out[i++] = *k++;
    out[i] = '\0';
    free(txt);
    return i ? 0 : -1;
}

static int registry_set(const char *home, const char *url)
{
    char caminho[1200];
    snprintf(caminho, sizeof(caminho), "%s/config.json", home);
    char corpo[2048];
    int n = snprintf(corpo, sizeof(corpo), "{\n  \"registry_url\": \"%s\"\n}\n", url);
    /* o retorno é o tamanho que TERIA: gravar `n` bytes de um corpo truncado
     * põe pilha dentro do config.json */
    if (n < 0 || (size_t)n >= sizeof(corpo)) {
        fprintf(stderr, "url do registry longa demais — nao gravei\n");
        return -1;
    }
    return escrever_txt(caminho, corpo, (size_t)n);
}

/* ── registry: busca nome -> url [+ sha256] no índice remoto ─────────────── */

static int https_ok(const char *url)
{
    if (!strncmp(url, "https://", 8)) return 1;
    if (!strncmp(url, "http://localhost", 16) || !strncmp(url, "http://127.0.0.1", 16)) return 1;
    return 0;
}

/* acha `"chave"` : valor (string) dentro de um objeto JSON cru. Só string. */
static int json_str_campo(const char *json, const char *chave, char *out, size_t cap)
{
    char alvo[128];
    snprintf(alvo, sizeof(alvo), "\"%s\"", chave);
    const char *k = strstr(json, alvo);
    if (!k) return -1;
    k = strchr(k + strlen(alvo), ':');
    if (!k) return -1;
    k++;
    while (*k == ' ' || *k == '\t' || *k == '\n' || *k == '\r') k++;
    if (*k != '"') return -1;
    k++;
    size_t i = 0;
    while (*k && *k != '"' && i < cap - 1) out[i++] = *k++;
    out[i] = '\0';
    return 0;
}

/* baixa o índice e resolve o nome; devolve 0 e preenche url/sha (sha pode ficar
 * vazio). O índice é `{"nome": "url"}` ou `{"nome": {"url":..,"sha256":..}}`. */
static int registry_lookup(const char *home, const char *nome, char *url, size_t urlcap,
                           char *sha, size_t shacap)
{
    char idx_url[1024];
    if (registry_url(home, idx_url, sizeof(idx_url)) != 0) {
        fprintf(stderr, "Erro: nenhum registry configurado — use `jpkg registry set-url <url>` "
                        "ou instale de um arquivo local (nome" PS_EXT ")\n");
        return -1;
    }
    if (!https_ok(idx_url)) {
        fprintf(stderr, "Erro: o registry precisa ser https (http so em localhost/127.0.0.1): %s\n", idx_url);
        return -1;
    }
    PSHttpResp r;
    if (ps_http_request("GET", idx_url, NULL, NULL, 0, 10, 8 * 1024 * 1024, &r) != 0 || r.status == -1) {
        fprintf(stderr, "Erro: nao consegui buscar o registry em %s: %s\n", idx_url,
                r.status == -1 ? r.erro : "");
        ps_http_resp_solta(&r);
        return -1;
    }
    if (r.status != 200) {
        fprintf(stderr, "Erro: registry respondeu HTTP %ld\n", r.status);
        ps_http_resp_solta(&r);
        return -1;
    }
    /* acha o trecho a partir de `"nome"` e resolve string ou objeto */
    char alvo[300];
    snprintf(alvo, sizeof(alvo), "\"%s\"", nome);
    char *k = r.corpo ? strstr(r.corpo, alvo) : NULL;
    if (!k) {
        fprintf(stderr, "Erro: pacote '%s' nao encontrado no registry\n", nome);
        ps_http_resp_solta(&r);
        return -1;
    }
    char *v = strchr(k + strlen(alvo), ':');
    int rc = -1;
    if (v) {
        v++;
        while (*v == ' ' || *v == '\t' || *v == '\n' || *v == '\r') v++;
        sha[0] = '\0';
        if (*v == '"') {                    /* nome -> "url" */
            v++;
            size_t i = 0;
            while (*v && *v != '"' && i < urlcap - 1) url[i++] = *v++;
            url[i] = '\0';
            rc = i ? 0 : -1;
        } else if (*v == '{') {             /* nome -> {"url":.., "sha256":..} */
            char *fim = strchr(v, '}');
            char obj[2048];
            size_t on = fim ? (size_t)(fim - v + 1) : strlen(v);
            if (on >= sizeof(obj)) on = sizeof(obj) - 1;
            memcpy(obj, v, on); obj[on] = '\0';
            if (json_str_campo(obj, "url", url, urlcap) == 0) rc = 0;
            json_str_campo(obj, "sha256", sha, shacap);
        }
    }
    ps_http_resp_solta(&r);
    (void)shacap;
    return rc;
}

/* baixa a fonte de uma url https e confere o sha256 (se dado) */
static char *baixa_fonte(const char *url, const char *sha_esperado, size_t *tam)
{
    if (!https_ok(url)) {
        fprintf(stderr, "Erro: recusando baixar por http fora de localhost/127.0.0.1: %s (use https)\n", url);
        return NULL;
    }
    PSHttpResp r;
    if (ps_http_request("GET", url, NULL, NULL, 0, 10, 16 * 1024 * 1024, &r) != 0 || r.status == -1) {
        fprintf(stderr, "Erro: nao consegui baixar %s: %s\n", url, r.status == -1 ? r.erro : "");
        ps_http_resp_solta(&r);
        return NULL;
    }
    if (r.status != 200) {
        fprintf(stderr, "Erro: %s respondeu HTTP %ld\n", url, r.status);
        ps_http_resp_solta(&r);
        return NULL;
    }
    if (sha_esperado && sha_esperado[0]) {
        unsigned char dig[PS_SHA256_TAM];
        ps_sha256((const unsigned char *)r.corpo, r.ncorpo, dig);
        char hex[PS_SHA256_TAM * 2 + 1];
        for (int i = 0; i < PS_SHA256_TAM; i++) snprintf(hex + i * 2, 3, "%02x", dig[i]);
        if (strcasecmp(hex, sha_esperado) != 0) {
            fprintf(stderr, "Erro: hash nao confere para %s — esperado %s, veio %s. "
                            "Pacote possivelmente adulterado; abortado.\n", url, sha_esperado, hex);
            ps_http_resp_solta(&r);
            return NULL;
        }
    }
    char *out = malloc(r.ncorpo + 1);
    if (out) { memcpy(out, r.corpo, r.ncorpo); out[r.ncorpo] = '\0'; if (tam) *tam = r.ncorpo; }
    ps_http_resp_solta(&r);
    return out;
}

/* ── install ────────────────────────────────────────────────────────────── */

int ps_pkg_install(const char *target, int modo)
{
    char home[1024];
    if (pkg_dirs(home, sizeof(home)) != 0) return 1;

    char nome[256];
    char *fonte = NULL;
    size_t ntam = 0;

    if (eh_pacote_pasta(target)) {
        /* pacote de pasta: instala a arvore em libs/<nome>/ — o `import Nome`
         * acha libs/Nome/__init.pr e `from Nome.x import y` acha libs/Nome/x.pr. */
        if (modo == PS_PKG_CMD) {
            fprintf(stderr, "Erro: pacote de pasta so instala como lib (use -asLib)\n");
            return 1;
        }
        derive_name(target, nome, sizeof(nome));
        if (!nome[0]) {
            fprintf(stderr, "Erro: nao consegui determinar o nome do pacote de pasta: %s\n", target);
            return 1;
        }
        char dest[1300];
        snprintf(dest, sizeof(dest), "%s/libs/%s", home, nome);
        /* reinstalar a mesma pasta nao pode apagar a origem antes de copiar */
        char *de_real = realpath(target, NULL);
        char *para_real = eh_dir(dest) ? realpath(dest, NULL) : NULL;
        int mesma = de_real && para_real && strcmp(de_real, para_real) == 0;
        free(de_real);
        free(para_real);
        if (mesma) {
            printf("lib '%s' ja esta instalada (pacote de pasta)\n  (%s)\n", nome, dest);
            regen_installed(home);
            return 0;
        }
        /* troca a arvore inteira: copiar por cima deixava modulo velho de uma
         * instalacao anterior que ja nao existe no pacote */
        if (eh_dir(dest)) {
            if (apaga_arvore(dest) != 0) {
                fprintf(stderr, "Erro: nao consegui substituir %s\n", dest);
                return 1;
            }
        } else if (existe(dest) || access(dest, F_OK) == 0) {
            if (unlink(dest) != 0) {
                fprintf(stderr, "Erro: nao consegui substituir %s\n", dest);
                return 1;
            }
        }
        if (copia_arvore(target, dest) != 0) {
            apaga_arvore(dest);
            fprintf(stderr, "Erro: nao consegui copiar %s para %s\n", target, dest);
            return 1;
        }
        printf("lib '%s' instalada (pacote de pasta) — disponivel via `import %s` em qualquer script\n  (%s)\n",
               nome, nome, dest);
        regen_installed(home);
        return 0;
    }
    if (termina_em_fonte(target)) {
        const char *velha = ps_ext_velha(target);
        if (velha) {
            fprintf(stderr, "Erro: `%s` e a extensao antiga; o arquivo da linguagem agora e `%s`.\n"
                            "      Renomeie com: jinga scripts/migra_pr%s <pasta> --aplica\n",
                    velha, PS_EXT, PS_EXT);
            return 1;
        }
        if (!existe(target)) { fprintf(stderr, "Erro: arquivo nao encontrado: %s\n", target); return 1; }
        fonte = ler_txt(target, &ntam);
        if (!fonte) { fprintf(stderr, "Erro: nao consegui ler %s\n", target); return 1; }
        derive_name(target, nome, sizeof(nome));
    } else {
        char url[1024], sha[128];
        if (registry_lookup(home, target, url, sizeof(url), sha, sizeof(sha)) != 0) return 1;
        fonte = baixa_fonte(url, sha, &ntam);
        if (!fonte) return 1;
        snprintf(nome, sizeof(nome), "%s", target);
    }

    int kind;   /* 0 cmd, 1 lib */
    if (modo == PS_PKG_LIB) kind = 1;
    else if (modo == PS_PKG_CMD) kind = 0;
    else { int m = peek_marker(fonte); kind = (m == 1) ? 1 : 0; }   /* auto: padrão cmd */

    char dest[1300];
    snprintf(dest, sizeof(dest), "%s/%s/%s%s", home, kind ? "libs" : "commands", nome, PS_EXT);
    if (escrever_txt(dest, fonte, ntam) != 0) {
        free(fonte);
        fprintf(stderr, "Erro: nao consegui gravar %s\n", dest);
        return 1;
    }
    free(fonte);

    if (kind) {
        printf("lib '%s' instalada — disponivel via `import %s` em qualquer script\n  (%s)\n",
               nome, nome, dest);
    } else {
        write_shim(home, nome, dest);
        printf("comando '%s' instalado (%s)\n", nome, dest);
        ensure_bin_no_path(home);
    }
    regen_installed(home);
    return 0;
}

/* ── uninstall ──────────────────────────────────────────────────────────── */

/* remove comando ou lib; devolve 1 se removeu, 0 se nao havia, -1 se falhou */
static int existe_fonte_em(const char *dir, const char *nome, char *out, size_t cap)
{
    for (int e = 0; e < 3; e++) {
        const char *ext = e == 0 ? PS_EXT : e == 1 ? PS_EXT_JG : PS_EXT_JIN;
        int n = snprintf(out, cap, "%s/%s%s", dir, nome, ext);
        if (n >= 0 && (size_t)n < cap && existe(out)) return 1;
    }
    return 0;
}

static int remove_categoria(const char *home, const char *nome, int lib)
{
    char ps[1300];
    int achou = 0, erro = 0;
    for (int e = 0; e < 3; e++) {
        const char *ext = e == 0 ? PS_EXT : e == 1 ? PS_EXT_JG : PS_EXT_JIN;
        snprintf(ps, sizeof(ps), "%s/%s/%s%s", home, lib ? "libs" : "commands", nome, ext);
        if (existe(ps)) {
            if (unlink(ps) == 0) achou = 1; else erro = 1;
        }
    }
    if (lib) {
        char pasta[1300];
        snprintf(pasta, sizeof(pasta), "%s/libs/%s", home, nome);
        if (eh_pacote_pasta(pasta)) {
            if (apaga_arvore(pasta) == 0) achou = 1; else erro = 1;
        }
    } else {
        char shim[1300];
#if defined(_WIN32)
        snprintf(shim, sizeof(shim), "%s/bin/%s.cmd", home, nome);
#else
        snprintf(shim, sizeof(shim), "%s/bin/%s", home, nome);
#endif
        if (existe(shim) || access(shim, F_OK) == 0) {
            if (unlink(shim) == 0) achou = 1; else erro = 1;
        }
    }
    return erro ? -1 : achou;
}

int ps_pkg_uninstall(const char *nome, int categoria)
{
    char home[1024];
    if (pkg_dirs(home, sizeof(home)) != 0) return 1;

    char pcmd[1300], plib[1300], plibdir[1300];
    char dir_cmd[1300], dir_lib[1300];
    snprintf(dir_cmd, sizeof(dir_cmd), "%s/commands", home);
    snprintf(dir_lib, sizeof(dir_lib), "%s/libs", home);
    int tem_cmd = existe_fonte_em(dir_cmd, nome, pcmd, sizeof(pcmd));
    snprintf(plibdir, sizeof(plibdir), "%s/libs/%s", home, nome);
    int tem_lib = existe_fonte_em(dir_lib, nome, plib, sizeof(plib)) || eh_pacote_pasta(plibdir);

    if (categoria == PS_PKG_LIB) {
        if (!tem_lib) { fprintf(stderr, "Erro: lib '%s' nao esta instalada\n", nome); return 1; }
        if (remove_categoria(home, nome, 1) < 0) {
            fprintf(stderr, "Erro: nao consegui remover a lib '%s'\n", nome);
            regen_installed(home);
            return 1;
        }
        printf("lib '%s' removida\n", nome);
        regen_installed(home);
        return 0;
    }
    /* auto */
    if (!tem_cmd && !tem_lib) {
        fprintf(stderr, "Erro: '%s' nao esta instalado (nem comando, nem lib)\n", nome);
        return 1;
    }
    if (tem_cmd && tem_lib) {
        /* "Erro:" e seguir removendo era mentira num comando destrutivo */
        fprintf(stderr, "Erro: '%s' esta instalado como comando E como lib. "
                        "Desambigue: `-asLib` remove a lib; depois, sem flag, sai o comando.\n", nome);
        return 1;
    }
    if (tem_cmd) {
        if (remove_categoria(home, nome, 0) < 0) {
            fprintf(stderr, "Erro: nao consegui remover o comando '%s'\n", nome);
            regen_installed(home);
            return 1;
        }
        printf("comando '%s' removido\n", nome);
    } else {
        if (remove_categoria(home, nome, 1) < 0) {
            fprintf(stderr, "Erro: nao consegui remover a lib '%s'\n", nome);
            regen_installed(home);
            return 1;
        }
        printf("lib '%s' removida\n", nome);
    }
    regen_installed(home);
    return 0;
}

/* ── list ───────────────────────────────────────────────────────────────── */

static void lista_dir(const char *home, const char *sub, const char *rotulo)
{
    char nomes[512][256];
    int n = coleta_instalados(home, sub, nomes, 512);
    printf("%s:\n", rotulo);
    if (n == 0) printf("  (nenhum)\n");
    else for (int i = 0; i < n; i++) printf("  %s\n", nomes[i]);
}

int ps_pkg_list(void)
{
    char home[1024];
    if (pkg_dirs(home, sizeof(home)) != 0) return 1;
    lista_dir(home, "commands", "Comandos");
    lista_dir(home, "libs", "Libs Jinga");
    return 0;
}

/* ── registry ───────────────────────────────────────────────────────────── */

int ps_pkg_registry(int argc, char **argv)
{
    char home[1024];
    if (pkg_dirs(home, sizeof(home)) != 0) return 1;

    if (argc == 0 || !strcmp(argv[0], "show")) {
        char url[1024];
        if (registry_url(home, url, sizeof(url)) == 0) printf("registry atual: %s\n", url);
        else printf("nenhum registry configurado — use `jpkg registry set-url <url>`\n");
        return 0;
    }
    if (!strcmp(argv[0], "set-url")) {
        if (argc < 2) { fprintf(stderr, "uso: jpkg registry set-url <url>\n"); return 1; }
        if (registry_set(home, argv[1]) != 0) { fprintf(stderr, "Erro: nao consegui gravar config\n"); return 1; }
        printf("registry configurado: %s\n", argv[1]);
        return 0;
    }
    fprintf(stderr, "uso: jpkg registry [show | set-url <url>]\n");
    return 1;
}
