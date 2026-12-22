/*
 * `jinga` — o executável da Jinga.
 *
 * Roda o fonte pela `ps_roda_fonte`; o erro vira texto no stderr e código de
 * saída. Os comandos de RUNTIME (rodar, repl, build, help…) e os de PACOTE
 * (`jpkg install`/`uninstall`/`list`/`registry`, implementados em ps_pkg.c)
 * vivem no MESMO binário: `jinga` roda, `jpkg` gerencia pacotes, e o help e a
 * doc respeitam essa divisão. `pool` e `psl` são os nomes de antes do rename
 * e continuam instalados como atalhos do mesmo binário.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>   /* chmod — o executavel gerado por `-o` nasce +x */
#include <unistd.h>   /* getcwd — encurta o caminho do traceback pro relativo */
#if defined(__linux__)
#include <errno.h>
#include <fcntl.h>
#include <sys/wait.h>   /* --include: roda ldd/tar e espera o filho */
#endif

#include "ps_vm.h"
#include "ps_so.h"      /* o proprio executavel, pro `-o` */
#include "ps_lexer.h"   /* --contexto: o editor pergunta pro lexer, nao pro regex */
#include "ps_parser.h"  /* --ast: e pra ARVORE que ele pergunta, pelo mesmo motivo */
#include "ps_pkg.h"
#include "ps_ext.h"
#include "ps_retornos.h" /* ps_sugere_nome: o "Did you mean" da opção que não existe */

#include "ps_versao.h"
/* A data desta compilação, gerada pelo Makefile. Dois binários da MESMA versão
 * (o instalado e o recém-compilado) respondiam igual ao `--version`, e não
 * havia como saber o que tinha na máquina. O prefixo `Jinga <versao>
 * [PSVM]` não muda: quem lê a saída (o servidor LSP tira a versão dela)
 * continua valendo. */
#include "ps_build.h"

#define SPEC_URL "https://github.com/kleberDevion/poolscript"

static void ajuda(void)
{
    printf(
"Jinga %s — PSVM (VM em C, runtime standalone)\n"
"\n"
"Uso:\n"
"  jinga arquivo.pr           Roda um arquivo\n"
"  jinga -o nome arquivo.pr   Gera um executavel que roda sozinho (sem o fonte\n"
"                             e sem a jinga instalada)\n"
"  jinga -o nome --include:lib.so[:outra.so] arq.pr\n"
"                             Gera o executavel levando as bibliotecas dadas e\n"
"                             as de que ele e elas dependem (glibc e ld-linux\n"
"                             inclusive): roda em outra maquina sem instalar .so\n"
"  jinga -e \"<codigo>\"        Roda codigo inline (uma linha)\n"
"  jinga build                Roda todos os " PS_EXT " da pasta atual\n"
"  jinga --check [arq" PS_EXT "]     So analisa (nao roda); JSON com o erro. Sem\n"
"                             arquivo, le da entrada padrao\n"
"  jinga --check --path <arq> Confere o fonte da entrada padrao COMO SE fosse\n"
"                             esse arquivo (acha os modulos vizinhos)\n"
"  jinga //doc                Mostra a URL da especificacao\n"
"  jinga --contexto L:C [arq] O que o cursor toca (pro editor); sem arquivo, stdin\n"
"  jinga --tokens [arq]       Tokens do lexer em JSON (pro realce); sem arquivo, stdin\n"
"  jinga --ast [arq]          A arvore do parser em JSON (pro editor); sem arquivo, stdin\n"
"  jinga --bytecode [arq]     O bytecode que o compilador gera, uma instrucao por linha\n"
"  jinga --sem-jit ...        Roda so no interpretador, sem gerar codigo de maquina\n"
"  jinga --utf16 ...          Com --tokens/--ast/--contexto/--check: colunas em UTF-16\n"
"  jinga --version / -V       Mostra a versao\n"
"  jinga --help / -h          Mostra esta ajuda\n"
"\n"
"Nas opcoes de leitura (--tokens/--ast/--contexto/--check/--bytecode) o arquivo\n"
"vem DEPOIS da opcao. Depois do nome do programa, tudo e argumento DELE (sys.argv):\n"
"`jinga tipos.pr --bytecode` entrega --bytecode ao programa, nao ao jinga.\n"
"\n"
"Pacotes (lib e comando " PS_EXT "):\n"
"  jpkg install <arq" PS_EXT ">          Instala (o arquivo decide via #!lib / #!cmd)\n"
"  jpkg install <arq" PS_EXT "> -asLib   Forca lib importavel (import nome)\n"
"  jpkg install <nome>            Busca <nome> no registry configurado\n"
"  jpkg uninstall <nome>          Remove (acha sozinho: comando ou lib)\n"
"  jpkg uninstall <nome> -asLib   Forca a categoria lib\n"
"  jpkg list                      Lista comandos e libs instalados\n"
"  jpkg registry set-url <url>    Configura o indice de pacotes\n"
"  jpkg registry show             Mostra o registry configurado\n"
"\n"
"`pool` e `psl` sao os nomes antigos dos mesmos comandos e continuam valendo.\n"
"\n"
"Libs internas: %s\n"
"\n"
"Docs: " SPEC_URL "\n", PS_VERSAO, ps_modulos_publicos());
}

/* Lê o arquivo inteiro. Devolve NULL e reclama no stderr se não der.
 *
 * Todo arquivo que chega pela linha de comando passa aqui — o que se roda, o
 * `--check`, o `-o` e o `--debug` (que reescreve o argv e cai no caminho de
 * rodar). Por isso a recusa da extensão velha mora aqui, uma vez só: o nome
 * ainda existe no disco, então abrir e falhar lá dentro com "token inesperado"
 * ou "não achei o módulo" seria pior que dizer o conserto. Qualquer outra
 * extensão continua rodando como sempre — a recusa é só pras três de antes. */
/* O motivo da última leitura que falhou (o arquivo que não abre, a extensão
 * antiga, o erro de leitura, a entrada padrão ilegível, a memória): os
 * comandos de editor o põem no JSON deles, cada um no seu formato. Saía
 * "sem memoria" no `--contexto` e `[]` no `--tokens` pra arquivo que não
 * existe, e o `--check` da entrada padrão ilegível aprovava o fonte vazio. */
static char g_falha_leitura[512];

static char *le_arquivo(const char *caminho, size_t *tam)
{
    const char *velha = ps_ext_velha(caminho);
    if (velha) {
        /* o migrador DESTA instalação, pelo caminho que abre: o
         * `scripts/migra_pr.pr` de antes só existia no repositório */
        char migra[4096];
        fprintf(stderr,
            "jinga: '%s' usa a extensao %s, que a linguagem nao usa mais.\n"
            "      Hoje o arquivo da linguagem e " PS_EXT ".\n", caminho, velha);
        if (ps_caminho_do_migrador(migra, sizeof(migra)))
            fprintf(stderr,
                "      Pra converter uma pasta inteira (arquivos, referencias e libs):\n"
                "          jinga %s <pasta> --aplica --libs\n", migra);
        else
            fprintf(stderr, "      Renomeie o arquivo pra " PS_EXT ".\n");
        snprintf(g_falha_leitura, sizeof(g_falha_leitura),
                 "'%s' usa a extensao %s, que a linguagem nao usa mais: hoje o arquivo e " PS_EXT,
                 caminho, velha);
        return NULL;
    }
    FILE *f = fopen(caminho, "rb");
    if (!f) {
        fprintf(stderr, "jinga: nao consegui abrir '%s'\n", caminho);
        snprintf(g_falha_leitura, sizeof(g_falha_leitura), "nao consegui abrir '%s'", caminho);
        return NULL;
    }
    /* Lê em laço, sem `fseek`. O tamanho de antes vinha de `fseek`+`ftell`, que
     * só funciona em arquivo comum: `jinga /dev/stdin` e qualquer redirecionamento
     * de pipe caíam no `return NULL` e o binário saía 66 SEM dizer nada. */
    size_t cap = 65536, n = 0;
    char *buf = malloc(cap);
    if (!buf) { fclose(f); fprintf(stderr, "jinga: sem memoria\n"); snprintf(g_falha_leitura, sizeof(g_falha_leitura), "sem memoria"); return NULL; }
    for (;;) {
        size_t r = fread(buf + n, 1, cap - n - 1, f);
        n += r;
        if (r == 0) break;
        if (n + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(buf, cap);
            if (!nb) { free(buf); fclose(f); fprintf(stderr, "jinga: sem memoria\n"); snprintf(g_falha_leitura, sizeof(g_falha_leitura), "sem memoria"); return NULL; }
            buf = nb;
        }
    }
    int falhou = ferror(f);
    fclose(f);
    if (falhou) {
        free(buf);
        fprintf(stderr, "jinga: erro lendo '%s'\n", caminho);
        snprintf(g_falha_leitura, sizeof(g_falha_leitura), "erro lendo '%s'", caminho);
        return NULL;
    }
    buf[n] = '\0';
    *tam = n;
    return buf;
}

/* Imprime a localização + o trecho do fonte, como o interpretador:
 *     -> arquivo, linha N
 *     | <a linha de código>
 *     | ^
 * Só quando há linha e o arquivo abre (origem "<-e>"/stdin não tem trecho). */
/* Encurta o caminho pra exibição: relativo-ao-cwd se estiver sob ele, senão
 * só o basename — espelha o `_clean_filename` do interpretador (a autoridade),
 * pra que os dois motores mostrem o MESMO nome no traceback. O caminho cheio
 * ainda é usado pra abrir o arquivo e ler o trecho. */
/* A pasta de onde o comando foi rodado, guardada na partida: o caminho
 * relativo do programa vale a partir dela, e não da pasta de depois de um
 * `os.chdir` — o quadro reabria o nome na pasta nova e mostrava a linha de
 * OUTRO arquivo de mesmo nome. Vazia = não deu pra ler (vale a de agora). */
static char g_cwd_partida[4096];

static const char *limpa_arquivo(const char *fn, char *buf, size_t cap)
{
    if (!fn || !fn[0] || fn[0] == '<') return (fn && fn[0]) ? fn : "<script>";
    char cwd[4096];
    if (g_cwd_partida[0]) snprintf(cwd, sizeof(cwd), "%s", g_cwd_partida);
    if (g_cwd_partida[0] || getcwd(cwd, sizeof(cwd))) {
        size_t lc = strlen(cwd);
        /* o prefixo é a pasta corrente com QUALQUER separador: no Windows o
         * getcwd dá `\` e o caminho resolvido do script dá `/` */
        size_t k = 0;
        while (k < lc && (fn[k] == cwd[k] || (ps_eh_sep(fn[k]) && ps_eh_sep(cwd[k])))) k++;
        if (k == lc && ps_eh_sep(fn[lc])) {                  /* sob o cwd => relativo */
            snprintf(buf, cap, "%s", fn + lc + 1);
            return buf;
        }
    }
    const char *b = ps_ultimo_sep(fn);          /* fora do cwd => basename */
    return b ? b + 1 : fn;
}

/* Um quadro: "  em <arq>, linha N" + a linha do fonte + o cursor `^^^`. Igual
 * ao `_fmt_frame` do interpretador. `col<=0` => cursor na 1ª não-branco.
 * `nome` (opcional): o cursor vai em cima dessa palavra inteira, procurada a
 * partir de `col` — o quadro de uma declaração (`private funct f() {`) aponta
 * o NOME, não a palavra-chave onde o nó começa. */
static int eh_letra_nome(char ch)
{
    return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')
        || ch == '_' || (unsigned char)ch >= 0x80;
}

static void mostra_linha(const char *buf, size_t l, int col, const char *nome)
{
    while (l > 0 && (buf[l-1] == '\n' || buf[l-1] == '\r')) l--;
    size_t sp;
    if (col > 0) sp = (size_t)(col - 1);
    else { sp = 0; while (sp < l && (buf[sp] == ' ' || buf[sp] == '\t')) sp++; }
    if (nome && nome[0]) {
        size_t ln = strlen(nome);
        for (size_t i = sp < l ? sp : 0; i + ln <= l; i++) {
            if (memcmp(buf + i, nome, ln) != 0) continue;
            if (i > 0 && eh_letra_nome(buf[i - 1])) continue;
            if (i + ln < l && eh_letra_nome(buf[i + ln])) continue;
            sp = i;
            break;
        }
    }
    /* o cursor nunca passa do fim do que foi mostrado: a linha é cortada
     * (4096 bytes) e a coluna pode estar muito além — uma chamada com 70 mil
     * argumentos punha o cursor na coluna 478 mil, e o quadro eram 478 KB de
     * espaço antes do `^^^` */
    if (sp > l) sp = l;
    fprintf(stderr, "  | %.*s\n  | %*s^^^\n", (int)l, buf, (int)sp, "");
}

static void mostra_trecho(const char *origem, int linha, int col, const char *nome);

static void imprime_quadro_nome(const char *origem, int linha, int col, const char *nome)
{
    char nome_buf[PS_CAMINHO_MAX];
    fprintf(stderr, "  em %s, linha %d\n", limpa_arquivo(origem, nome_buf, sizeof(nome_buf)), linha);
    mostra_trecho(origem, linha, col, nome);
}

static void imprime_quadro(const char *origem, int linha, int col)
{
    imprime_quadro_nome(origem, linha, col, NULL);
}

/* A nota depois do traceback: `m.x` negado por `private` diz onde `x` foi
 * declarado, com a linha do fonte e o cursor no nome. */
static void imprime_nota_privado(const char *nome, const char *origem, int linha, int col)
{
    char nome_buf[PS_CAMINHO_MAX];
    fprintf(stderr, "  '%s' e private: declarada em %s, linha %d\n",
            nome, limpa_arquivo(origem, nome_buf, sizeof(nome_buf)), linha);
    mostra_trecho(origem, linha, col, nome);
}

/* A linha `linha` do arquivo `origem` (do fonte embutido ou do disco), com o
 * cursor. Nada quando não há linha ou o arquivo não abre. */
static void mostra_trecho(const char *origem, int linha, int col, const char *nome)
{
    if (linha <= 0 || !origem || origem[0] == '<') return;
    /* Executavel gerado: a linha vem do fonte EMBUTIDO. Abrir `origem` no
     * disco lia a linha N do proprio ELF (quando `origem` era o binario) ou
     * nada (o `.pr` nao esta na maquina de quem roda). */
    size_t tam = 0;
    const char *emb = ps_emb_busca(origem, &tam);
    if (emb) {
        const char *p = emb, *fim = emb + tam;
        int atual = 1;
        while (atual < linha) {
            const char *nl = memchr(p, '\n', (size_t)(fim - p));
            if (!nl) return;                    /* o fonte acaba antes da linha */
            p = nl + 1; atual++;
        }
        if (p > fim) return;
        const char *nl = memchr(p, '\n', (size_t)(fim - p));
        mostra_linha(p, nl ? (size_t)(nl - p) : (size_t)(fim - p), col, nome);
        return;
    }
    char cheio[8192];
    const char *abrir = origem;
    if (!ps_caminho_absoluto(origem) && g_cwd_partida[0]) {
        snprintf(cheio, sizeof(cheio), "%s/%s", g_cwd_partida, origem);
        abrir = cheio;
    }
    FILE *f = fopen(abrir, "rb");
    if (!f) return;
    /* A linha conta pelo `\n`, não pelo pedaço lido: a linha de 5000 bytes
     * vinha em dois pedaços de 4096, contados como duas linhas, e o quadro
     * de baixo mostrava o fim dela. A linha mostrada é cortada no pedaço. */
    char buf[4096];
    int atual = 1;
    while (fgets(buf, sizeof(buf), f)) {
        size_t n = strlen(buf);
        if (atual == linha) { mostra_linha(buf, n, col, nome); break; }
        if (n > 0 && buf[n - 1] == '\n') atual++;
    }
    fclose(f);
}

/* Erro do usuário sai EXATAMENTE como o interpretador (a autoridade): a
 * mensagem primeiro, depois o traceback do mais interno ao mais externo, e o
 * quadro do erro por último. O header só aparece quando há chamadores. */
static int reporta(PSErroExec *e, const char *origem)
{
    switch (e->tipo) {
        case PS_ERRO_TIPO: {
            /* A tipagem estática acha TODOS os erros do arquivo antes de
             * rodar, e todos saem: consertar um e descobrir o próximo só na
             * rodada seguinte é o que a conferência antes de rodar existe pra
             * evitar. */
            int n = e->ntipos > 0 ? e->ntipos : 0;
            for (int i = 0; i < n; i++) {
                if (i) fputc('\n', stderr);
                fprintf(stderr, "%s: %s\n", e->tipos[i].classe, e->tipos[i].msg);
                imprime_quadro(origem, e->tipos[i].linha, e->tipos[i].col);
                /* modulo importado que nao compila: o quadro de DENTRO dele,
                 * depois do quadro do import (como o traceback: o mais fundo
                 * por ultimo) */
                if (e->tipos[i].arquivo[0])
                    imprime_quadro_nome(e->tipos[i].arquivo, e->tipos[i].linha_arq, e->tipos[i].col_arq,
                                        e->tipos[i].nome_arq[0] ? e->tipos[i].nome_arq : NULL);
            }
            if (n == 0) {
                fprintf(stderr, "%s: %s\n", e->tipo_nome[0] ? e->tipo_nome : "AttributedValueError", e->msg);
                imprime_quadro(origem, e->linha, e->col);
            }
            if (n > 1)
                fprintf(stderr, "\n%d erros de tipo — o programa nao rodou.\n", n);
            free(e->tipos);
            e->tipos = NULL;
            e->ntipos = 0;
            return 2;
        }
        case PS_ERRO_SINTAXE:
            fprintf(stderr, "SyntaxError: %s\n", e->msg);
            imprime_quadro(origem, e->linha, e->col);
            return 2;
        case PS_ERRO_TAREFA:
            /* o traceback da tarefa já saiu no fim do programa; só o código */
            return 1;
        case PS_ERRO_SAIDA:
            /* `sys.exit(n)`: os finally já rodaram; nada a dizer */
            return e->codigo_saida;
        case PS_ERRO_NAO_SUPORTADO:
            fprintf(stderr, "NotImplementedError: %s\n", e->msg);
            imprime_quadro(origem, e->linha, e->col);
            return 3;
        case PS_ERRO_MEMORIA:
            fprintf(stderr, "MemoryError: %s\n", e->msg);
            return 4;
        default:
            fprintf(stderr, "%s: %s\n",
                    e->tipo_nome[0] ? e->tipo_nome : "RuntimeError", e->msg);
            if (e->ntb > 0) {
                if (e->ntb > 1)
                    fprintf(stderr, "\nTraceback (arquivo mais recente por último):\n");
                for (int i = 0; i < e->ntb; i++) {
                    const char *arq = e->tb[i].arquivo[0] ? e->tb[i].arquivo : origem;
                    imprime_quadro(arq, e->tb[i].linha, e->tb[i].col);
                }
            } else if (e->linha > 0) {
                imprime_quadro(origem, e->linha, e->col);
            }
            /* acesso a nome `private` de módulo: onde ele foi declarado */
            if (e->nota_arquivo[0] && e->nota_linha > 0)
                imprime_nota_privado(e->nota_nome, e->nota_arquivo, e->nota_linha, e->nota_col);
            return 1;
    }
}

/* ── `-o`: gerar um executavel que roda sozinho ──────────────────────────────
 *
 * `jinga -o programa programa.pr` produz um binario que NAO precisa do fonte
 * nem da `jinga` instalada: e uma copia deste mesmo binario com o programa
 * grudado no fim, mais um rodape que diz onde ele comeca. O `-o` DEPOIS do
 * arquivo vai pro programa, como no Python (`sys.argv`).
 *
 * Rodape (os ultimos RODAPE_TAM bytes do arquivo):
 *
 *     [ ...binario da jinga... ][ fonte ][ tamanho do fonte, 16 digitos ][ MAGIA ]
 *
 * Na partida, o binario le o proprio arquivo, ve a magia no fim e, se estiver
 * la, roda o fonte embutido em vez de olhar os argumentos. Assim o mesmo
 * executavel serve de compilador e de programa compilado, sem toolchain
 * nenhuma no meio — nao ha compilador de C na maquina de quem so quer rodar.
 *
 * Compilar a partir de um binario JA compilado corta o payload velho antes de
 * grudar o novo: senao cada geracao carregaria o programa da anterior. */
/* v1 grudava UM fonte. O executavel entao procurava `import banco` no disco
 * da maquina de quem roda — e nao achava ("No module named 'banco'"). v2 leva
 * o principal E todo `.pr` que ele alcanca por import (transitivo, lib
 * instalada inclusive), resolvidos na compilacao exatamente como o import
 * resolve rodando; o import do executavel le desta tabela antes do disco
 * (ps_emb_* no ps_vm.h). Um v1 gerado antes continua rodando como rodava.
 *
 * Payload v2 (antes do rodape):
 *     [16 digitos: n entradas]
 *     entrada: [16 digitos][textual][16 digitos][real][16 digitos][fonte]
 *     entrada 0 = cabecalho: textual = caminho do principal, real = realpath
 *                 dele, fonte = pasta de libs da maquina que compilou
 *     entrada 1 = o principal; 2.. = os modulos */
#define PS_MAGIA_EMB   "PSPOOLEXE1"
#define PS_MAGIA_EMB2  "PSPOOLEXE2"
#define PS_MAGIA_TAM   10
#define PS_DIG_TAM     16
#define PS_RODAPE_TAM  (PS_DIG_TAM + PS_MAGIA_TAM)

/* Caminho do executavel em execucao (a camada de sistema sabe como cada
 * sistema responde: /proc no Linux, _NSGetExecutablePath no macOS). */
static int ps_meu_caminho(char *out, size_t cap)
{
    return ps_meu_executavel(out, cap);
}

/* O payload embutido neste binario, ou NULL. `base` recebe o tamanho do
 * binario SEM o payload (e o que se copia ao compilar de novo); `versao`, 1
 * (um fonte so) ou 2 (principal + modulos). */
static char *ps_payload(const char *caminho, size_t *tam_out, long *base, int *versao)
{
    FILE *f = fopen(caminho, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long fim = ftell(f);
    if (base) *base = fim;
    if (fim < PS_RODAPE_TAM) { fclose(f); return NULL; }

    char rodape[PS_RODAPE_TAM + 1];
    if (fseek(f, fim - PS_RODAPE_TAM, SEEK_SET) != 0
            || fread(rodape, 1, PS_RODAPE_TAM, f) != PS_RODAPE_TAM) { fclose(f); return NULL; }
    rodape[PS_RODAPE_TAM] = '\0';
    int v = 0;
    if (memcmp(rodape + PS_DIG_TAM, PS_MAGIA_EMB, PS_MAGIA_TAM) == 0)       v = 1;
    else if (memcmp(rodape + PS_DIG_TAM, PS_MAGIA_EMB2, PS_MAGIA_TAM) == 0) v = 2;
    if (!v) { fclose(f); return NULL; }
    if (versao) *versao = v;

    char dig[PS_DIG_TAM + 1];
    memcpy(dig, rodape, PS_DIG_TAM); dig[PS_DIG_TAM] = '\0';
    char *fimp = NULL;
    long tam = strtol(dig, &fimp, 10);
    if (!fimp || *fimp != '\0' || tam <= 0 || tam > fim - PS_RODAPE_TAM) { fclose(f); return NULL; }

    long inicio = fim - PS_RODAPE_TAM - tam;
    char *buf = malloc((size_t)tam + 1);
    if (!buf) { fclose(f); return NULL; }
    if (fseek(f, inicio, SEEK_SET) != 0 || fread(buf, 1, (size_t)tam, f) != (size_t)tam) {
        free(buf); fclose(f); return NULL;
    }
    fclose(f);
    buf[tam] = '\0';
    if (tam_out) *tam_out = (size_t)tam;
    if (base) *base = inicio;          /* o binario limpo termina aqui */
    return buf;
}

/* Um campo do payload v2: 16 digitos com o tamanho, e os bytes. */
static int escreve_campo(FILE *out, const char *dado, size_t tam)
{
    char dig[PS_DIG_TAM + 1];
    snprintf(dig, sizeof(dig), "%0*zu", PS_DIG_TAM, tam);
    return fwrite(dig, 1, PS_DIG_TAM, out) == PS_DIG_TAM && fwrite(dado, 1, tam, out) == tam;
}

/* 16 digitos -> tamanho. -1 = nao e numero (payload corrompido). */
static int le16(const char *p, size_t resta, size_t *v)
{
    if (resta < PS_DIG_TAM) return -1;
    char d[PS_DIG_TAM + 1];
    memcpy(d, p, PS_DIG_TAM); d[PS_DIG_TAM] = '\0';
    char *fim = NULL;
    unsigned long long x = strtoull(d, &fim, 10);
    if (!fim || *fim) return -1;
    *v = (size_t)x;
    return 0;
}

/* Le o payload v2: registra cada fonte na tabela de embutidos da VM, ancora a
 * pasta do script e a de libs no que a maquina que compilou tinha, e devolve
 * o fonte do principal (que vive na tabela). -1 = corrompido. */
static int emb_carrega(const char *emb, size_t tam, char *main_textual, size_t cap,
                       const char **fonte_main, size_t *tam_main)
{
    size_t p = 0, n = 0;
    *fonte_main = NULL;
    if (le16(emb, tam, &n) != 0) return -1;
    p += PS_DIG_TAM;
    for (size_t i = 0; i < n; i++) {
        size_t lt = 0, lr = 0, lf = 0;
        if (le16(emb + p, tam - p, &lt) != 0) return -1;
        p += PS_DIG_TAM; if (p + lt > tam) return -1;
        const char *t = emb + p; p += lt;
        if (le16(emb + p, tam - p, &lr) != 0) return -1;
        p += PS_DIG_TAM; if (p + lr > tam) return -1;
        const char *r = emb + p; p += lr;
        if (le16(emb + p, tam - p, &lf) != 0) return -1;
        p += PS_DIG_TAM; if (p + lf > tam) return -1;
        const char *f = emb + p; p += lf;
        char tb[1024], rb[1024];
        snprintf(tb, sizeof(tb), "%.*s", (int)lt, t);
        snprintf(rb, sizeof(rb), "%.*s", (int)lr, r);
        if (i == 0) {                                   /* cabecalho */
            snprintf(main_textual, cap, "%s", tb);
            ps_emb_raiz(tb);
            char lb[600];
            snprintf(lb, sizeof(lb), "%.*s", (int)lf, f);
            ps_emb_libs(lb);
            continue;
        }
        ps_emb_poe(tb, rb, f, lf);
        if (i == 1) *fonte_main = ps_emb_busca(tb, tam_main);
    }
    return *fonte_main ? 0 : -1;
}

/* Os dois caminhos sao o mesmo arquivo? Fora do Windows, pelo par
 * (dispositivo, inode) do `stat`; no Windows o `st_ino` do CRT e sempre 0,
 * entao e pelo caminho absoluto, sem distinguir caixa. Caminho que nao existe
 * nao e igual a nada. */
static int mesmo_caminho(const char *a, const char *b)
{
    if (!a || !b) return 0;
#if defined(PS_SO_WINDOWS)
    char fa[4096], fb[4096];
    if (!_fullpath(fa, a, sizeof(fa)) || !_fullpath(fb, b, sizeof(fb))) return 0;
    struct stat sa;
    return stat(a, &sa) == 0 && _stricmp(fa, fb) == 0;
#else
    struct stat sa, sb;
    return stat(a, &sa) == 0 && stat(b, &sb) == 0 && sa.st_dev == sb.st_dev && sa.st_ino == sb.st_ino;
#endif
}

/* ── `--include:lib.so:outra.so` ─────────────────────────────────────────────
 *
 * Separa a lista de nomes de bibliotecas de um `--include:` (cada nome pode
 * ser um soname que o ldconfig conhece ou um caminho). Devolve 0, ou -1 com a
 * mensagem ja escrita; o que entrou fica em `nomes` e o chamador o libera com
 * `ps_incluir_solta`. */
static int ps_incluir_poe(const char *lista, char ***nomes, int *n, int *cap)
{
    const char *p = lista;
    if (!p[0]) {
        fprintf(stderr, "jinga: --include: sem nenhuma biblioteca (use --include:lib.so[:outra.so])\n");
        return -1;
    }
    for (;;) {
        const char *fim = strchr(p, ':');
        size_t len = fim ? (size_t)(fim - p) : strlen(p);
        if (len == 0) {
            fprintf(stderr, "jinga: --include: nome de biblioteca vazio\n");
            return -1;
        }
        if (*n == *cap) {
            int nc = *cap ? *cap * 2 : 4;
            char **novo = realloc(*nomes, sizeof(char *) * (size_t)nc);
            if (!novo) { fprintf(stderr, "jinga: sem memoria\n"); return -1; }
            *nomes = novo; *cap = nc;
        }
        char *nome = malloc(len + 1);
        if (!nome) { fprintf(stderr, "jinga: sem memoria\n"); return -1; }
        memcpy(nome, p, len);
        nome[len] = '\0';
        (*nomes)[(*n)++] = nome;
        if (!fim) break;
        p = fim + 1;
    }
    return 0;
}

static void ps_incluir_solta(char **nomes, int n)
{
    for (int i = 0; i < n; i++) free(nomes[i]);
    free(nomes);
}

/* Grava em `destino` o proprio `meu` (sem o payload antigo, que termina em
 * `base`) seguido do payload v2 com os fontes/modulos embutidos. */
static int ps_grava_executavel(const char *meu, long base, PSEmbutido *deps,
                               int32_t ndeps, const char *libs, const char *destino)
{
    FILE *in = fopen(meu, "rb");
    if (!in) { fprintf(stderr, "jinga: nao consegui ler %s\n", meu); return 70; }
    FILE *out = fopen(destino, "wb");
    if (!out) {
        fprintf(stderr, "jinga: nao consegui escrever %s\n", destino);
        fclose(in); return 73;
    }
    char buf[65536];
    long resta = base;
    while (resta > 0) {
        size_t quer = (size_t)(resta < (long)sizeof(buf) ? resta : (long)sizeof(buf));
        size_t lidos = fread(buf, 1, quer, in);
        if (lidos == 0) break;
        if (fwrite(buf, 1, lidos, out) != lidos) {
            fprintf(stderr, "jinga: escrita incompleta em %s\n", destino);
            fclose(in); fclose(out); return 73;
        }
        resta -= (long)lidos;
    }
    fclose(in);
    if (resta > 0) {
        /* o laco saia calado num `fread` curto: o executavel nascia pela metade */
        fprintf(stderr, "jinga: leitura incompleta de %s\n", meu);
        fclose(out); return 70;
    }

    /* payload v2: cabecalho + o principal + os modulos (ver o formato acima) */
    size_t total = PS_DIG_TAM
                 + 3 * PS_DIG_TAM + strlen(deps[0].textual) + strlen(deps[0].real) + strlen(libs);
    for (int32_t i = 0; i < ndeps; i++)
        total += 3 * PS_DIG_TAM + strlen(deps[i].textual) + strlen(deps[i].real) + deps[i].tam;
    char dig[PS_DIG_TAM + 1];
    snprintf(dig, sizeof(dig), "%0*zu", PS_DIG_TAM, (size_t)ndeps + 1);
    int ok = fwrite(dig, 1, PS_DIG_TAM, out) == PS_DIG_TAM
          && escreve_campo(out, deps[0].textual, strlen(deps[0].textual))
          && escreve_campo(out, deps[0].real, strlen(deps[0].real))
          && escreve_campo(out, libs, strlen(libs));
    for (int32_t i = 0; ok && i < ndeps; i++)
        ok = escreve_campo(out, deps[i].textual, strlen(deps[i].textual))
          && escreve_campo(out, deps[i].real, strlen(deps[i].real))
          && escreve_campo(out, deps[i].fonte, deps[i].tam);
    char rodape[PS_RODAPE_TAM + 1];
    snprintf(rodape, sizeof(rodape), "%0*zu%s", PS_DIG_TAM, total, PS_MAGIA_EMB2);
    if (!ok || fwrite(rodape, 1, PS_RODAPE_TAM, out) != PS_RODAPE_TAM) {
        fprintf(stderr, "jinga: escrita incompleta em %s\n", destino);
        fclose(out); return 73;
    }
    if (fclose(out) != 0) {
        fprintf(stderr, "jinga: escrita incompleta em %s\n", destino);
        return 73;
    }
    return 0;
}

#if defined(__linux__)
/* Uma biblioteca que vai junto no executavel gerado por `--include:`. */
typedef struct {
    char nome[256];       /* basename, vira lib/<nome> no pacote */
    char caminho[4096];   /* de onde ela e copiada na compilacao */
} PSLibEmb;

typedef struct {
    PSLibEmb *itens;
    int n, cap;
} PSLibLista;

static void ps_libs_solta(PSLibLista *L)
{
    free(L->itens);
    L->itens = NULL;
    L->n = L->cap = 0;
}

static int ps_libs_add(PSLibLista *L, const char *caminho)
{
    const char *barra = strrchr(caminho, '/');
    const char *nome = barra ? barra + 1 : caminho;
    if (!nome[0] || strstr(nome, "linux-vdso") || strcmp(nome, "linux-gate.so.1") == 0) return 0;
    if (strlen(nome) >= sizeof(L->itens[0].nome) || strlen(caminho) >= sizeof(L->itens[0].caminho))
        return -1;
    for (int i = 0; i < L->n; i++)
        if (strcmp(L->itens[i].nome, nome) == 0) return 0;
    if (L->n == L->cap) {
        int nc = L->cap ? L->cap * 2 : 16;
        PSLibEmb *novo = realloc(L->itens, sizeof(PSLibEmb) * (size_t)nc);
        if (!novo) return -1;
        L->itens = novo; L->cap = nc;
    }
    snprintf(L->itens[L->n].nome, sizeof(L->itens[L->n].nome), "%s", nome);
    snprintf(L->itens[L->n].caminho, sizeof(L->itens[L->n].caminho), "%s", caminho);
    L->n++;
    return 0;
}

/* Roda um programa sem shell (o caminho pode ter espaco) e devolve o stdout
 * em `*saida` (malloc). 0 = saiu 0; -1 = erro de execucao/saida != 0. */
static int ps_captura(char *const argv[], char **saida)
{
    *saida = NULL;
    int fd[2];
    if (pipe(fd) != 0) return -1;
    pid_t pid = fork();
    if (pid < 0) { close(fd[0]); close(fd[1]); return -1; }
    if (pid == 0) {
        close(fd[0]);
        dup2(fd[1], STDOUT_FILENO);
        close(fd[1]);
        int dn = open("/dev/null", O_WRONLY);
        if (dn >= 0) { dup2(dn, STDERR_FILENO); close(dn); }
        execvp(argv[0], argv);
        _exit(127);
    }
    close(fd[1]);
    size_t cap = 8192, n = 0;
    char *buf = malloc(cap);
    if (!buf) { close(fd[0]); waitpid(pid, NULL, 0); return -1; }
    for (;;) {
        if (n + 4096 + 1 > cap) {
            size_t nc = cap * 2;
            char *nb = realloc(buf, nc);
            if (!nb) { free(buf); close(fd[0]); waitpid(pid, NULL, 0); return -1; }
            buf = nb; cap = nc;
        }
        ssize_t r = read(fd[0], buf + n, cap - n - 1);
        if (r < 0) { if (errno == EINTR) continue; break; }
        if (r == 0) break;
        n += (size_t)r;
    }
    close(fd[0]);
    int st = 0;
    while (waitpid(pid, &st, 0) < 0) if (errno != EINTR) { free(buf); return -1; }
    buf[n] = '\0';
    *saida = buf;
    return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : -1;
}

static int ps_exec_espera(char *const argv[])
{
    pid_t pid = fork();
    if (pid < 0) return -1;
    if (pid == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    int st = 0;
    while (waitpid(pid, &st, 0) < 0) if (errno != EINTR) return -1;
    return (WIFEXITED(st) && WEXITSTATUS(st) == 0) ? 0 : -1;
}

static int ps_eh_elf64(const char *p)
{
    unsigned char m[5];
    FILE *f = fopen(p, "rb");
    if (!f) return 0;
    size_t r = fread(m, 1, 5, f);
    fclose(f);
    return r == 5 && m[0] == 0x7f && m[1] == 'E' && m[2] == 'L' && m[3] == 'F' && m[4] == 2;
}

/* `ldconfig -p`: o cache de bibliotecas do sistema, sem precisar de
 * /sbin/ldconfig no PATH (no Debian ele mora em /usr/sbin). */
static int ps_ldcache_texto(char **out)
{
    static const char *const CMDS[][2] = {
        { "ldconfig", "-p" }, { "/sbin/ldconfig", "-p" }, { "/usr/sbin/ldconfig", "-p" },
    };
    *out = NULL;
    for (size_t i = 0; i < sizeof(CMDS) / sizeof(CMDS[0]); i++) {
        char *argv[3] = { (char *)CMDS[i][0], (char *)CMDS[i][1], NULL };
        if (ps_captura(argv, out) == 0 && *out && (*out)[0]) return 0;
        free(*out); *out = NULL;
    }
    return -1;
}

/* Uma linha do `ldconfig -p`: "libfoo.so.1 (libc6,x86-64) => /caminho". */
static int ps_ldcache_linha(char *linha, char *nome, size_t ncap, char *caminho, size_t ccap)
{
    char *p = linha;
    while (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r') p++;
    char *sp = p;
    while (*sp && *sp != ' ' && *sp != '\t' && *sp != '\n' && *sp != '\r') sp++;
    if (sp == p) return -1;
    char *seta = strstr(sp, "=>");
    if (!seta) return -1;
    char *c = seta + 2;
    while (*c == ' ' || *c == '\t') c++;
    char *fim = c;
    while (*fim && *fim != '\n' && *fim != '\r') fim++;
    while (fim > c && (fim[-1] == ' ' || fim[-1] == '\t')) fim--;
    *fim = '\0';
    if ((size_t)(sp - p) >= ncap || strlen(c) >= ccap) return -1;
    memcpy(nome, p, (size_t)(sp - p)); nome[sp - p] = '\0';
    memcpy(caminho, c, strlen(c) + 1);
    return 0;
}

static int ps_ldcache_acha(const char *texto, const char *nome, char *caminho, size_t cap)
{
    char *copia = strdup(texto ? texto : "");
    if (!copia) return -1;
    int achou = -1;
    char *save = NULL;
    for (char *linha = strtok_r(copia, "\n", &save); linha; linha = strtok_r(NULL, "\n", &save)) {
        char n[256], c[4096];
        if (ps_ldcache_linha(linha, n, sizeof(n), c, sizeof(c)) != 0) continue;
        if (strcmp(n, nome) != 0) continue;
        if (!ps_eh_elf64(c)) continue;
        if (strlen(c) >= cap) continue;
        snprintf(caminho, cap, "%s", c);
        achou = 0;
        break;
    }
    free(copia);
    return achou;
}

/* Roda `ldd caminho` e junta cada dependencia na lista; a linha do loader
 * (ex.: /lib64/ld-linux-x86-64.so.2) vai pra `loader` quando pedida. */
static int ps_libs_ldd(PSLibLista *L, const char *caminho, char *loader, size_t lcap)
{
    char *argv[3] = { (char *)"ldd", (char *)caminho, NULL };
    char *out = NULL;
    if (ps_captura(argv, &out) != 0 || !out) { free(out); return -1; }
    int rc = 0;
    char *save = NULL;
    for (char *linha = strtok_r(out, "\n", &save); linha; linha = strtok_r(NULL, "\n", &save)) {
        char *p = linha;
        while (*p == ' ' || *p == '\t') p++;
        char *seta = strstr(p, "=>");
        if (seta) {
            char *dep = seta + 2;
            while (*dep == ' ' || *dep == '\t') dep++;
            if (strncmp(dep, "not found", 9) == 0) { rc = -1; break; }
            char *fim = dep;
            while (*fim && *fim != ' ' && *fim != '\t') fim++;
            *fim = '\0';
            if (dep[0] == '/' && ps_libs_add(L, dep) != 0) { rc = -1; break; }
        } else if (p[0] == '/' && loader && loader[0] == '\0' && strstr(p, "ld-linux")) {
            char *fim = p;
            while (*fim && *fim != ' ' && *fim != '\t') fim++;
            *fim = '\0';
            if (strlen(p) < lcap) snprintf(loader, lcap, "%s", p);
        }
    }
    free(out);
    return rc;
}

static int ps_lib_por_nome(const char *ldcache, const char *nome, PSLibLista *L)
{
    char caminho[4096];
    if (ps_ldcache_acha(ldcache, nome, caminho, sizeof(caminho)) != 0) return 0;
    if (ps_libs_add(L, caminho) != 0) return -1;
    return ps_libs_ldd(L, caminho, NULL, 0);
}

static int ps_ldcache_nss(const char *texto, PSLibLista *L)
{
    char *copia = strdup(texto ? texto : "");
    if (!copia) return -1;
    int rc = 0;
    char *save = NULL;
    for (char *linha = strtok_r(copia, "\n", &save); linha; linha = strtok_r(NULL, "\n", &save)) {
        char n[256], c[4096];
        if (ps_ldcache_linha(linha, n, sizeof(n), c, sizeof(c)) != 0) continue;
        if (strncmp(n, "libnss_", 7) != 0 || !ps_eh_elf64(c)) continue;
        if (ps_libs_add(L, c) != 0) { rc = -1; break; }
        if (ps_libs_ldd(L, c, NULL, 0) != 0) continue;   /* modulo de terceiro sem deps achaveis */
    }
    free(copia);
    return rc;
}

static int ps_copia_arquivo(const char *origem, const char *destino, int exec)
{
    FILE *in = fopen(origem, "rb");
    if (!in) return -1;
    FILE *out = fopen(destino, "wb");
    if (!out) { fclose(in); return -1; }
    char buf[65536];
    int ok = 1;
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), in)) > 0)
        if (fwrite(buf, 1, n, out) != n) { ok = 0; break; }
    if (ferror(in)) ok = 0;
    if (fclose(out) != 0) ok = 0;
    fclose(in);
    if (!ok) { remove(destino); return -1; }
    if (chmod(destino, exec ? 0755 : 0644) != 0) return -1;
    return 0;
}

static void ps_rm_arvore(const char *caminho)
{
    struct stat st;
    if (lstat(caminho, &st) != 0) return;
    if (S_ISDIR(st.st_mode)) {
        DIR *d = opendir(caminho);
        if (d) {
            struct dirent *e;
            while ((e = readdir(d)) != NULL) {
                if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) continue;
                char filho[8192];
                snprintf(filho, sizeof(filho), "%s/%s", caminho, e->d_name);
                ps_rm_arvore(filho);
            }
            closedir(d);
        }
        rmdir(caminho);
    } else {
        unlink(caminho);
    }
}

static int ps_arquivo_hash(const char *caminho, unsigned long long *hash_out)
{
    FILE *f = fopen(caminho, "rb");
    if (!f) return -1;
    unsigned long long h = 1469598103934665603ULL;
    unsigned char buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof(buf), f)) > 0)
        for (size_t i = 0; i < n; i++) { h ^= buf[i]; h *= 1099511628211ULL; }
    int erro = ferror(f);
    if (fclose(f) != 0) erro = 1;
    if (erro) return -1;
    *hash_out = h;
    return 0;
}

/* O script que abre o executavel gerado por `--include:`. Ele extrai o
 * tar.gz que vem depois do cabecalho para o cache do usuario (nada no
 * sistema) e executa o jinga.bin com o ld-linux e as .so embutidas. */
static char *ps_cabecalho_include(unsigned long long hash, unsigned long long off, const char *loader)
{
    static const char *const FMT =
"#!/bin/sh\n"
"# Jinga — executavel com bibliotecas embutidas (--include).\n"
"# Leva junto o runtime, as bibliotecas pedidas e as de que ele depende\n"
"# (glibc e ld-linux inclusive): roda em outra maquina sem instalar .so.\n"
"# Na primeira execucao extrai para o cache do usuario (nada no sistema).\n"
"HASH=%016llx\n"
"OFF=%010llu\n"
"SELF=$0\n"
"case \"$SELF\" in\n"
"    */*) ;;\n"
"    *) SELF=$(command -v \"$SELF\" 2>/dev/null || printf '%%s' \"$SELF\") ;;\n"
"esac\n"
"SELF=$(readlink -f \"$SELF\" 2>/dev/null || printf '%%s' \"$SELF\")\n"
"prep() {\n"
"    B=$1\n"
"    DIR=$B/$HASH\n"
"    [ -f \"$DIR/.ok\" ] && return 0\n"
"    umask 077\n"
"    mkdir -p \"$B\" 2>/dev/null || return 1\n"
"    TMP=\"$DIR.tmp.$$\"\n"
"    rm -rf \"$TMP\"\n"
"    mkdir \"$TMP\" 2>/dev/null || return 1\n"
"    if tail -c +$OFF -- \"$SELF\" | tar -xzf - -C \"$TMP\" 2>/dev/null; then\n"
"        : > \"$TMP/.ok\"\n"
"        if [ -e \"$DIR\" ] && [ ! -f \"$DIR/.ok\" ]; then rm -rf \"$DIR\"; fi\n"
"        if [ ! -e \"$DIR\" ] && mv \"$TMP\" \"$DIR\" 2>/dev/null; then return 0; fi\n"
"        rm -rf \"$TMP\"\n"
"        [ -f \"$DIR/.ok\" ]\n"
"        return $?\n"
"    fi\n"
"    rm -rf \"$TMP\"\n"
"    return 1\n"
"}\n"
"BASE=${XDG_CACHE_HOME:-${HOME:+$HOME/.cache}}\n"
"if [ -n \"$BASE\" ] && prep \"$BASE/jinga/exe\"; then :\n"
"else prep \"${TMPDIR:-/tmp}/jinga-exe-$(id -u 2>/dev/null || printf x)\" || {\n"
"    echo \"jinga: nao consegui extrair o runtime embutido\" >&2\n"
"    exit 73\n"
"}\n"
"fi\n"
"export JINGA_EXE_NOME=\"$SELF\"\n"
"exec \"$DIR/%s\" --library-path \"$DIR/lib\" \"$DIR/jinga.bin\" \"$@\"\n";
    int need = snprintf(NULL, 0, FMT, hash, off, loader);
    if (need < 0) return NULL;
    char *s = malloc((size_t)need + 1);
    if (!s) return NULL;
    snprintf(s, (size_t)need + 1, FMT, hash, off, loader);
    return s;
}

/* Monta `saida` como script autoextraivel (Linux): cabecalho + tar.gz com
 * jinga.bin (ELF+payload), ld-linux e as .so em lib/ (as pedidas no
 * --include:, as do proprio jinga e as de que todas dependem). `nlibs` =
 * quantas .so foram. */
static int ps_cria_portatil(const char *meu, long base, PSEmbutido *deps, int32_t ndeps,
                            const char *libs, const char *saida,
                            char **incluir, int nincluir, int *nlibs)
{
    int rc = 73;
    *nlibs = 0;
    char *ldcache = NULL;
    PSLibLista L;
    memset(&L, 0, sizeof(L));
    char tdir[4096];
    tdir[0] = '\0';
    char archive[4200];
    archive[0] = '\0';

    const char *tmpbase = getenv("TMPDIR");
    if (!tmpbase || !tmpbase[0]) tmpbase = "/tmp";
    if (snprintf(tdir, sizeof(tdir), "%s/jinga_emb_XXXXXX", tmpbase) >= (int)sizeof(tdir)) {
        fprintf(stderr, "jinga: TMPDIR muito longo\n");
        return 73;
    }
    if (!mkdtemp(tdir)) {
        fprintf(stderr, "jinga: nao consegui criar pasta temporaria em %s\n", tmpbase);
        return 73;
    }
    snprintf(archive, sizeof(archive), "%s.tgz", tdir);
    char libdir[4200], caminho_bin[4200];
    snprintf(libdir, sizeof(libdir), "%s/lib", tdir);
    snprintf(caminho_bin, sizeof(caminho_bin), "%s/jinga.bin", tdir);
    if (mkdir(libdir, 0755) != 0) {
        fprintf(stderr, "jinga: nao consegui criar %s\n", libdir);
        goto fim;
    }
    if (ps_grava_executavel(meu, base, deps, ndeps, libs, caminho_bin) != 0) goto fim;
    if (chmod(caminho_bin, 0755) != 0) goto fim;

    /* As dependencias do proprio jinga (libc, libm, libgmp...) e o ld-linux. */
    char loader[4096] = "";
    if (ps_libs_ldd(&L, meu, loader, sizeof(loader)) != 0) {
        fprintf(stderr, "jinga: nao consegui listar as bibliotecas de %s (ldd)\n", meu);
        goto fim;
    }
    if (!loader[0]) {
        static const char *const CAND[] = {
            "/lib64/ld-linux-x86-64.so.2", "/lib/x86_64-linux-gnu/ld-linux-x86-64.so.2",
            "/lib/ld-linux-x86-64.so.2",
        };
        for (size_t i = 0; i < sizeof(CAND) / sizeof(CAND[0]); i++) {
            if (access(CAND[i], R_OK) == 0) { snprintf(loader, sizeof(loader), "%s", CAND[i]); break; }
        }
    }
    if (!loader[0]) {
        fprintf(stderr, "jinga: nao achei o ld-linux para embutir\n");
        goto fim;
    }
    const char *barra = strrchr(loader, '/');
    const char *lnome = barra ? barra + 1 : loader;
    if (!lnome[0]) { fprintf(stderr, "jinga: caminho de loader invalido: %s\n", loader); goto fim; }
    for (const char *q = lnome; *q; q++)
        if (!((*q >= 'a' && *q <= 'z') || (*q >= 'A' && *q <= 'Z') || (*q >= '0' && *q <= '9')
              || *q == '.' || *q == '-' || *q == '_')) {
            fprintf(stderr, "jinga: nome de loader estranho: %s\n", lnome);
            goto fim;
        }

    if (ps_ldcache_texto(&ldcache) != 0) {
        fprintf(stderr, "jinga: nao consegui rodar ldconfig -p para achar as bibliotecas\n");
        goto fim;
    }

    for (int i = 0; i < nincluir; i++) {
        char caminho[4096];
        if (strchr(incluir[i], '/')) {
            if (strlen(incluir[i]) >= sizeof(caminho) || access(incluir[i], R_OK) != 0
                    || !ps_eh_elf64(incluir[i])) {
                fprintf(stderr, "jinga: biblioteca '%s' nao encontrada ou nao e ELF 64-bit (--include:)\n", incluir[i]);
                goto fim;
            }
            snprintf(caminho, sizeof(caminho), "%s", incluir[i]);
        } else if (ps_ldcache_acha(ldcache, incluir[i], caminho, sizeof(caminho)) != 0) {
            fprintf(stderr, "jinga: biblioteca '%s' nao encontrada (--include:)\n", incluir[i]);
            goto fim;
        }
        if (ps_libs_add(&L, caminho) != 0 || ps_libs_ldd(&L, caminho, NULL, 0) != 0) {
            fprintf(stderr, "jinga: nao consegui ler as dependencias de '%s'\n", caminho);
            goto fim;
        }
    }

    /* O resto do nucleo do glibc (em 2.34+ virou quase tudo libc, mas os
     * nomes antigos ainda sao pedidos por binarios e DSOs) e os modulos NSS
     * desta glibc, para a resolucao de nomes nao depender da glibc do alvo. */
    static const char *const EXTRAS[] = {
        "libpthread.so.0", "libdl.so.2", "librt.so.1", "libresolv.so.2", "libutil.so.1",
        "libnss_files.so.2", "libnss_dns.so.2", "libnss_compat.so.2",
    };
    for (size_t i = 0; i < sizeof(EXTRAS) / sizeof(EXTRAS[0]); i++) {
        if (ps_lib_por_nome(ldcache, EXTRAS[i], &L) != 0) {
            fprintf(stderr, "jinga: nao consegui ler as dependencias de %s\n", EXTRAS[i]);
            goto fim;
        }
    }
    if (ps_ldcache_nss(ldcache, &L) != 0) {
        fprintf(stderr, "jinga: nao consegui listar os modulos NSS\n");
        goto fim;
    }

    char caminho_loader[sizeof(tdir) + 260];
    if (snprintf(caminho_loader, sizeof(caminho_loader), "%s/%s", tdir, lnome) >= (int)sizeof(caminho_loader)
            || ps_copia_arquivo(loader, caminho_loader, 1) != 0) {
        fprintf(stderr, "jinga: nao consegui copiar o loader %s\n", loader);
        goto fim;
    }
    for (int i = 0; i < L.n; i++) {
        char destino[sizeof(libdir) + sizeof(L.itens[0].nome) + 2];
        if (snprintf(destino, sizeof(destino), "%s/%s", libdir, L.itens[i].nome) >= (int)sizeof(destino)
                || ps_copia_arquivo(L.itens[i].caminho, destino, 0) != 0) {
            fprintf(stderr, "jinga: nao consegui copiar a biblioteca %s (%s)\n",
                    L.itens[i].nome, L.itens[i].caminho);
            goto fim;
        }
    }

    char *targv[7] = { (char *)"tar", (char *)"-czf", archive, (char *)"-C", tdir, (char *)".", NULL };
    if (ps_exec_espera(targv) != 0) {
        fprintf(stderr, "jinga: falhou o tar do pacote embutido\n");
        goto fim;
    }
    unsigned long long hash = 0;
    if (ps_arquivo_hash(archive, &hash) != 0) {
        fprintf(stderr, "jinga: nao consegui ler o pacote embutido\n");
        goto fim;
    }
    char *hdr0 = ps_cabecalho_include(hash, 0, lnome);
    if (!hdr0) { fprintf(stderr, "jinga: sem memoria\n"); goto fim; }
    size_t hlen = strlen(hdr0);
    free(hdr0);
    char *hdr = ps_cabecalho_include(hash, (unsigned long long)hlen + 1, lnome);
    if (!hdr || strlen(hdr) != hlen) { free(hdr); fprintf(stderr, "jinga: sem memoria\n"); goto fim; }

    FILE *in = fopen(archive, "rb");
    if (!in) { free(hdr); fprintf(stderr, "jinga: nao consegui abrir o pacote temporario\n"); goto fim; }
    FILE *out = fopen(saida, "wb");
    if (!out) {
        fprintf(stderr, "jinga: nao consegui escrever %s\n", saida);
        fclose(in); free(hdr); goto fim;
    }
    int ok = fwrite(hdr, 1, hlen, out) == hlen;
    char buf[65536];
    size_t n;
    while (ok && (n = fread(buf, 1, sizeof(buf), in)) > 0)
        if (fwrite(buf, 1, n, out) != n) ok = 0;
    if (ferror(in)) ok = 0;
    fclose(in);
    if (fclose(out) != 0) ok = 0;
    free(hdr);
    if (!ok) {
        remove(saida);
        fprintf(stderr, "jinga: escrita incompleta em %s\n", saida);
        goto fim;
    }
    if (chmod(saida, 0755) != 0) {
        fprintf(stderr, "jinga: gerado, mas nao consegui dar permissao de execucao a %s\n", saida);
        goto fim;
    }
    *nlibs = L.n;
    rc = 0;
fim:
    if (tdir[0]) ps_rm_arvore(tdir);
    if (archive[0]) unlink(archive);
    free(ldcache);
    ps_libs_solta(&L);
    return rc;
}
#endif /* __linux__ */

/* `jinga -o saida fonte.pr` (e `--include:lib.so[:outra.so]` junto) */
static int cmd_compila(const char *fonte_arq, const char *saida,
                       char **incluir, int nincluir)
{
    size_t tam = 0;
    char *fonte = le_arquivo(fonte_arq, &tam);
    if (!fonte) return 66;

    /* Nao gera executavel que ja nasce quebrado: o principal e cada modulo
     * que ele alcanca passam pela conferencia inteira (lexer, parser e a
     * tipagem estatica) — o mesmo `--check` — e modulo que nao se acha e erro
     * aqui, nao na maquina de quem roda. */
    PSEmbutido *deps = NULL;
    int32_t ndeps = 0;
    char libs[600], erro_dep[1400];
    if (ps_embute_deps(fonte_arq, &deps, &ndeps, libs, sizeof(libs), erro_dep, sizeof(erro_dep)) != 0) {
        fprintf(stderr, "jinga: %s\n", erro_dep);
        free(fonte);
        return 65;
    }
    for (int32_t i = 0; i < ndeps; i++) {
        PSErroExec ve;
        if (ps_verifica_fonte(deps[i].fonte, deps[i].tam, deps[i].textual, &ve, NULL, NULL) != 0) {
            reporta(&ve, deps[i].textual);
            fprintf(stderr, "jinga: %s nao compila — nada gerado\n", deps[i].textual);
            ps_embutidos_solta(deps, ndeps);
            free(fonte);
            return 65;
        }
    }

    char meu[4096];
    if (ps_meu_caminho(meu, sizeof(meu)) != 0) {
        fprintf(stderr, "jinga: nao consegui achar o proprio executavel\n");
        ps_embutidos_solta(deps, ndeps); free(fonte); return 70;
    }
#if defined(PS_SO_WINDOWS)
    /* no Windows só é programa o que termina em `.exe` */
    char saida_exe[4096];
    size_t ls = strlen(saida);
    if (ls < 4 || _stricmp(saida + ls - 4, ".exe") != 0) {
        snprintf(saida_exe, sizeof(saida_exe), "%s.exe", saida);
        saida = saida_exe;
    }
#endif
    /* A saida nao pode ser o fonte, um modulo que ele embute nem o proprio
     * jinga: `jinga p.pr -o p.pr` trocava o fonte pelo executavel, calado. */
    {
        const char *igual = NULL;
        if (mesmo_caminho(saida, fonte_arq)) igual = fonte_arq;
        if (!igual && mesmo_caminho(saida, meu)) igual = meu;
        for (int32_t i = 0; !igual && i < ndeps; i++)
            if (mesmo_caminho(saida, deps[i].real)) igual = deps[i].real;
        if (igual) {
            fprintf(stderr, "jinga: a saida '%s' e o proprio fonte, um modulo que ele embute ou o jinga: escolha outro nome\n", saida);
            ps_embutidos_solta(deps, ndeps); free(fonte); return 64;
        }
    }
    long base = 0;
    char *velho = ps_payload(meu, NULL, &base, NULL);   /* corta payload anterior */
    free(velho);

    int nlibs = 0;
#if defined(__linux__)
    if (nincluir > 0) {
        int rc = ps_cria_portatil(meu, base, deps, ndeps, libs, saida, incluir, nincluir, &nlibs);
        if (rc != 0) { ps_embutidos_solta(deps, ndeps); free(fonte); return rc; }
    } else
#endif
    {
        if (nincluir > 0) {
            fprintf(stderr, "jinga: --include: so funciona no Linux (embute .so e o ld-linux)\n");
            ps_embutidos_solta(deps, ndeps); free(fonte); return 64;
        }
        int rc = ps_grava_executavel(meu, base, deps, ndeps, libs, saida);
        if (rc != 0) { ps_embutidos_solta(deps, ndeps); free(fonte); return rc; }
        if (chmod(saida, 0755) != 0) {
            fprintf(stderr, "jinga: gerado, mas nao consegui dar permissao de execucao a %s\n", saida);
            ps_embutidos_solta(deps, ndeps); free(fonte); return 73;
        }
    }
    int32_t nmod = ndeps - 1;
    ps_embutidos_solta(deps, ndeps);
    free(fonte);
    if (nincluir > 0) {
        if (nmod > 0)
            printf("gerado: %s (%d modulo%s embutido%s, %d biblioteca%s embutida%s)\n", saida,
                   nmod, nmod == 1 ? "" : "s", nmod == 1 ? "" : "s",
                   nlibs, nlibs == 1 ? "" : "s", nlibs == 1 ? "" : "s");
        else
            printf("gerado: %s (%d biblioteca%s embutida%s)\n", saida,
                   nlibs, nlibs == 1 ? "" : "s", nlibs == 1 ? "" : "s");
    } else if (nmod > 0) {
        printf("gerado: %s (%d modulo%s embutido%s)\n", saida, nmod, nmod == 1 ? "" : "s", nmod == 1 ? "" : "s");
    } else {
        printf("gerado: %s\n", saida);
    }
    return 0;
}

/* `build`: roda todos os arquivos da linguagem da pasta atual, em ordem, e
 * conta OK/erro. */
static int cmd_build(void)
{
    DIR *d = opendir(".");
    if (!d) { fprintf(stderr, "jinga: nao consegui abrir a pasta atual\n"); return 1; }

    /* coleta os arquivos da linguagem e ordena */
    char **nomes = NULL; int n = 0, cap = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (!ps_eh_fonte(ent->d_name)) continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 16;
            /* Por temporária: `x = realloc(x, …)` que falha devolve NULL SEM
             * liberar o bloco antigo — perde-se a única referência a ele, e a
             * linha seguinte escreve em NULL. */
            char **novo = realloc(nomes, sizeof(char *) * (size_t)cap);
            if (!novo) {
                for (int i = 0; i < n; i++) free(nomes[i]);
                free(nomes); closedir(d);
                fprintf(stderr, "sem memoria listando a pasta\n");
                return 1;
            }
            nomes = novo;
        }
        nomes[n++] = strdup(ent->d_name);
    }
    closedir(d);
    if (n == 0) { fprintf(stderr, "nenhum arquivo " PS_EXT " encontrado na pasta atual\n"); free(nomes); return 1; }
    for (int i = 0; i < n; i++)          /* ordenação simples (n pequeno) */
        for (int j = i + 1; j < n; j++)
            if (strcmp(nomes[i], nomes[j]) > 0) { char *t = nomes[i]; nomes[i] = nomes[j]; nomes[j] = t; }

    int rc = 0, ok = 0, falhou = 0;
    for (int i = 0; i < n; i++) {
        printf("=== %s ===\n", nomes[i]);
        fflush(stdout);
        size_t tam = 0;
        char *fonte = le_arquivo(nomes[i], &tam);
        if (!fonte) { falhou++; rc = 1; free(nomes[i]); continue; }
        PSErroExec e;
        int r = ps_roda_fonte(fonte, tam, nomes[i], &e);
        free(fonte);
        /* O código de cada arquivo é o que ele daria rodando sozinho: um
         * `sys.exit(0)` é sucesso, e o `sys.exit` não encerra mais o build (os
         * arquivos de depois não rodavam e o resumo não saía). O build sai
         * com 1 se algum falhou — era o -1 do ps_roda_fonte, 255 no shell. */
        int cod = r != 0 ? reporta(&e, nomes[i]) : 0;
        if (cod != 0) { falhou++; rc = 1; }
        else ok++;
        free(nomes[i]);
    }
    free(nomes);
    printf("\n%d arquivo(s) OK, %d com erro(s).\n", ok, falhou);
    return rc;
}

/* Quantos bytes do caractere em `s[i]` vão pro JSON como estão: o caractere
 * UTF-8 válido inteiro, ou 0 quando ali não começa caractere válido (o byte
 * sai como �). JSON com byte inválido é recusado por quem lê: o editor
 * derrubava a resposta do `--check` de um fonte salvo em Latin-1. */
static int json_utf8(const unsigned char *s, size_t n, size_t i)
{
    uint32_t cp;
    int k = ps_utf8_le_estrito(s, n, i, &cp);
    return k > 0 ? k : 0;
}

/* escreve `s` como string JSON (aspas + escapes) no stdout */
static void json_str(const char *s)
{
    putchar('"');
    size_t n = strlen(s);
    const unsigned char *u = (const unsigned char *)s;
    for (size_t i = 0; i < n; i++) {
        unsigned char c = u[i];
        switch (c) {
            case '"':  fputs("\\\"", stdout); break;
            case '\\': fputs("\\\\", stdout); break;
            case '\n': fputs("\\n", stdout);  break;
            case '\r': fputs("\\r", stdout);  break;
            case '\t': fputs("\\t", stdout);  break;
            default:
                if (c < 0x20) printf("\\u%04x", c);
                else if (c < 0x80) putchar(c);
                else {
                    int k = json_utf8(u, n, i);
                    if (k == 0) { fputs("\\ufffd", stdout); break; }
                    fwrite(u + i, 1, (size_t)k, stdout);
                    i += (size_t)k - 1;
                }
        }
    }
    putchar('"');
}

/* CÓDIGO DE SAÍDA do `--check`: 0 quando compila, 1 quando não.
 *
 * Ele saía 0 SEMPRE, inclusive imprimindo `{"ok":false}`. Isso torna
 * `jinga --check f.pr || exit 1` e `set -e` falso verde — e o `--check` é o que
 * o editor roda a cada tecla, o que a CI roda em arquivo que veio de fora, e o
 * que o `jpkg install` roda em pacote de TERCEIRO.
 *
 * É a convenção de todo conferidor de sintaxe: o código de saída diz se
 * passou. O JSON no stdout não muda — quem lê o JSON continua lendo igual;
 * quem lê o rc passa a poder confiar nele.
 *
 * Erro de LEITURA (arquivo que não abre, sem memória) também sai != 0: não
 * conseguir conferir não é conferir e aprovar. */
#define CHECK_RC_FALHA 1

/* ── `--utf16`: a coluna na conta do editor ──────────────────────────────
 *
 * O motor conta CARACTERE (code point); o protocolo LSP e o JavaScript contam
 * unidades UTF-16, onde todo caractere fora do plano básico vale 2. Pra texto
 * acentuado as duas contagens coincidem; com emoji ou ideograma estendido o
 * cursor do editor caía uma casa à frente a cada um deles. Com `--utf16` o
 * motor entrega a conta do editor, na entrada e na saída; sem a opção, nada
 * muda. */
static int g_utf16 = 0;
static const char *g_fonte = NULL;
static size_t g_fonte_tam = 0;

/* Byte onde a linha começa (1-based). O fim do fonte se a linha não existe. */
static size_t off_da_linha(int linha)
{
    if (!g_fonte) return 0;
    int ln = 1;
    for (size_t k = 0; k < g_fonte_tam; k++) {
        if (ln == linha) return k;
        if (g_fonte[k] == '\n') ln++;
    }
    return g_fonte_tam;
}

/* Quantas unidades UTF-16 o caractere que começa em `b` ocupa: 2 só fora do
 * plano básico (o par substituto), 1 no resto. */
static int u16_do_char(unsigned char b) { return b >= 0xF0 ? 2 : 1; }

/* coluna em CARACTERES -> coluna em unidades UTF-16 */
static int col_para_utf16(int linha, int col)
{
    if (!g_utf16 || col <= 1 || !g_fonte) return col;
    size_t k = off_da_linha(linha);
    int cp = 1, u = 1;
    while (k < g_fonte_tam && g_fonte[k] != '\n' && cp < col) {
        u += u16_do_char((unsigned char)g_fonte[k]);
        k++;
        while (k < g_fonte_tam && ((unsigned char)g_fonte[k] & 0xC0) == 0x80) k++;
        cp++;
    }
    return u;
}

/* coluna em unidades UTF-16 -> coluna em CARACTERES (o que o motor usa) */
static int col_de_utf16(int linha, int col)
{
    if (!g_utf16 || col <= 1 || !g_fonte) return col;
    size_t k = off_da_linha(linha);
    int cp = 1, u = 1;
    while (k < g_fonte_tam && g_fonte[k] != '\n' && u < col) {
        u += u16_do_char((unsigned char)g_fonte[k]);
        k++;
        while (k < g_fonte_tam && ((unsigned char)g_fonte[k] & 0xC0) == 0x80) k++;
        cp++;
    }
    return cp;
}

/* TAMANHO do token (`n`, em caracteres) -> o mesmo trecho em unidades UTF-16.
 * Com `--utf16` a coluna já saía na conta do editor, mas o `n` ficava em
 * caractere: no mesmo token, `c2 - c` dava 4 e `n` dava 3, e quem pinta pelo
 * `n` errava uma casa por caractere fora do plano básico. Anda o trecho real
 * no fonte a partir de (linha, col), atravessando quebra de linha (que vale 1
 * nas duas contas) — então vale também pra string e comentário de várias
 * linhas. */
static int n_para_utf16(int linha, int col, int n)
{
    if (!g_utf16 || n <= 0 || !g_fonte) return n;
    size_t k = off_da_linha(linha);
    for (int cp = 1; cp < col && k < g_fonte_tam && g_fonte[k] != '\n'; cp++) {
        k++;
        while (k < g_fonte_tam && ((unsigned char)g_fonte[k] & 0xC0) == 0x80) k++;
    }
    int u = 0;
    for (int i = 0; i < n && k < g_fonte_tam; i++) {
        u += u16_do_char((unsigned char)g_fonte[k]);
        k++;
        while (k < g_fonte_tam && ((unsigned char)g_fonte[k] & 0xC0) == 0x80) k++;
    }
    return u;
}

/* A mesma conta numa coluna de OUTRO arquivo — o módulo importado que não
 * compila, no `coluna_arquivo` do `--check`: saía em caractere mesmo com
 * `--utf16`. Lê o fonte dele; sem conseguir ler, a coluna fica como veio. */
static int col_utf16_em_arquivo(const char *caminho, int linha, int col)
{
    if (!g_utf16 || col <= 1 || !caminho || !caminho[0]) return col;
    FILE *f = fopen(caminho, "rb");
    if (!f) return col;
    size_t cap = 65536, n = 0, r;
    char *buf = malloc(cap);
    while (buf && (r = fread(buf + n, 1, cap - n, f)) > 0) {
        n += r;
        if (n == cap) { char *nb = realloc(buf, cap *= 2); if (!nb) { free(buf); buf = NULL; } else buf = nb; }
    }
    fclose(f);
    if (!buf) return col;
    const char *salvo = g_fonte;
    size_t salvo_tam = g_fonte_tam;
    g_fonte = buf; g_fonte_tam = n;
    int u = col_para_utf16(linha, col);
    g_fonte = salvo; g_fonte_tam = salvo_tam;
    free(buf);
    return u;
}

/* Um erro de lexer/parser na lista `erros` do `--tokens` e do `--ast`, com
 * `--utf16` valendo também aqui (a coluna saía em caractere enquanto o token
 * ERRO, ao lado, saía em UTF-16) e com o fim do trecho quando medido. */
static void imprime_erro_json(const PSAviso *e)
{
    printf("{\"msg\":");
    json_str(e->msg);
    printf(",\"linha\":%d,\"coluna\":%d", e->linha, col_para_utf16(e->linha, e->col));
    if (e->linha_fim > 0)
        printf(",\"l2\":%d,\"c2\":%d", e->linha_fim, col_para_utf16(e->linha_fim, e->col_fim));
    putchar('}');
}

/* Os avisos do lexer no JSON do `--check`, no caso ok e no de erro. */
static void imprime_avisos(const PSAviso *avisos, int32_t n)
{
    if (n <= 0 || !avisos) return;
    printf(",\"avisos\":[");
    for (int32_t i = 0; i < n; i++) {
        if (i) putchar(',');
        printf("{\"msg\":");
        json_str(avisos[i].msg);
        printf(",\"linha\":%d,\"coluna\":%d}", avisos[i].linha,
               col_para_utf16(avisos[i].linha, avisos[i].col));
    }
    putchar(']');
}

/* `jinga --check [arquivo.pr]` — lexer/parser/compilador da VM, SEM rodar, com
 * o resultado em JSON pro editor. Sem arquivo, lê o buffer do stdin (o editor
 * manda o conteúdo não salvo). NUNCA executa o código.
 *
 * `--path <caminho>` diz de QUAL arquivo é o buffer do stdin. Sem ele, o
 * motor não sabe onde o arquivo mora, não acha os módulos vizinhos e pula a
 * conferência entre arquivos CALADO — que é justamente o modo que o editor
 * usa. Com ele, `import util` ao lado resolve igual ao arquivo salvo. */
static char *le_stdin_todo(size_t *tam);

/* `jinga --check a.pr b.pr`: um JSON por linha, cada um com `"arquivo"` na
 * frente. Conferia só o primeiro e aprovava o resto calado — `jinga --check
 * *.pr` num CI passava com arquivo quebrado. Com um arquivo só, o JSON é o de
 * sempre (é o que o editor lê). */
static const char *g_check_arquivo = NULL;

static void abre_json_check(void)
{
    putchar('{');
    if (g_check_arquivo) { printf("\"arquivo\":"); json_str(g_check_arquivo); putchar(','); }
}

static int cmd_check(const char *arquivo, const char *como)
{
    size_t tam = 0;
    char *fonte = arquivo ? le_arquivo(arquivo, &tam) : le_stdin_todo(&tam);
    if (!fonte) {
        /* o motivo de verdade: o arquivo que não abre, a extensão antiga, a
         * entrada padrão ilegível (antes aprovada como fonte vazio) */
        abre_json_check();
        printf("\"ok\":false,\"tipo\":");
        json_str(strcmp(g_falha_leitura, "sem memoria") ? "IOError" : "MemoryError");
        printf(",\"msg\":");
        json_str(g_falha_leitura);
        printf(",\"linha\":1,\"coluna\":1}\n");
        return CHECK_RC_FALHA;
    }

    PSErroExec e;
    PSAviso *avisos = NULL;
    int32_t navisos = 0;
    int rc = ps_verifica_fonte(fonte, tam, arquivo ? arquivo : como, &e, &avisos, &navisos);
    /* o fonte fica vivo até o fim: com `--utf16` a conversão de coluna precisa
     * dele pra saber onde estão os caracteres fora do plano básico */
    g_fonte = fonte; g_fonte_tam = tam;

    /* Os AVISOS entram no mesmo JSON, e entram tanto no caso `ok` quanto no de
     * erro: um `\p` que nao e escape nao impede o programa de compilar, mas o
     * editor tem que poder sublinhar. Sem isto o aviso so existiria pra quem
     * roda no terminal — e o editor e onde ele seria visto. No caso de erro
     * eles eram soltos sem sair: com um erro de tipo na linha 3, o aviso da
     * linha 1 sumia do editor e continuava saindo rodando. */
    if (rc == 0) {
        abre_json_check();
        printf("\"ok\":true");
        imprime_avisos(avisos, navisos);
        printf("}\n");
        free(avisos);
        free(fonte);
        return 0;
    }

    const char *tipo = e.tipo == PS_ERRO_SINTAXE ? "SyntaxError"
                     : e.tipo == PS_ERRO_NAO_SUPORTADO ? "NotImplementedError"
                     : e.tipo == PS_ERRO_MEMORIA ? "MemoryError"
                     : e.tipo == PS_ERRO_TIPO && e.tipo_nome[0] ? e.tipo_nome : "RuntimeError";
    abre_json_check();
    printf("\"ok\":false,\"tipo\":");
    json_str(tipo);
    printf(",\"msg\":");
    json_str(e.msg);
    printf(",\"linha\":%d,\"coluna\":%d", e.linha, col_para_utf16(e.linha, e.col));
    /* A lista INTEIRA (o primeiro também vai nos campos de cima, que o editor
     * já lia): erros de tipo, e agora também os de SINTAXE — o parser não para
     * mais no primeiro, então dá pra sublinhar todos de uma vez. */
    if ((e.tipo == PS_ERRO_TIPO || e.tipo == PS_ERRO_SINTAXE) && e.ntipos > 0) {
        printf(",\"erros\":[");
        for (int i = 0; i < e.ntipos; i++) {
            if (i) putchar(',');
            printf("{\"tipo\":");
            json_str(e.tipos[i].classe);
            printf(",\"msg\":");
            json_str(e.tipos[i].msg);
            printf(",\"linha\":%d,\"coluna\":%d", e.tipos[i].linha,
                   col_para_utf16(e.tipos[i].linha, e.tipos[i].col));
            /* onde o trecho acusado TERMINA, como nos tokens e nos nós do
             * `--ast` (0 = nao medido): o editor sublinha o trecho inteiro em
             * vez de estender ate o fim do token que comeca ali */
            printf(",\"l2\":%d,\"c2\":%d", e.tipos[i].linha_fim,
                   col_para_utf16(e.tipos[i].linha_fim, e.tipos[i].col_fim));
            /* o erro esta em outro arquivo (modulo importado que nao compila);
             * com `--utf16` a coluna de la tambem e convertida, pelo fonte
             * DELE */
            if (e.tipos[i].arquivo[0]) {
                printf(",\"arquivo\":");
                json_str(e.tipos[i].arquivo);
                printf(",\"linha_arquivo\":%d,\"coluna_arquivo\":%d", e.tipos[i].linha_arq,
                       col_utf16_em_arquivo(e.tipos[i].arquivo, e.tipos[i].linha_arq, e.tipos[i].col_arq));
            }
            putchar('}');
        }
        putchar(']');
    }
    imprime_avisos(avisos, navisos);
    printf("}\n");
    free(avisos);
    free(e.tipos);
    free(fonte);
    return CHECK_RC_FALHA;
}

/* ── `jinga --contexto <linha>:<coluna>` ───────────────────────────────────
 *
 * O que o editor precisa saber pra completar: o que vem antes do cursor.
 * Responde com o LEXER de verdade, não com regex.
 *
 * A extensão adivinhava isso com expressão regular sobre o texto da linha, e
 * errava o previsível: regex não sabe o que é string (`"a.b".up`), não fecha
 * parêntese aninhado (`f(a, b).x`) e quebrava com um nome parcial depois do
 * ponto — `jinker.request.ge` deixava de casar, caía no completion de topo e
 * oferecia módulo e builtin DEPOIS de um ponto.
 *
 * Lê o fonte do stdin (o editor manda o buffer não salvo, igual ao --check) e
 * devolve JSON:
 *
 *   {"contexto":"membro","receptor":"jinker.request","parcial":"ge"}
 *   {"contexto":"topo","parcial":"gath"}
 *   {"contexto":"decorador","parcial":"rou","receptor":"app"}
 *   {"contexto":"import","parcial":"os"}
 *
 * NUNCA executa o código — só tokeniza. */
/* A entrada padrão inteira. Ilegível (pasta, fechada) é falha, não fonte
 * vazio: o `--check` aprovava o vazio, e não conseguir conferir não é
 * conferir e aprovar. */
static char *le_stdin_todo(size_t *tam)
{
    size_t cap = 65536; *tam = 0;
    char *b = malloc(cap);
    if (!b) { snprintf(g_falha_leitura, sizeof(g_falha_leitura), "sem memoria"); return NULL; }
    size_t r;
    while ((r = fread(b + *tam, 1, cap - *tam - 1, stdin)) > 0) {
        *tam += r;
        if (*tam + 1 >= cap) {
            cap *= 2;
            char *nb = realloc(b, cap);
            if (!nb) { free(b); snprintf(g_falha_leitura, sizeof(g_falha_leitura), "sem memoria"); return NULL; }
            b = nb;
        }
    }
    if (ferror(stdin)) {
        free(b);
        snprintf(g_falha_leitura, sizeof(g_falha_leitura), "nao consegui ler a entrada padrao");
        return NULL;
    }
    b[*tam] = '\0';
    return b;
}

/* O fonte de um comando de editor: o ARQUIVO quando veio caminho, senão o
 * buffer do stdin (o que o editor ainda não salvou). Os dois modos existem
 * porque o editor precisa dos dois: conferir o arquivo do disco e conferir o
 * que está na tela. */
static char *le_fonte_editor(const char *arquivo, size_t *tam);

static char *le_fonte_editor(const char *arquivo, size_t *tam)
{
    char *f = arquivo ? le_arquivo(arquivo, tam) : le_stdin_todo(tam);
    /* o fonte fica visível pra conversão de coluna (`--utf16`) */
    g_fonte = f; g_fonte_tam = f ? *tam : 0;
    return f;
}

/* Quantos CARACTERES o token ocupa no fonte. O lexer mede em `nchars`; quando
 * não mediu, conta os caracteres do texto. Pontuação sem texto ocupa 1.
 *
 * Tudo que compara posição com o cursor passa por aqui: a coluna do lexer
 * conta CARACTERE, e somar `texto_len` (BYTES) desalinhava tudo depois de um
 * acento — `f("é", os.` devolvia `" o"` como receptor. */
static int tok_chars(const PSToken *t)
{
    if (t->nchars > 0) return t->nchars;
    if (!t->texto) return 1;
    int n = 0;
    for (int32_t k = 0; k < t->texto_len; k++)
        if (((unsigned char)t->texto[k] & 0xC0) != 0x80) n++;
    return n > 0 ? n : 1;
}

/* Índice do último token que TERMINA em ou antes de (linha, col). -1 se não há.
 * O lexer dá o início do token; o fim sai do texto (ou de 1 pra pontuação). */
static int tok_antes(const PSTokenList *tl, int linha, int col)
{
    int achado = -1;
    for (int i = 0; i < tl->n; i++) {
        const PSToken *t = &tl->tokens[i];
        if (t->type == T_NEWLINE || t->type == T_INDENT
            || t->type == T_DEDENT || t->type == T_EOF) continue;
        if (t->type == T_COMMENT) continue;
        if (t->line > linha) break;
        if (t->line < linha) { achado = i; continue; }
        int fim = t->col + tok_chars(t);
        if (fim <= col) achado = i;
    }
    return achado;
}

/* Anda pra trás montando a cadeia receptora a partir de `i` (que já é o token
 * ANTES do ponto). Devolve a posição do primeiro token da cadeia, ou -1 se o
 * receptor não é nomeável (literal, por exemplo). */
static int inicio_da_cadeia(const PSTokenList *tl, int i)
{
    int ini = -1;
    for (;;) {
        if (i < 0) break;
        PSTokType t = tl->tokens[i].type;
        if (t == T_RPAREN || t == T_RBRACK) {
            PSTokType abre = (t == T_RPAREN) ? T_LPAREN : T_LBRACK;
            int d = 0;
            for (i--; i >= 0; i--) {
                if (tl->tokens[i].type == t) d++;
                else if (tl->tokens[i].type == abre) { if (d == 0) { i--; break; } d--; }
            }
            continue;                     /* antes do grupo tem que vir o nome */
        }
        if (t == T_IDENT || t == T_IDENT_UPPER || t == T_KW) {
            ini = i;
            if (i >= 2 && tl->tokens[i - 1].type == T_DOT) { i -= 2; continue; }
            break;
        }
        break;                            /* literal, operador: não é receptor */
    }
    return ini;
}

static void jsonf(const char *chave, const char *valor)
{
    printf(",\"%s\":", chave);
    json_str(valor);
}

/* `jinga --tokens` — o fonte vem pelo stdin e sai a lista de tokens do LEXER
 * DE VERDADE, em JSON:
 *
 *   [{"t":"KW","l":1,"c":1,"n":5,"v":"funct"}, ...]
 *
 * É o que dá realce ao editor sem existir uma segunda gramática pra divergir
 * do motor. `n` é o comprimento em CARACTERES (o editor conta caractere, não
 * byte); INDENT/DEDENT/NEWLINE saem com `n` 0, porque não ocupam texto — quem
 * pinta ignora, quem precisa da ESTRUTURA (converter de bloco, por exemplo)
 * usa. Comentário entra como "COMMENT" — o compilador descarta, o realce
 * precisa. NUNCA executa o código: só tokeniza.
 *
 * A saída é um OBJETO, `{"tokens":[…],"erros":[…]}`: era um array puro, e com
 * erro de lexer vinha `[]` — o arquivo inteiro perdia a cor por causa de um
 * caractere. Agora o trecho ruim vira um token `ERRO`, os tokens das linhas
 * boas continuam vindo, e `erros` (só quando há) diz o que sublinhar. */
static int json_escapa(FILE *f, const char *s, int n)
{
    const unsigned char *u = (const unsigned char *)s;
    for (int i = 0; i < n; i++) {
        unsigned char c = u[i];
        if (c == '"' || c == '\\') fprintf(f, "\\%c", c);
        else if (c == '\n') fputs("\\n", f);
        else if (c == '\r') fputs("\\r", f);
        else if (c == '\t') fputs("\\t", f);
        else if (c < 0x20) fprintf(f, "\\u%04x", c);
        else if (c < 0x80) fputc(c, f);
        else {
            int k = json_utf8(u, (size_t)n, (size_t)i);
            if (k == 0) { fputs("\\ufffd", f); continue; }
            fwrite(u + i, 1, (size_t)k, f);
            i += k - 1;
        }
    }
    return 0;
}

static int cmd_tokens(const char *arquivo)
{
    size_t tam = 0;
    char *fonte = le_fonte_editor(arquivo, &tam);
    if (!fonte) {
        /* o formato de sempre, com o motivo em `erros` (era `[]`, o formato
         * antigo, sem dizer que o arquivo não abriu) */
        printf("{\"tokens\":[],\"erros\":[{\"msg\":");
        json_str(g_falha_leitura);
        printf(",\"linha\":1,\"coluna\":1,\"l2\":1,\"c2\":1}]}\n");
        return 1;
    }
    /* Modo de RECUPERAÇÃO: o trecho que o lexer não entendeu vira um token
     * `ERRO` e a análise segue. Antes, um caractere estranho no meio do
     * arquivo fazia isto devolver `[]` — e como o arquivo passa a maior parte
     * do tempo inválido enquanto se digita, a tela inteira perdia a cor. Os
     * erros saem em `erros`, depois da lista. */
    PSTokenList *tl = ps_lexer_tokenize_modo(fonte, tam, 1, 1);
    if (!tl) { free(fonte); printf("{\"tokens\":[],\"erros\":[{\"msg\":\"sem memoria\",\"linha\":1,\"coluna\":1,\"l2\":1,\"c2\":1}]}\n"); return 1; }

    fputs("{\"tokens\":[", stdout);
    int primeiro = 1;
    for (int32_t i = 0; i < tl->n; i++) {
        const PSToken *t = &tl->tokens[i];
        if (t->type == T_EOF) continue;
        /* quanto o token ocupa NO FONTE (com aspas, com prefixo `f`), em
         * caracteres. Só cai no texto quando o lexer não mediu o span. */
        int nch = t->nchars;
        if (nch <= 0 && t->texto) {
            for (int k = 0; k < t->texto_len; k++)
                if (((unsigned char)t->texto[k] & 0xC0) != 0x80) nch++;
        }
        if (!primeiro) fputc(',', stdout);
        primeiro = 0;
        printf("{\"t\":\"%s\",\"l\":%d,\"c\":%d,\"n\":%d",
               ps_tok_nome(t->type), t->line, col_para_utf16(t->line, t->col),
               n_para_utf16(t->line, t->col, nch));
        /* onde ele TERMINA: é o que permite sublinhar e dobrar string de
         * várias linhas e comentário de bloco, que `n` não mede. Todo token
         * traz (lsp.md): o que não ocupa texto (INDENT, DEDENT, SINC) acaba
         * onde começa. */
        if (t->linha_fim)
            printf(",\"l2\":%d,\"c2\":%d",
                   t->linha_fim, col_para_utf16(t->linha_fim, t->col_fim));
        else
            printf(",\"l2\":%d,\"c2\":%d", t->line, col_para_utf16(t->line, t->col));
        /* O INTERVALO de cada `{...}` da f-string, no próprio token dela.
         * Sem ele o editor tem os tokens de dentro (abaixo) mas não o que
         * está ENTRE eles: o espaço depois do `{` e o pedaço ainda vazio
         * enquanto se digita voltavam a valer como texto livre, e o
         * completion não abria em `f"{ ` nem logo depois do `{`. A regra de
         * onde a interpolação começa e acaba continua sendo só do lexer. */
        if (t->type == T_FSTRING) {
            int primeira_int = 1;
            for (int32_t k = 0; k < tl->ninterps; k++) {
                if (tl->interps[k].tok != i) continue;
                size_t off = tl->interps[k].off;
                int32_t len = tl->interps[k].len;
                if (len < 0 || off + (size_t)len > tam) continue;
                int lin = tl->interps[k].linha, cl = tl->interps[k].col;
                for (int32_t z = 0; z < len; z++) {
                    unsigned char ch = (unsigned char)fonte[off + z];
                    if (ch == '\n') { lin++; cl = 1; continue; }
                    if ((ch & 0xC0) != 0x80) cl++;
                }
                fputs(primeira_int ? ",\"interp\":[" : ",", stdout);
                primeira_int = 0;
                printf("{\"l\":%d,\"c\":%d,\"l2\":%d,\"c2\":%d}",
                       tl->interps[k].linha,
                       col_para_utf16(tl->interps[k].linha, tl->interps[k].col),
                       lin, col_para_utf16(lin, cl));
            }
            if (!primeira_int) fputc(']', stdout);
        }
        fputs(",\"v\":\"", stdout);
        if (t->texto) json_escapa(stdout, t->texto, t->texto_len);
        fputs("\"}", stdout);
        /* A F-STRING POR DENTRO: o que está entre `{` e `}` é CÓDIGO, e sai
         * como token, com a linha e a coluna REAIS no fonte. Antes a f-string
         * inteira era um token só: o realce não pintava a interpolação e o
         * editor não sabia que `nome` ali é a variável `nome`. O trecho é
         * re-analisado pelo MESMO lexer — não há segunda gramática. */
        if (t->type == T_FSTRING) {
            for (int32_t k = 0; k < tl->ninterps; k++) {
                if (tl->interps[k].tok != i) continue;
                size_t off = tl->interps[k].off;
                int32_t len = tl->interps[k].len;
                if (len <= 0 || off + (size_t)len > tam) continue;
                /* O FORMATO depois do `:` não é código (motor-19): a doc
                 * (1.6.3) diz que ali vem o formato do `format()`
                 * (`[preenche][<>^][0][largura][.precisao][tipo]`), e não uma
                 * expressão. Sem o corte, `f"{3.5:.1f}"` dava um `DOT` e um
                 * `SINC` vazio, `f"{7:>4}"` dava `OP` e `INT`, e `f"{n:x}"`
                 * dava um `IDENT` para o `x` — que o hover do editor acusava
                 * de nome não definido. Só o campo entre chaves DENTRO do
                 * formato (`{x:{w}.2f}`) é expressão, e ele fica. */
                int32_t corte = len, prof = 0;
                for (int32_t z = 0; z < len; z++) {
                    char ch = fonte[off + (size_t)z];
                    if (ch == '(' || ch == '[' || ch == '{') prof++;
                    else if (ch == ')' || ch == ']' || ch == '}') { if (prof > 0) prof--; }
                    else if (ch == ':' && prof == 0) { corte = z; break; }
                }
                /* Os campos `{...}` DENTRO do formato são expressão (motor-19):
                 * `f"{3.5:{w}.2f}"` avalia o `w`, e o `--tokens` não o listava.
                 * Cada campo é re-tokenizado como a interpolação. */
                int32_t campos[16][2]; int ncampos = 0;
                for (int32_t z = corte; z < tl->interps[k].len && ncampos < 16; z++) {
                    if (fonte[off + (size_t)z] != '{') continue;
                    int32_t f = z + 1, prof2 = 0;
                    for (; f < tl->interps[k].len; f++) {
                        char ch = fonte[off + (size_t)f];
                        if (ch == '{') prof2++;
                        else if (ch == '}') { if (prof2 == 0) break; prof2--; }
                    }
                    if (f >= tl->interps[k].len) break;
                    campos[ncampos][0] = z + 1; campos[ncampos][1] = f - (z + 1);
                    ncampos++;
                    z = f;
                }
                len = corte;
                if (len <= 0) continue;
                PSTokenList *sub = ps_lexer_tokenize_modo(fonte + off, (size_t)len, 1, 1);
                if (!sub) continue;
                for (int32_t q = 0; q < sub->n; q++) {
                    const PSToken *s = &sub->tokens[q];
                    if (s->type == T_EOF || s->type == T_NEWLINE
                        || s->type == T_INDENT || s->type == T_DEDENT) continue;
                    int lin = tl->interps[k].linha + s->line - 1;
                    int col = (s->line == 1) ? tl->interps[k].col + s->col - 1 : s->col;
                    int snch = s->nchars;
                    if (snch <= 0 && s->texto) {
                        snch = 0;
                        for (int32_t z = 0; z < s->texto_len; z++)
                            if (((unsigned char)s->texto[z] & 0xC0) != 0x80) snch++;
                    }
                    /* o fim, como o dos tokens de fora, na posição do arquivo */
                    int lin2 = lin, col2 = col + snch;
                    if (s->linha_fim > 0) {
                        lin2 = tl->interps[k].linha + s->linha_fim - 1;
                        col2 = (s->linha_fim == 1) ? tl->interps[k].col + s->col_fim - 1 : s->col_fim;
                    }
                    fputc(',', stdout);
                    printf("{\"t\":\"%s\",\"l\":%d,\"c\":%d,\"n\":%d,\"l2\":%d,\"c2\":%d,\"em\":\"fstring\",\"v\":\"",
                           ps_tok_nome(s->type), lin, col_para_utf16(lin, col),
                           n_para_utf16(lin, col, snch), lin2, col_para_utf16(lin2, col2));
                    if (s->texto) json_escapa(stdout, s->texto, s->texto_len);
                    fputs("\"}", stdout);
                }
                ps_lexer_free(sub);
                /* os campos do formato, na posição deles no arquivo */
                for (int32_t q = 0; q < ncampos; q++) {
                    if (campos[q][1] <= 0) continue;
                    PSTokenList *cs = ps_lexer_tokenize_modo(fonte + off + (size_t)campos[q][0],
                                                             (size_t)campos[q][1], 1, 1);
                    if (!cs) continue;
                    for (int32_t w = 0; w < cs->n; w++) {
                        const PSToken *s = &cs->tokens[w];
                        if (s->type == T_EOF || s->type == T_NEWLINE
                            || s->type == T_INDENT || s->type == T_DEDENT) continue;
                        int lin = tl->interps[k].linha + s->line - 1;
                        int col = (s->line == 1) ? tl->interps[k].col + campos[q][0] + s->col - 1 : s->col;
                        int snch = s->nchars;
                        if (snch <= 0 && s->texto) {
                            snch = 0;
                            for (int32_t z = 0; z < s->texto_len; z++)
                                if (((unsigned char)s->texto[z] & 0xC0) != 0x80) snch++;
                        }
                        fputc(',', stdout);
                        printf("{\"t\":\"%s\",\"l\":%d,\"c\":%d,\"n\":%d,\"l2\":%d,\"c2\":%d,\"em\":\"fstring\",\"v\":\"",
                               ps_tok_nome(s->type), lin, col_para_utf16(lin, col),
                               n_para_utf16(lin, col, snch), lin, col_para_utf16(lin, col + snch));
                        if (s->texto) json_escapa(stdout, s->texto, s->texto_len);
                        fputs("\"}", stdout);
                    }
                    ps_lexer_free(cs);
                }
            }
        }
    }
    fputc(']', stdout);
    if (tl->nerros > 0) {
        printf(",\"erros\":[");
        for (int32_t i = 0; i < tl->nerros; i++) {
            if (i) putchar(',');
            imprime_erro_json(&tl->erros[i]);
        }
        putchar(']');
    }
    fputs("}\n", stdout);
    int rc = tl->nerros > 0 ? 1 : 0;
    ps_lexer_free(tl);
    free(fonte);
    return rc;
}

/* ── `--ast`: a ÁRVORE, em JSON, pro editor ──────────────────────────────
 *
 * POR QUE ESTE COMANDO EXISTE.
 *
 * O servidor de linguagem tinha `--tokens` (o léxico), `--metadata` (as
 * tabelas do VM) e `--check` (o erro). Faltava a única coisa que responde
 * "o que está em escopo NESTA linha": a árvore.
 *
 * Sem ela, o servidor casava PADRÃO em cima do texto — uma regex pra `self.`,
 * outra pra `alvo.`, uma varredura à mão pra achar parâmetro, outra pra achar
 * Entity. Cada forma nova que o usuário escrevia era um ramo novo escrito à
 * mão, e por isso sempre faltava um: `a.b.c`, método dentro de classe,
 * variável declarada três linhas acima. Não era análise, era remendo.
 *
 * Quem sabe o que é variável, de quem é o membro e o que está em escopo é o
 * PARSER — o mesmo que compila o programa. Publicar a árvore acaba com a
 * segunda gramática do lado do editor.
 *
 * O emissor é GENÉRICO sobre a struct do nó: percorre `a/b/c/e` e as três
 * listas, sem um caso por tipo. Nó novo na linguagem já sai aqui, sem ninguém
 * tocar neste arquivo — que é a mesma razão de `--metadata` sair das tabelas
 * do VM em vez de uma lista digitada.
 *
 * A LISTA DE ERRO NÃO IMPEDE A ÁRVORE: o editor precisa completar enquanto o
 * arquivo está pela metade (é justamente quando se digita). Com erro de
 * sintaxe sai `{"ok":false,...}` COM a árvore parcial que o parser conseguiu,
 * em vez de vazio.
 */
static void ast_json(FILE *f, const PSNode *n);

static void ast_lista(FILE *f, const char *chave, const PSNodeVec *v, int *virg)
{
    if (v->n == 0) return;
    if (*virg) fputc(',', f);
    *virg = 1;
    fprintf(f, "\"%s\":[", chave);
    for (int32_t i = 0; i < v->n; i++) {
        if (i) fputc(',', f);
        ast_json(f, v->itens[i]);
    }
    fputc(']', f);
}

static void ast_filho(FILE *f, const char *chave, const PSNode *c, int *virg)
{
    if (!c) return;
    if (*virg) fputc(',', f);
    *virg = 1;
    fprintf(f, "\"%s\":", chave);
    ast_json(f, c);
}

static void ast_txt(FILE *f, const char *chave, const char *s, int *virg)
{
    if (!s) return;
    if (*virg) fputc(',', f);
    *virg = 1;
    fprintf(f, "\"%s\":\"", chave);
    json_escapa(f, s, (int)strlen(s));
    fputc('"', f);
}

static void ast_json(FILE *f, const PSNode *n)
{
    if (!n) { fputs("null", f); return; }
    int virg = 0;
    fputc('{', f);
    fprintf(f, "\"k\":\"%s\",\"l\":%d,\"c\":%d", ps_node_nome(n->kind), n->line,
            col_para_utf16(n->line, n->col));
    if (n->linha_fim) fprintf(f, ",\"l2\":%d", n->linha_fim);
    if (n->col_fim)   fprintf(f, ",\"c2\":%d", col_para_utf16(n->linha_fim ? n->linha_fim : n->line, n->col_fim));
    virg = 1;
    ast_txt(f, "texto",  n->texto,  &virg);
    ast_txt(f, "texto2", n->texto2, &virg);
    ast_txt(f, "texto3", n->texto3, &virg);
    ast_txt(f, "estilo", n->estilo, &virg);
    if (n->is_async)   { fputs(",\"async\":true", f); }
    if (n->is_private) { fputs(",\"private\":true", f); }
    if (n->is_static)  { fputs(",\"static\":true", f); }
    if (n->is_nonnull) { fputs(",\"nonnull\":true", f); }
    if (n->i2)         { fprintf(f, ",\"i2\":%d", n->i2); }
    /* O literal diz qual é e traz o VALOR: bytes tem o mesmo `texto` que a
     * string (sem a marca o editor tipava `h = b"q"` como str e oferecia
     * `upper` em vez de `decode`), e número/bool não tinham valor nenhum na
     * árvore — o hover do model (`idade: int(min=18)`) precisa dele. */
    if (n->kind == N_LITERAL) {
        switch (n->lit) {
            case L_INT:   fprintf(f, ",\"lit\":\"int\",\"i\":%lld", (long long)n->i); break;
            case L_FLO:
                if (n->d == n->d && n->d - n->d == 0) fprintf(f, ",\"lit\":\"flo\",\"d\":%.17g", n->d);
                else fputs(",\"lit\":\"flo\"", f);      /* inf/nan não é JSON */
                break;
            case L_BOOL:  fprintf(f, ",\"lit\":\"bool\",\"i\":%d", n->i ? 1 : 0); break;
            case L_NULL:  fputs(",\"lit\":\"null\"", f); break;
            case L_STR:   fputs(",\"lit\":\"str\"", f); break;
            case L_BYTES: fputs(",\"lit\":\"bytes\"", f); break;
            default: break;
        }
    }
    ast_filho(f, "a", n->a, &virg);
    ast_filho(f, "b", n->b, &virg);
    ast_filho(f, "c", n->c, &virg);
    ast_filho(f, "e", n->e, &virg);
    ast_lista(f, "lista",  &n->lista,  &virg);
    ast_lista(f, "lista2", &n->lista2, &virg);
    ast_lista(f, "alias",  &n->lista2_alias, &virg);
    fputc('}', f);
}

/* `jinga --bytecode [arq]`: o bytecode de cada proto, uma instrução por linha,
 * pra ver (e pra teste afirmar) o que um laço vira. Erro de compilação sai
 * como ao rodar. */
static int cmd_bytecode(const char *arquivo)
{
    size_t tam = 0;
    char *fonte = le_fonte_editor(arquivo, &tam);
    if (!fonte) { fprintf(stderr, "jinga: %s\n", g_falha_leitura); return 1; }
    PSErroExec e;
    int rc = ps_desmonta_fonte(fonte, tam, arquivo, stdout, &e);
    free(fonte);
    if (rc != 0) return reporta(&e, arquivo ? arquivo : "<stdin>");
    return 0;
}

static int cmd_ast(const char *arquivo)
{
    size_t tam = 0;
    char *fonte = le_fonte_editor(arquivo, &tam);
    if (!fonte) {
        printf("{\"ok\":false,\"msg\":");
        json_str(g_falha_leitura);
        printf(",\"arvore\":null}\n");
        return 1;
    }

    /* Modo de RECUPERAÇÃO nos dois: o lexer não para no caractere estranho e o
     * parser não para no primeiro erro de sintaxe — o statement quebrado é
     * registrado e ele pula pro próximo. Sem isso a árvore acabava na linha do
     * erro, e o painel de estrutura do editor esvaziava dali pra baixo
     * justamente enquanto se digita. Os erros saem em `erros`. */
    PSTokenList *tl = NULL;
    PSParseResult *r = ps_parse_fonte(fonte, tam, 1, &tl);
    /* o fonte fica vivo até o fim: com `--utf16` a coluna de cada nó e de
     * cada erro é convertida por ele (era solto aqui, e a conversão lia
     * memória já devolvida) */
    if (!r || !tl) {
        if (r) ps_parse_free(r);
        ps_lexer_free(tl);
        free(fonte);
        printf("{\"ok\":false,\"msg\":\"sem memoria\",\"arvore\":null}\n"); return 1;
    }

    int nerros = tl->nerros + r->nerros;
    if (nerros > 0) {
        /* Os erros saem na ORDEM DO ARQUIVO, e não por origem (motor-23):
         * antes iam todos os do lexer e depois os do parser, e o MESMO
         * programa dava um primeiro erro aqui e outro no `--check` — que
         * compila e por isso mistura os dois na ordem em que aparecem. Um
         * arquivo com `int x = = 1` na linha 2 e `int y = 1 $ 2` na 5 dava
         * `$` (5:11) no `--ast` e `=` (2:9) no `--check`. A ordem tem que ser
         * a mesma nos dois, e o primeiro erro é o primeiro do arquivo. */
        typedef struct { const PSAviso *e; int da_lexer; } ErroOrd;
        int total = nerros;
        ErroOrd *ord = malloc(sizeof(ErroOrd) * (size_t)total);
        if (!ord) { printf("{\"ok\":false,\"msg\":\"sem memoria\",\"arvore\":null}\n");
                    ps_lexer_free(tl); ps_parse_free(r); free(fonte); return 1; }
        int k = 0;
        for (int32_t i = 0; i < tl->nerros; i++) { ord[k].e = &tl->erros[i]; ord[k].da_lexer = 1; k++; }
        for (int32_t i = 0; i < r->nerros; i++) { ord[k].e = &r->erros[i]; ord[k].da_lexer = 0; k++; }
        /* insertion sort: a lista é curta e esta é a ordem estável */
        for (int a = 1; a < total; a++) {
            ErroOrd t = ord[a]; int b = a - 1;
            while (b >= 0 && (ord[b].e->linha > t.e->linha
                              || (ord[b].e->linha == t.e->linha && ord[b].e->col > t.e->col))) {
                ord[b + 1] = ord[b]; b--;
            }
            ord[b + 1] = t;
        }
        /* o primeiro erro continua nos campos de cima, como o editor já lia */
        const char *msg = ord[0].e->msg;
        int32_t l = ord[0].e->linha;
        int32_t c = ord[0].e->col;
        printf("{\"ok\":false,\"tipo\":\"SyntaxError\",\"msg\":\"");
        json_escapa(stdout, msg, (int)strlen(msg));
        printf("\",\"linha\":%d,\"coluna\":%d,\"erros\":[", l, col_para_utf16(l, c));
        for (int i = 0; i < total; i++) {
            if (i) putchar(',');
            imprime_erro_json((PSAviso *)ord[i].e);
        }
        free(ord);
        printf("],\"arvore\":");
    } else {
        printf("{\"ok\":true,\"arvore\":");
    }
    ast_json(stdout, r->programa);
    fputs("}\n", stdout);
    int rc = nerros > 0 ? 1 : 0;
    ps_lexer_free(tl);
    ps_parse_free(r);
    free(fonte);
    return rc;
}

/* Deslocamento em BYTES da posição (linha, coluna) do cursor. A coluna conta
 * CARACTERE, como o lexer conta — por isso o `& 0xC0` pula os bytes de
 * continuação do UTF-8. Além do fim, devolve o fim. */
static size_t off_de_pos(const char *fonte, size_t tam, int linha, int col)
{
    int ln = 1, cl = 1;
    for (size_t k = 0; k <= tam; k++) {
        if (ln == linha && cl == col) return k;
        if (k == tam) break;
        if (fonte[k] == '\n') { ln++; cl = 1; }
        else if (((unsigned char)fonte[k] & 0xC0) != 0x80) cl++;
    }
    return tam;
}

/* O token que CONTÉM o cursor — não o anterior a ele. É o que diz "o cursor
 * está dentro de uma string/comentário", onde o editor NÃO pode abrir
 * completion, e o que dá o pedaço já digitado no meio de um nome.
 *
 * Comentário vai até o fim da linha, então o cursor logo depois do último
 * caractere ainda está DENTRO dele; string tem fecho, e depois do fecho o
 * cursor já está fora. */
static int tok_no_cursor(const PSTokenList *tl, int linha, int col)
{
    for (int32_t i = 0; i < tl->n; i++) {
        const PSToken *t = &tl->tokens[i];
        if (t->line != linha) continue;
        if (t->type == T_NEWLINE || t->type == T_INDENT
            || t->type == T_DEDENT || t->type == T_EOF) continue;
        int fim = t->col + tok_chars(t);
        if (col > t->col && (col < fim || (t->type == T_COMMENT && col <= fim)))
            return (int)i;
    }
    return -1;
}

/* Dentro de uma f-string, o que está entre `{` e `}` é CÓDIGO: ali o editor
 * completa como em qualquer outro lugar. Devolve 1 quando o cursor está numa
 * interpolação ABERTA e copia em `expr` o texto do `{` até o cursor. `{{` e
 * `}}` são chave literal e não abrem nada. */
static int fstring_interp(const char *fonte, size_t ini, size_t fim, char *expr, size_t cap)
{
    size_t abriu = 0;
    int dentro = 0;
    for (size_t k = ini; k < fim; k++) {
        if (fonte[k] == '{') {
            if (!dentro && k + 1 < fim && fonte[k + 1] == '{') { k++; continue; }
            if (!dentro) { dentro = 1; abriu = k + 1; }
        } else if (fonte[k] == '}') {
            if (!dentro && k + 1 < fim && fonte[k + 1] == '}') { k++; continue; }
            dentro = 0;
        }
    }
    if (!dentro) return 0;
    size_t n = fim - abriu;
    if (n + 1 > cap) n = cap - 1;
    memcpy(expr, fonte + abriu, n);
    expr[n] = '\0';
    return 1;
}

/* A última linha que a subárvore ocupa: o fim de uma funct ou de uma classe
 * não está no nó dela (só o `Block` de chaves registra `linha_fim`), então sai
 * do maior número de linha lá dentro. */
static int32_t no_linha_max(const PSNode *n)
{
    if (!n) return 0;
    int32_t m = n->line > n->linha_fim ? n->line : n->linha_fim;
    const PSNode *fs[4] = { n->a, n->b, n->c, n->e };
    for (int i = 0; i < 4; i++) { int32_t k = no_linha_max(fs[i]); if (k > m) m = k; }
    const PSNodeVec *vs[3] = { &n->lista, &n->lista2, &n->lista2_alias };
    for (int i = 0; i < 3; i++)
        for (int32_t k = 0; k < vs[i]->n; k++) {
            int32_t q = no_linha_max(vs[i]->itens[k]);
            if (q > m) m = q;
        }
    return m;
}

/* Monta em `buf` a funct/classe que contém a linha, do mais de fora pro mais
 * de dentro: `C.m`. Vazio quando o cursor está no corpo do arquivo.
 *
 * `topo` como contexto quer dizer "sem receptor", não "escopo global": sem
 * isto o editor não sabia se o cursor estava dentro de uma função. */
static void escopo_no(const PSNode *n, int linha, char *buf, size_t cap)
{
    if (!n) return;
    if ((n->kind == N_FUNCT_DECL || n->kind == N_ENTITY_DECL) && n->texto
        && n->line <= linha && linha <= no_linha_max(n)) {
        size_t u = strlen(buf);
        if (u + 1 < cap) snprintf(buf + u, cap - u, "%s%s", u ? "." : "", n->texto);
    }
    const PSNode *fs[4] = { n->a, n->b, n->c, n->e };
    for (int i = 0; i < 4; i++) escopo_no(fs[i], linha, buf, cap);
    const PSNodeVec *vs[3] = { &n->lista, &n->lista2, &n->lista2_alias };
    for (int i = 0; i < 3; i++)
        for (int32_t k = 0; k < vs[i]->n; k++) escopo_no(vs[i]->itens[k], linha, buf, cap);
}

/* O que o cursor toca, resolvido sobre uma lista de tokens. Fica separado do
 * comando porque o MESMO cálculo roda de novo, sozinho, sobre o pedaço de
 * código de dentro de uma f-string. */
typedef struct {
    const char *ctx;          /* topo | membro | nenhum | decorador | import | texto | comentario */
    char       *recv;         /* malloc do chamador; NULL quando não há nome */
    const char *tipo;         /* receptor literal: str, int, list… */
    char        parcial[256];
} CtxCursor;

static void contexto_resolve(const char *fonte, size_t tam, const PSTokenList *tl,
                             int linha, int col, CtxCursor *s)
{
    s->ctx = "topo";
    int i = tok_antes(tl, linha, col);

    /* nome parcial: o que já foi digitado ANTES do cursor. Encostado no fim
     * (`ge|`) ou no meio da palavra (`rea|dFile`) — no meio, o editor filtra
     * pelo pedaço da esquerda, que é o que o usuário escreveu. */
    int dentro = tok_no_cursor(tl, linha, col);
    if (dentro >= 0) {
        const PSToken *t = &tl->tokens[dentro];
        if ((t->type == T_IDENT || t->type == T_IDENT_UPPER || t->type == T_KW) && t->texto) {
            int nch = col - t->col;
            int bytes = 0, contados = 0;
            while (bytes < t->texto_len && contados < nch) {
                bytes++;
                while (bytes < t->texto_len && ((unsigned char)t->texto[bytes] & 0xC0) == 0x80) bytes++;
                contados++;
            }
            if (bytes > 0 && (size_t)bytes < sizeof(s->parcial)) {
                memcpy(s->parcial, t->texto, (size_t)bytes);
                s->parcial[bytes] = '\0';
            }
            i = dentro - 1;
        }
    } else if (i >= 0) {
        const PSToken *t = &tl->tokens[i];
        if ((t->type == T_IDENT || t->type == T_IDENT_UPPER || t->type == T_KW)
            && t->line == linha && t->col + tok_chars(t) == col) {
            if (t->texto && (size_t)t->texto_len < sizeof(s->parcial)) {
                memcpy(s->parcial, t->texto, (size_t)t->texto_len);
                s->parcial[t->texto_len] = '\0';
            }
            i--;
        }
    }

    if (i >= 0 && tl->tokens[i].type == T_DOT) {
        int ini = inicio_da_cadeia(tl, i - 1);
        if (ini >= 0) {
            /* fatia o fonte do início da cadeia até o ponto — preserva o texto
             * original (`f(a, b)`), que é o que o resolvedor de tipo espera */
            const PSToken *a = &tl->tokens[ini];
            const PSToken *p = &tl->tokens[i];
            size_t off_a = off_de_pos(fonte, tam, a->line, a->col);
            size_t off_p = off_de_pos(fonte, tam, p->line, p->col);
            if (off_p > off_a) {
                s->recv = malloc(off_p - off_a + 1);
                if (s->recv) {
                    memcpy(s->recv, fonte + off_a, off_p - off_a);
                    s->recv[off_p - off_a] = '\0';
                    /* apara espaço da direita (o `.` pode vir depois de espaço) */
                    for (char *e = s->recv + strlen(s->recv); e > s->recv && (e[-1]==' '||e[-1]=='\t'); e--) e[-1] = '\0';
                    s->ctx = "membro";
                }
            }
        }
        /* Receptor LITERAL (`"a.b".up`, `[1,2].so`): não tem nome pra resolver,
         * mas tem tipo — e tipo tem método. O regex devolvia null aqui e o
         * editor não oferecia nada. */
        if (!s->recv && i >= 1) {
            switch (tl->tokens[i - 1].type) {
                case T_STR: case T_FSTRING: s->tipo = "str";  break;
                case T_BYTES:               s->tipo = "byte"; break;
                case T_INT:                 s->tipo = "int";  break;
                case T_FLO:                 s->tipo = "flo";  break;
                case T_BOOL:                s->tipo = "bool"; break;
                case T_RBRACK:              s->tipo = "list"; break;
                case T_RBRACE:              s->tipo = "dict"; break;
                default: break;
            }
            if (s->tipo) { s->ctx = "membro"; return; }
        }
        /* nem nome nem tipo: NADA a oferecer — nunca cair no topo depois de um ponto */
        if (!s->recv) s->ctx = "nenhum";
    } else if (i >= 0 && tl->tokens[i].type == T_AT) {
        s->ctx = "decorador";
    } else {
        /* `import x` / `from x import y` */
        for (int k = i; k >= 0 && tl->tokens[k].line == linha; k--) {
            const PSToken *t = &tl->tokens[k];
            if (t->type == T_KW && t->texto
                && (!strcmp(t->texto, "import") || !strcmp(t->texto, "from"))) {
                s->ctx = "import";
                break;
            }
        }
    }
}

static int cmd_contexto(const char *pos, const char *arquivo)
{
    int linha = 0, col = 0;
    if (!pos || sscanf(pos, "%d:%d", &linha, &col) != 2 || linha < 1 || col < 1) {
        printf("{\"contexto\":\"erro\",\"msg\":\"uso: jinga --contexto <linha>:<coluna> [arquivo" PS_EXT "]\"}\n");
        return 1;
    }
    size_t tam = 0;
    char *fonte = le_fonte_editor(arquivo, &tam);
    if (!fonte) {
        printf("{\"contexto\":\"erro\",\"msg\":");
        json_str(g_falha_leitura);
        printf("}\n");
        return 1;
    }
    /* com `--utf16` a posição CHEGA na conta do editor: converte pra caractere,
     * que é como o lexer conta */
    col = col_de_utf16(linha, col);

    /* lexer do EDITOR: o comentário vira token, e é assim que se sabe que o
     * cursor está dentro de um (antes ele sumia e o cursor caía no `topo`) */
    PSTokenList *tl = ps_lexer_tokenize_editor(fonte, tam);
    if (!tl) { free(fonte); printf("{\"contexto\":\"erro\",\"msg\":\"lexer falhou\"}\n"); return 1; }

    CtxCursor s;
    memset(&s, 0, sizeof(s));
    s.ctx = "topo";

    int resolvido = 0;
    int dentro = tok_no_cursor(tl, linha, col);
    if (dentro >= 0) {
        const PSToken *t = &tl->tokens[dentro];
        if (t->type == T_COMMENT) { s.ctx = "comentario"; resolvido = 1; }
        else if (t->type == T_FSTRING) {
            size_t ini = off_de_pos(fonte, tam, t->line, t->col);
            size_t fim = off_de_pos(fonte, tam, linha, col);
            char expr[512];
            s.ctx = "texto";
            if (fim > ini && fstring_interp(fonte, ini, fim, expr, sizeof(expr))) {
                size_t nexpr = strlen(expr);
                PSTokenList *sub = ps_lexer_tokenize(expr, nexpr);
                if (sub) {
                    int ccol = 1;
                    for (size_t k = 0; k < nexpr; k++)
                        if (((unsigned char)expr[k] & 0xC0) != 0x80) ccol++;
                    contexto_resolve(expr, nexpr, sub, 1, ccol, &s);
                    ps_lexer_free(sub);
                }
            }
            resolvido = 1;
        }
        else if (t->type == T_STR || t->type == T_BYTES) { s.ctx = "texto"; resolvido = 1; }
    }
    if (!resolvido) contexto_resolve(fonte, tam, tl, linha, col, &s);

    /* em que funct/classe o cursor está: vem da ÁRVORE, não dos tokens */
    char escopo[256] = "";
    {
        /* Com RECUPERACAO, como o `--check`: e o arquivo pela metade que o
         * editor manda pra ca. A tokenizacao sem recuperacao parava no erro
         * (`$`) e a lista ia pro parser sem olhar `ok`: `$` sozinho derrubava
         * o processo e `post(1 $ 2)` ficava a 100% de CPU. */
        PSTokenList *tp = NULL;
        PSParseResult *r = ps_parse_fonte(fonte, tam, 1, &tp);
        if (r) {
            if (r->programa) escopo_no(r->programa, linha, escopo, sizeof(escopo));
            ps_parse_free(r);
        }
        ps_lexer_free(tp);
    }

    printf("{\"contexto\":\"%s\"", s.ctx);
    jsonf("parcial", s.parcial);
    if (s.recv) jsonf("receptor", s.recv);
    if (s.tipo) jsonf("tipo", s.tipo);
    if (escopo[0]) jsonf("escopo", escopo);
    printf("}\n");

    free(s.recv);
    ps_lexer_free(tl);
    free(fonte);
    return 0;
}

/* -asLib nos argumentos? (força instalar/remover como lib) */
static int tem_flag(int argc, char **argv, int de, const char *flag)
{
    for (int i = de; i < argc; i++) if (!strcmp(argv[i], flag)) return 1;
    return 0;
}

/* O argumento é um SUBCOMANDO do `jinga` (e não o arquivo de um programa)? */
static int eh_subcomando(const char *a)
{
    static const char *S[] = { "build", "compile", "check", "tokens", "ast", "bytecode", "contexto",
                               "metadata", "help", "install", "uninstall", "list", "registry", "repl",
                               "//doc", NULL };
    for (int i = 0; S[i]; i++) if (!strcmp(a, S[i])) return 1;
    return 0;
}

int main(int argc, char **argv)
{
    /* Marca a base da pilha ANTES de tudo: é a referência da medição de folga
     * que impede a recursão de estourar (ver `ps_pilha_apertada`). Feito no
     * main porque aqui a pilha ainda está praticamente intocada. */
    ps_pilha_marca_processo();
    /* o que o sistema pede antes de tudo (no Windows: Winsock, console em
     * UTF-8 com cores; no Linux e no macOS, nada) */
    ps_so_inicia();
    if (!getcwd(g_cwd_partida, sizeof(g_cwd_partida))) g_cwd_partida[0] = '\0';
    /* o quadro do traceback é o MESMO pro erro que para o programa e pro que
     * só é avisado (o do `int funct` que devolveu 500) */
    ps_gancho_quadro = imprime_quadro;

    /* Executavel gerado por `-o`: o programa esta grudado neste binario. Roda
     * ele e ignora os subcomandos — quem chama um programa compilado espera o
     * PROGRAMA, não a CLI do pool. Os argumentos vão inteiros pro `sys.argv`. */
    {
        char meu[4096];
        if (ps_meu_caminho(meu, sizeof(meu)) == 0) {
            /* `--include:` roda o jinga.bin extraido no cache, com o
             * ld-linux e as .so embutidas. Pelo loader, /proc/self/exe é o
             * ld-linux, então o wrapper passa em JINGA_EXE_NOME o caminho do
             * executável gerado — de onde sai o payload e o nome do programa
             * (sys.argv[0], traceback, recarga). O env some logo aqui para
             * não vazar para filhos do programa. */
            char nome_env[4096] = "";
            const char *ev = getenv("JINGA_EXE_NOME");
            if (ev && ev[0]) {
                snprintf(nome_env, sizeof(nome_env), "%s", ev);
                unsetenv("JINGA_EXE_NOME");
            }
            size_t tam_emb = 0;
            int versao = 0;
            char *emb = ps_payload(meu, &tam_emb, NULL, &versao);
            /* Pelo ld-linux embutido, /proc/self/exe é o loader e o runtime
             * extraído chegou em argv[0] (o wrapper executa loader ... jinga.bin). */
            if (!emb && nome_env[0] && argv[0]) {
                emb = ps_payload(argv[0], &tam_emb, NULL, &versao);
                /* o executável que o usuário rodou é o wrapper, não o loader
                 * nem o jinga.bin do cache: sys.executable e a recarga usam ele */
                if (emb) ps_def_meu_executavel(nome_env);
            }
            if (emb) {
                PSErroExec ee;
                ps_set_argv(argc - 1, argv + 1);
                if (!nome_env[0]) snprintf(nome_env, sizeof(nome_env), "%s", meu);
                const char *nome_exe = nome_env;
                /* `meu` segue sendo o nome do programa (sys.argv[0], recarga
                 * do jinker); a pasta do script, os modulos e o quadro do
                 * traceback vem do que foi embutido — o traceback dizia
                 * "em psp-pool, linha 6" e mostrava a linha 6 do ELF. */
                const char *origem = nome_exe, *fonte = emb;
                size_t tam = tam_emb;
                char main_textual[1024] = "";
                if (versao == 2) {
                    if (emb_carrega(emb, tam_emb, main_textual, sizeof(main_textual), &fonte, &tam) != 0) {
                        fprintf(stderr, "jinga: o programa embutido neste executavel esta corrompido\n");
                        free(emb);
                        return 70;
                    }
                    origem = main_textual;
                } else {
                    /* v1 (gerado antes): um fonte so, com a pasta do ELF como
                     * raiz, como sempre foi; o quadro le o embutido */
                    ps_emb_poe(nome_exe, nome_exe, emb, tam_emb);
                }
                int rc = ps_roda_fonte(fonte, tam, nome_exe, &ee);
                free(emb);
                if (rc != 0) return reporta(&ee, origem);
                return 0;
            }
        }
    }

    if (argc < 2) { ajuda(); return 0; }

    /* `--utf16` (linha e coluna contadas como o protocolo do editor conta) e
     * `--sem-jit` (desliga o código de máquina, o mesmo que JINGA_JIT=0) saem
     * do argv aqui, pra cada comando não ter que tratá-los. Mas o que vem
     * DEPOIS do programa é dele (`sys.argv`): `jinga p.pr x --sem-jit`
     * entregava ['p.pr', 'x']. Valem antes do programa, e em qualquer posição
     * nos comandos que não rodam programa (os de editor, o `build`). */
    int ate = argc;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "--utf16") || !strcmp(argv[i], "--sem-jit")) continue;
        if (!strcmp(argv[i], "-e")) ate = i + 2;                         /* o código */
        else if (!strcmp(argv[i], "--debug") || !strcmp(argv[i], "debug")) ate = i + 3;  /* porta, arquivo */
        else if (argv[i][0] != '-' && !eh_subcomando(argv[i])) ate = i + 1;           /* o arquivo */
        break;
    }
    if (ate > argc) ate = argc;
    for (int i = 1; i < ate; i++) {
        int utf16 = !strcmp(argv[i], "--utf16"), semjit = !strcmp(argv[i], "--sem-jit");
        if (!utf16 && !semjit) continue;
        if (utf16) g_utf16 = 1;
        else setenv("JINGA_JIT", "0", 1);
        for (int k = i; k + 1 < argc; k++) argv[k] = argv[k + 1];
        argc--; ate--;
        i--;
    }

    const char *cmd = argv[1];

    if (!strcmp(cmd, "--version") || !strcmp(cmd, "-V") || !strcmp(cmd, "-v")) {
        printf("Jinga %s [PSVM] (%s) Runtime standalone\n", PS_VERSAO, PS_BUILD_DATA);
        return 0;
    }
    if (!strcmp(cmd, "--help") || !strcmp(cmd, "-h") || !strcmp(cmd, "help")) {
        ajuda();
        return 0;
    }
    if (!strcmp(cmd, "//doc")) {
        printf("Especificacao da Jinga (%s):\n  %s\n", PS_VERSAO, SPEC_URL);
        return 0;
    }
    if (!strcmp(cmd, "--check") || !strcmp(cmd, "check")) {
        /* `--check arquivo.pr` confere o arquivo; `--check --path arquivo.pr`
         * confere o BUFFER do stdin como se ele fosse aquele arquivo. */
        if (argc >= 4 && (!strcmp(argv[2], "--path") || !strcmp(argv[2], "path")))
            return cmd_check(NULL, argv[3]);
        if (argc == 3 && (!strcmp(argv[2], "--path") || !strcmp(argv[2], "path"))) {
            fprintf(stderr, "uso: jinga --check --path <caminho" PS_EXT ">  (o fonte vem da entrada padrao)\n");
            return 64;
        }
        /* vários arquivos: confere todos, um JSON por linha; o código de
         * saída diz se algum falhou */
        if (argc > 3) {
            int rc = 0;
            for (int i = 2; i < argc; i++) {
                g_check_arquivo = argv[i];
                if (cmd_check(argv[i], NULL) != 0) rc = CHECK_RC_FALHA;
            }
            g_check_arquivo = NULL;
            return rc;
        }
        return cmd_check(argc >= 3 ? argv[2] : NULL, NULL);
    }
    /* Os outros comandos de editor leem UM fonte: o arquivo a mais era
     * ignorado calado (e a resposta parecia ser dos dois). */
    if (!strcmp(cmd, "--tokens") || !strcmp(cmd, "tokens") || !strcmp(cmd, "--ast") || !strcmp(cmd, "ast")
            || !strcmp(cmd, "--bytecode") || !strcmp(cmd, "bytecode")) {
        if (argc > 3) {
            fprintf(stderr, "uso: jinga %s [arquivo" PS_EXT "]  (um arquivo por vez; sem arquivo, a entrada padrao)\n", cmd);
            return 64;
        }
    }
    if ((!strcmp(cmd, "--contexto") || !strcmp(cmd, "contexto")) && argc > 4) {
        fprintf(stderr, "uso: jinga --contexto <linha>:<coluna> [arquivo" PS_EXT "]  (um arquivo por vez)\n");
        return 64;
    }
    /* modelo de tipos direto do motor — o editor e a auditoria de doc leem
     * daqui em vez de introspectar a stdlib do interpretador */
    /* o editor pergunta o contexto do cursor pro LEXER, nao pra um regex */
    if (!strcmp(cmd, "--tokens") || !strcmp(cmd, "tokens"))
        return cmd_tokens(argc >= 3 ? argv[2] : NULL);
    if (!strcmp(cmd, "--ast") || !strcmp(cmd, "ast"))
        return cmd_ast(argc >= 3 ? argv[2] : NULL);
    if (!strcmp(cmd, "--bytecode") || !strcmp(cmd, "bytecode"))
        return cmd_bytecode(argc >= 3 ? argv[2] : NULL);
    if (!strcmp(cmd, "--contexto") || !strcmp(cmd, "contexto"))
        return cmd_contexto(argc >= 3 ? argv[2] : NULL, argc >= 4 ? argv[3] : NULL);
    if (!strcmp(cmd, "--metadata") || !strcmp(cmd, "metadata")) {
        ps_metadata_json(stdout);
        return 0;
    }
    /* Depurador: `jinga --debug <porta> arquivo.pr`. O motor escuta DAP na porta
     * e o editor conecta — é a extensão do VS Code quem escolhe a porta livre e
     * passa aqui. Ver docs/debugger.md. */
    if (!strcmp(cmd, "--debug") || !strcmp(cmd, "debug")) {
        if (argc < 4) {
            fprintf(stderr, "uso: jinga --debug <porta> <arquivo.pr>\n");
            return 64;
        }
        char *fim = NULL;
        long porta = strtol(argv[2], &fim, 10);
        if (fim == argv[2] || *fim || porta < 1 || porta > 65535) {
            fprintf(stderr, "jinga --debug: porta invalida: %s\n", argv[2]);
            return 64;
        }
        ps_debug_porta((int)porta);
        /* Consome o `--debug <porta>` e deixa a linha como se o usuário tivesse
         * escrito `jinga arquivo.pr <args>`: o arquivo volta pra argv[1] e os
         * argumentos dele continuam depois, senão o `sys.argv` do programa
         * receberia o próprio nome do arquivo como primeiro argumento. */
        for (int k = 1; k + 2 < argc; k++) argv[k] = argv[k + 2];
        argc -= 2;
        cmd = argv[1];
    }
    if (!strcmp(cmd, "build")) return cmd_build();
    if (!strcmp(cmd, "compile")) {
        const char *arq = NULL, *saida = NULL;
        char **incluir = NULL; int nincluir = 0, capincl = 0, erro_uso = 0;
        for (int i = 2; i < argc && !erro_uso; i++) {
            if (!strncmp(argv[i], "--include:", 10)) {
                if (ps_incluir_poe(argv[i] + 10, &incluir, &nincluir, &capincl) != 0) erro_uso = 1;
            } else if (!strcmp(argv[i], "-o") && !saida && i + 1 < argc) {
                saida = argv[++i];
            } else if (!arq) {
                arq = argv[i];
            } else {
                erro_uso = 1;
            }
        }
        if (erro_uso || !arq || !saida) {
            fprintf(stderr, "uso: jinga compile <arquivo.pr> -o <saida> [--include:lib.so[:outra.so]...]\n");
            ps_incluir_solta(incluir, nincluir);
            return 64;
        }
        int rc = cmd_compila(arq, saida, incluir, nincluir);
        ps_incluir_solta(incluir, nincluir);
        return rc;
    }
    /* ── pacotes (só .pr: lib/comando) ──────────────────────────────── */
    if (!strcmp(cmd, "install")) {
        if (argc < 3) { fprintf(stderr, "uso: jpkg install <arquivo.pr | nome> [-asLib]\n"); return 1; }
        int modo = tem_flag(argc, argv, 3, "-asLib") ? PS_PKG_LIB : PS_PKG_AUTO;
        return ps_pkg_install(argv[2], modo);
    }
    if (!strcmp(cmd, "uninstall")) {
        if (argc < 3) { fprintf(stderr, "uso: jpkg uninstall <nome> [-asLib]\n"); return 1; }
        int cat = tem_flag(argc, argv, 3, "-asLib") ? PS_PKG_LIB : PS_PKG_AUTO;
        return ps_pkg_uninstall(argv[2], cat);
    }
    if (!strcmp(cmd, "list")) return ps_pkg_list();
    if (!strcmp(cmd, "registry")) return ps_pkg_registry(argc - 2, argv + 2);
    if (!strcmp(cmd, "repl")) {
        fprintf(stderr,
            "jinga: o REPL interativo ainda nao esta no binario C "
            "(precisa de estado persistente na VM).\n"
            "      Por enquanto: `jinga arquivo.pr` ou `jinga -e \"<codigo>\"`.\n");
        return 64;
    }

    PSErroExec e;

    if (!strcmp(cmd, "-e")) {
        if (argc < 3) { ajuda(); return 64; }
        /* os argumentos depois do código são do programa: `sys.argv` é
         * ['__main__', a, b] (eles sumiam calados) */
        ps_set_argv(argc - 3, argv + 3);
        if (ps_roda_fonte(argv[2], strlen(argv[2]), NULL, &e) != 0)
            return reporta(&e, "<-e>");
        return 0;
    }

    /* `jinga -o saida [--include:lib.so[:outra.so]] programa.pr` — gera o
     * executavel. O `-o` DEPOIS do arquivo vai pro programa, como no Python
     * (`sys.argv`); o `--include:` aqui vale antes ou depois do arquivo, do
     * mesmo jeito que o `compile` aceita. */
    if (!strcmp(cmd, "-o")) {
        const char *saida = NULL, *arq = NULL;
        char **incluir = NULL; int nincluir = 0, capincl = 0, erro_uso = 0;
        for (int i = 2; i < argc && !erro_uso; i++) {
            if (!strncmp(argv[i], "--include:", 10)) {
                if (ps_incluir_poe(argv[i] + 10, &incluir, &nincluir, &capincl) != 0) erro_uso = 1;
            } else if (!saida) {
                saida = argv[i];
            } else if (!arq) {
                arq = argv[i];
            } else {
                erro_uso = 1;
            }
        }
        if (erro_uso || !arq) {
            fprintf(stderr, "uso: jinga -o <saida> [--include:lib.so[:outra.so]] <arquivo.pr>\n");
            ps_incluir_solta(incluir, nincluir);
            return 64;
        }
        int rc = cmd_compila(arq, saida, incluir, nincluir);
        ps_incluir_solta(incluir, nincluir);
        return rc;
    }
    if (!strncmp(cmd, "--include:", 10)) {
        fprintf(stderr, "jinga: --include: so vale com -o ou compile (ex.: jinga -o saida --include:lib.so arquivo.pr)\n");
        return 64;
    }

    /* Opção que não existe (`--chek`, `-c`): virava nome de arquivo, e saía
     * "nao consegui abrir '--chek'". A dica é a regra do "Did you mean" da
     * linguagem, entre as opções que existem. */
    if (cmd[0] == '-' && cmd[1]) {
        static const char *OPCOES[] = {
            "--check", "--contexto", "--tokens", "--ast", "--bytecode", "--metadata", "--debug",
            "--sem-jit", "--utf16", "--version", "--help", "-e", "-h", "-v", "-V",
        };
        const char *d = ps_sugere_nome(cmd, OPCOES, (int)(sizeof(OPCOES) / sizeof(OPCOES[0])));
        if (d) fprintf(stderr, "jinga: opcao desconhecida '%s'. Did you mean: '%s'?\n", cmd, d);
        else fprintf(stderr, "jinga: opcao desconhecida '%s' (as opcoes estao em jinga --help)\n", cmd);
        return 64;
    }

    /* tudo depois do arquivo é do usuário — é o que o `sys.argv` devolve */
    ps_set_argv(argc - 2, argv + 2);

    size_t tam = 0;
    char *fonte = le_arquivo(cmd, &tam);
    if (!fonte) return 66;
    int rc = ps_roda_fonte(fonte, tam, cmd, &e);
    free(fonte);
    if (rc != 0) return reporta(&e, cmd);
    return 0;
}
