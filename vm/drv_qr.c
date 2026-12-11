/*
 * vm/drv_qr.c — o driver do módulo `qrcode`.
 *
 * Fase 3a do PLANO-VM-MODULAR.md: este código morava em `jinga_vm.c` (bloco
 * `── módulo qrcode`) e veio pra cá como MOVIMENTO — nenhuma linha de lógica
 * mudou. O que mudou é só o nome que atravessa a fronteira: `static` dentro
 * do TU virou `ps_vm_*` (erro, alocadores de bytes/PoolFile), declarado em
 * `jinga_vm_interno.h`, porque agora outro arquivo os chama. Os auxiliares
 * (`qr_*`, `met_qr_*`) continuam `static` aqui: ninguém de fora os chama.
 *
 * `MOD_QRCODE` é a exceção: o GET_MEMBER do núcleo consulta a tabela de
 * membros do módulo, então ela atravessa com nome próprio, sem `static`.
 *
 * Uma sub-fase por PR (regra 5 do plano): este arquivo move SÓ o qrcode.
 */
#include "jinga_vm_interno.h"
#include <errno.h>
#include <sys/stat.h>
#include "h_qr.h"

/* Os nomes do núcleo, com os nomes da fronteira: as macros moram no
 * jinga_vm_interno.h e aqui só ganham o apelido curto que o bloco movido usa. */
#define MERRO   PS_VM_BERRO
#define BERRO   PS_VM_BERRO
#define ARGS_MET PS_VM_ARGS_MET
#define INTEIRO_OU_ERRO PS_VM_INTEIRO_OU_ERRO
/* `CAMINHO_SEM_NUL`/`junta_caminho`/`grava_e_fecha`: o núcleo as chama como
 * macros locais; o driver usa as funções homônimas da fronteira. */
#define CAMINHO_SEM_NUL(vm, s, oque) ps_vm_sem_byte_nulo((vm), (s), (oque), "nome de arquivo")
/* ── módulo qrcode ──────────────────────────────────────────────────────── */
/* Encoder próprio (libqr.c), byte mode. Os modos numérico/alfanumérico do
 * padrão dariam um QR um pouco menor pra dígitos/maiúsculas; o byte mode é
 * sempre válido e escaneável, só não é o mais compacto. */

/* extrai nivel 'L'/'M'/'Q'/'H' de um arg opcional; default 'L' */
static char qr_nivel_arg(Value v)
{
    if (EH_STRING(v) && COMO_STRING(v)->len >= 1) {
        char c = COMO_STRING(v)->chars[0];
        if (c >= 'a' && c <= 'z') c -= 32;
        if (c == 'L' || c == 'M' || c == 'Q' || c == 'H') return c;
    }
    return 'L';
}

/* extensão a partir do nome ("meu.png" -> ".png") */
static void qr_ext_de(const char *nome, char *out, size_t cap)
{
    const char *p = strrchr(nome, '.');
    if (p) snprintf(out, cap, "%s", p);
    else snprintf(out, cap, ".png");
}

static PSQRFile *novo_qrfile(VM *vm, const char *nome, const unsigned char *png, size_t n)
{
    PSString *b = ps_vm_novo_bytes(vm, (const char *)png, (int)n);
    if (!b) return NULL;
    Value bv = MK_OBJ(b);
    if (ps_vm_fixa_raiz(vm, bv) != 0) return NULL;
    PSQRFile *q = calloc(1, sizeof(PSQRFile));
    if (!q) { vm->sp--; return NULL; }
    q->obj.type = OBJ_QRFILE; q->obj.marked = 0;
    q->obj.next = vm->objetos; vm->objetos = (Obj *)q;
    q->nome = strdup(nome);
    char ext[64]; qr_ext_de(nome, ext, sizeof(ext));
    q->ext = strdup(ext);
    q->conteudo = bv;
    q->tamanho = (int64_t)n;
    vm->alocado += sizeof(PSQRFile);
    vm->sp--;
    return q;
}

/* grava bytes num caminho; se for pasta, usa `nome` */
static int qr_salva_em(VM *vm, const char *destino, const char *nome,
                       const unsigned char *dados, size_t n, char *caminho, size_t cap)
{
    struct stat st;
    int pasta = (strcmp(destino, ".") == 0 || strcmp(destino, "..") == 0
                 || ps_termina_em_sep(destino)
                 || (stat(destino, &st) == 0 && S_ISDIR(st.st_mode)));
    /* -2 = caminho longo demais, com o erro do sistema já posto (cortado, o
     * PNG iria pra OUTRO arquivo) */
    if (ps_vm_junta_caminho(caminho, cap, destino, pasta ? nome : NULL) != 0) {
        ps_vm_erro_sistema(vm, ENAMETOOLONG, destino, NULL);
        return -2;
    }
    /* NÃO cria a pasta pai: o QRPoolFile.save/gen do interpretador também não,
     * e erram se o diretório não existe — alinhar com a autoridade */
    FILE *f = fopen(caminho, "wb");
    if (!f) return -1;
    return ps_vm_grava_e_fecha(f, dados, (size_t)n);
}

/* ── QRFile (gen sem save) ──────────────────────────────────────────────── */
int ps_qr_met_qrf_bytes(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "bytes", 0, 0, n);
    *out = COMO_QRFILE(alvo)->conteudo;
    return 0;
}
int ps_qr_met_qrf_save(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "save", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "save() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    if (CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o caminho") != 0) return -1;
    PSQRFile *q = COMO_QRFILE(alvo);
    PSString *b = EH_BYTES(q->conteudo) ? COMO_BYTES(q->conteudo) : NULL;
    char caminho[PS_CAMINHO_MAX];
    int ok = qr_salva_em(vm, COMO_STRING(args[0])->chars, q->nome,
                         b ? (const unsigned char *)b->chars : NULL, b ? (size_t)b->len : 0,
                         caminho, sizeof(caminho));
    if (ok == -2) return -1;
    if (ok != 0) return ps_vm_erro_salvar(vm, caminho);
    *out = alvo;                 /* QRPoolFile.save devolve self */
    return 0;
}

/* ── núcleo: dados -> PNG ───────────────────────────────────────────────── */
static int qr_gera_png(VM *vm, const char *dados, int ndados, char nivel,
                       int box, int border, const char *cor, const char *fundo,
                       int tw, int th, unsigned char **png, size_t *npng)
{
    uint8_t *grid; int dim; char erro[256];
    if (ps_qr_matriz(dados, ndados, nivel, &grid, &dim, erro, sizeof(erro)) != 0) {
        snprintf(vm->erro, sizeof(vm->erro), "Erro ao gerar QR Code: %.200s", erro);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "RuntimeError");
        return -1;
    }
    int rc = ps_qr_png(grid, dim, box, border, cor, fundo, tw, th, png, npng, erro, sizeof(erro));
    free(grid);
    if (rc != 0) {
        snprintf(vm->erro, sizeof(vm->erro), "Erro ao gerar QR Code: %.200s", erro);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "RuntimeError");
        return -1;
    }
    return 0;
}

/* texto do dado: str direto; dict/list vira JSON (como o add_data do wrapper) */
static int qr_dado_texto(VM *vm, Value v, char **out, int *nout, int *livre)
{
    *livre = 0;
    if (EH_STRING(v) || EH_BYTES(v)) { *out = COMO_STRING(v)->chars; *nout = COMO_STRING(v)->len; return 0; }
    if (EH_DICT(v) || EH_LIST(v) || EH_TUPLA(v)) {
        SBuf jb = {0};
        if (json_escreve(vm, &jb, &v, 0, 0) != 0) { free(jb.b); return -1; }
        *out = jb.b; *nout = jb.n; *livre = 1; return 0;
    }
    TxtBuf t = {0};
    if (ps_vm_valor_para_texto(&t, &v, 0) != 0) { free(t.b); return -1; }
    *out = t.b; *nout = t.n; *livre = 1;
    return 0;
}

static int mod_qr_gen(VM *vm, Value *args, int n, Value *out)
{
    if (n < 1) return ps_vm_erro_aridade(vm, "gen", 1, 99, n);
    /* gen(data, save=, size=10, border=4, color="black", bg="white", name=,
     *     error_correction="L", qr32=) — posicional/nomeado */
    const char *save = (n > 1 && EH_STRING(args[1])) ? COMO_STRING(args[1])->chars : NULL;
    int size   = (n > 2 && args[2].t == V_INT) ? (int)args[2].as.i : 10;
    int border = (n > 3 && args[3].t == V_INT) ? (int)args[3].as.i : 4;
    const char *cor   = (n > 4 && EH_STRING(args[4])) ? COMO_STRING(args[4])->chars : "black";
    const char *fundo = (n > 5 && EH_STRING(args[5])) ? COMO_STRING(args[5])->chars : "white";
    const char *nome  = (n > 6 && EH_STRING(args[6])) ? COMO_STRING(args[6])->chars : "qrcode.png";
    if (save && CAMINHO_SEM_NUL(vm, COMO_STRING(args[1]), "o caminho do save=") != 0) return -1;
    if (n > 6 && EH_STRING(args[6]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[6]), "o nome") != 0) return -1;
    char nivel = (n > 7) ? qr_nivel_arg(args[7]) : 'L';
    int tw = 0, th = 0;
    if (n > 8 && EH_SEQ(args[8]) && COMO_LIST(args[8])->len == 2) {
        PSList *l = COMO_LIST(args[8]);
        if (l->itens[0].t == V_INT) tw = (int)l->itens[0].as.i;
        if (l->itens[1].t == V_INT) th = (int)l->itens[1].as.i;
    }

    char *dados; int nd, livre;
    if (qr_dado_texto(vm, args[0], &dados, &nd, &livre) != 0) BERRO(vm, "MemoryError", "sem memoria");
    unsigned char *png; size_t npng;
    int rc = qr_gera_png(vm, dados, nd, nivel, size, border, cor, fundo, tw, th, &png, &npng);
    if (livre) free(dados);
    if (rc != 0) return -1;

    if (save) {
        char caminho[PS_CAMINHO_MAX];
        int ok = qr_salva_em(vm, save, nome, png, npng, caminho, sizeof(caminho));
        free(png);
        if (ok == -2) return -1;
        if (ok != 0) return ps_vm_erro_salvar(vm, caminho);
        PSPoolFile *pf = ps_vm_novo_poolfile(vm, caminho);   /* com save= devolve PoolFile */
        if (!pf) return ps_vm_erro_sistema(vm, errno, caminho, NULL);   /* o errno diz o motivo */
        *out = MK_OBJ(pf);
        return 0;
    }
    PSQRFile *q = novo_qrfile(vm, nome, png, npng);
    free(png);
    if (!q) BERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(q);
    return 0;
}

/* ── QRImage (retorno de make/make_image) ───────────────────────────────── */
/* Guarda os parâmetros e regenera o PNG sob demanda: `resize` só troca o
 * alvo tw/th (o PIL faz NEAREST; o ps_qr_png escala igual), e `save`/
 * `to_file` produzem os bytes na hora. */
static PSQRImage *novo_qrimage(VM *vm, const char *dados, int nd, char nivel,
                               int box, int border, const char *cor,
                               const char *fundo, const char *nome)
{
    PSQRImage *q = calloc(1, sizeof(PSQRImage));
    if (!q) return NULL;
    q->obj.type = OBJ_QRIMAGE; q->obj.marked = 0;
    q->obj.next = vm->objetos; vm->objetos = (Obj *)q;
    q->dados = malloc((size_t)nd + 1);
    if (q->dados) { memcpy(q->dados, dados, (size_t)nd); q->dados[nd] = '\0'; }
    q->ndados = nd;
    q->nivel = nivel; q->box = box; q->border = border;
    q->cor = strdup(cor); q->fundo = strdup(fundo); q->nome = strdup(nome);
    q->tw = 0; q->th = 0;
    vm->alocado += sizeof(PSQRImage);
    return q;
}
static int qri_png(VM *vm, PSQRImage *q, unsigned char **png, size_t *npng)
{
    return qr_gera_png(vm, q->dados ? q->dados : "", q->ndados, q->nivel,
                       q->box, q->border, q->cor, q->fundo, q->tw, q->th, png, npng);
}
static int met_qri_save(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "save", 1);
    if (!EH_STRING(args[0])) MERRO(vm, "TypeError", "save() argument 1 must be str, not %s",
                                  ps_vm_nome_do_tipo_valor(args[0]));
    if (CAMINHO_SEM_NUL(vm, COMO_STRING(args[0]), "o caminho") != 0) return -1;
    PSQRImage *q = COMO_QRIMAGE(alvo);
    unsigned char *png; size_t npng;
    if (qri_png(vm, q, &png, &npng) != 0) return -1;
    char caminho[PS_CAMINHO_MAX];
    int ok = qr_salva_em(vm, COMO_STRING(args[0])->chars, q->nome, png, npng,
                         caminho, sizeof(caminho));
    free(png);
    if (ok == -2) return -1;
    if (ok != 0) return ps_vm_erro_salvar(vm, caminho);
    *out = alvo;   /* QRImage.save devolve self */
    return 0;
}
static int met_qri_resize(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "resize", 2);
    int64_t lado[2];
    for (int k = 0; k < 2; k++) {
        INTEIRO_OU_ERRO(vm, args[k], lado[k]);
        /* largura e altura da imagem em pixels: o `(int)` cortava o número
         * e a imagem saía com outro tamanho */
        if (lado[k] < 1 || lado[k] > 65535)
            MERRO(vm, "ValueError", "resize(): argument %d fora da faixa 1..65535: %lld", k + 1, (long long)lado[k]);
    }
    PSQRImage *q = COMO_QRIMAGE(alvo);
    q->tw = (int)lado[0];
    q->th = (int)lado[1];
    *out = alvo;
    return 0;
}
static int met_qri_to_file(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)args;
    if (n != 0) return ps_vm_erro_aridade(vm, "to_file", 0, 0, n);
    PSQRImage *q = COMO_QRIMAGE(alvo);
    unsigned char *png; size_t npng;
    if (qri_png(vm, q, &png, &npng) != 0) return -1;
    PSQRFile *f = novo_qrfile(vm, q->nome, png, npng);
    free(png);
    if (!f) MERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(f);
    return 0;
}

/* ── qrcode.QRCode — o builder ──────────────────────────────────────────── */
static int mod_qr_QRCode(VM *vm, Value *args, int n, Value *out)
{
    /* QRCode(version=Null, error_correction="L", box_size=10, border=4) —
     * `version` é aceito e ignorado (fit=True re-seleciona sempre) */
    (void)args;
    PSQRBuild *b = calloc(1, sizeof(PSQRBuild));
    if (!b) BERRO(vm, "MemoryError", "sem memoria");
    b->obj.type = OBJ_QRBUILD; b->obj.marked = 0;
    b->obj.next = vm->objetos; vm->objetos = (Obj *)b;
    b->dados = NULL; b->ndados = 0;
    b->nivel = (n > 1) ? qr_nivel_arg(args[1]) : 'L';
    b->box    = (n > 2 && args[2].t == V_INT) ? (int)args[2].as.i : 10;
    b->border = (n > 3 && args[3].t == V_INT) ? (int)args[3].as.i : 4;
    vm->alocado += sizeof(PSQRBuild);
    *out = MK_OBJ(b);
    return 0;
}
static int met_qrb_add_data(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    ARGS_MET(vm, "add_data", 1);
    PSQRBuild *b = COMO_QRBUILD(alvo);
    char *txt; int nt, livre;
    if (qr_dado_texto(vm, args[0], &txt, &nt, &livre) != 0)
        MERRO(vm, "MemoryError", "sem memoria");
    char *nd = realloc(b->dados, (size_t)b->ndados + (size_t)nt + 1);
    if (!nd) { if (livre) free(txt); MERRO(vm, "MemoryError", "sem memoria"); }
    memcpy(nd + b->ndados, txt, (size_t)nt);
    b->dados = nd;
    b->ndados += nt;
    b->dados[b->ndados] = '\0';
    if (livre) free(txt);
    *out = MK_NULL();
    return 0;
}
static int met_qrb_make(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    /* valida que os dados cabem em algum QR — o wrapper delega pra lib, que
     * erra aqui se estourar a versão 40 */
    (void)args; (void)n;
    PSQRBuild *b = COMO_QRBUILD(alvo);
    uint8_t *grid; int dim; char erro[256];
    if (ps_qr_matriz(b->dados ? b->dados : "", b->ndados, b->nivel,
                     &grid, &dim, erro, sizeof(erro)) != 0)
        MERRO(vm, "RuntimeError", "Erro ao gerar QR Code: %.200s", erro);
    free(grid);
    *out = MK_NULL();
    return 0;
}
static int met_qrb_make_image(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    PSQRBuild *b = COMO_QRBUILD(alvo);
    const char *cor   = (n > 0 && EH_STRING(args[0])) ? COMO_STRING(args[0])->chars : "black";
    const char *fundo = (n > 1 && EH_STRING(args[1])) ? COMO_STRING(args[1])->chars : "white";
    const char *nome  = (n > 2 && EH_STRING(args[2])) ? COMO_STRING(args[2])->chars : "qrcode.png";
    if (n > 2 && EH_STRING(args[2]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[2]), "o nome") != 0) return -1;
    PSQRImage *q = novo_qrimage(vm, b->dados ? b->dados : "", b->ndados,
                                b->nivel, b->box, b->border, cor, fundo, nome);
    if (!q) MERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(q);
    return 0;
}
static int met_qrb_clear(VM *vm, Value alvo, Value *args, int n, Value *out)
{
    (void)vm; (void)args; (void)n;
    PSQRBuild *b = COMO_QRBUILD(alvo);
    free(b->dados);
    b->dados = NULL; b->ndados = 0;
    *out = MK_NULL();
    return 0;
}

/* make(data, ...) — devolve QRImage (save/resize/to_file),
 * como o wrapper. */
static int mod_qr_make(VM *vm, Value *args, int n, Value *out)
{
    if (n < 1) return ps_vm_erro_aridade(vm, "make", 1, 99, n);
    char nivel = (n > 1) ? qr_nivel_arg(args[1]) : 'L';
    int box   = (n > 2 && args[2].t == V_INT) ? (int)args[2].as.i : 10;
    int border= (n > 3 && args[3].t == V_INT) ? (int)args[3].as.i : 4;
    const char *cor   = (n > 4 && EH_STRING(args[4])) ? COMO_STRING(args[4])->chars : "black";
    const char *fundo = (n > 5 && EH_STRING(args[5])) ? COMO_STRING(args[5])->chars : "white";
    const char *nome  = (n > 6 && EH_STRING(args[6])) ? COMO_STRING(args[6])->chars : "qrcode.png";
    if (n > 6 && EH_STRING(args[6]) && CAMINHO_SEM_NUL(vm, COMO_STRING(args[6]), "o nome") != 0) return -1;
    char *dados; int nd, livre;
    if (qr_dado_texto(vm, args[0], &dados, &nd, &livre) != 0) BERRO(vm, "MemoryError", "sem memoria");
    /* valida os dados agora (o make(fit=True) do wrapper erra neste ponto) */
    uint8_t *grid; int dim; char erro[256];
    if (ps_qr_matriz(dados, nd, nivel, &grid, &dim, erro, sizeof(erro)) != 0) {
        if (livre) free(dados);
        BERRO(vm, "RuntimeError", "Erro ao gerar QR Code: %.200s", erro);
    }
    free(grid);
    PSQRImage *q = novo_qrimage(vm, dados, nd, nivel, box, border, cor, fundo, nome);
    if (livre) free(dados);
    if (!q) BERRO(vm, "MemoryError", "sem memoria");
    *out = MK_OBJ(q);
    return 0;
}

#define QR_PARAMS_GEN "data,save=Null,size=Null,border=Null,color=Null,bg=Null,name=Null,error_correction=Null,qr32=Null"
#define QR_PARAMS_MAKE "data,error_correction=Null,box_size=Null,border=Null,fill_color=Null,back_color=Null,name=Null"
static int mod_qr_ecl(VM *v,Value*a,int n,Value*o){(void)a;(void)n;return ps_vm_devolve_texto(v,o,"L",1);}
static int mod_qr_ecm(VM *v,Value*a,int n,Value*o){(void)a;(void)n;return ps_vm_devolve_texto(v,o,"M",1);}
static int mod_qr_ecq(VM *v,Value*a,int n,Value*o){(void)a;(void)n;return ps_vm_devolve_texto(v,o,"Q",1);}
static int mod_qr_ech(VM *v,Value*a,int n,Value*o){(void)a;(void)n;return ps_vm_devolve_texto(v,o,"H",1);}


/* As tabelas de métodos do QRBUILD/QRIMAGE — movidas junto dos corpos. */
static int met_qrb_add_data(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_qrb_make(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_qrb_make_image(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_qrb_clear(VM *vm, Value alvo, Value *args, int n, Value *out);
const MetodoNat METODOS_QRBUILD[] = {
    { "add_data", met_qrb_add_data, "data" },
    { "make", met_qrb_make, "fit=Null" },
    { "make_image", met_qrb_make_image, "fill_color=Null,back_color=Null,name=Null" },
    { "clear", met_qrb_clear, NULL },
};
static int met_qri_save(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_qri_resize(VM *vm, Value alvo, Value *args, int n, Value *out);
static int met_qri_to_file(VM *vm, Value alvo, Value *args, int n, Value *out);
const MetodoNat METODOS_QRIMAGE[] = {
    { "save", met_qri_save, "path" },
    { "resize", met_qri_resize, "width,height" },
    { "to_file", met_qri_to_file, NULL },
};

const MembroMod MOD_QRCODE[] = {
    { "gen", mod_qr_gen, 0, QR_PARAMS_GEN },
    { "make", mod_qr_make, 0, QR_PARAMS_MAKE },
    { "QRCode", mod_qr_QRCode, 0, "version=Null,error_correction=Null,box_size=Null,border=Null" },
    { "ERROR_CORRECT_L", mod_qr_ecl, 1, NULL },
    { "ERROR_CORRECT_M", mod_qr_ecm, 1, NULL },
    { "ERROR_CORRECT_Q", mod_qr_ecq, 1, NULL },
    { "ERROR_CORRECT_H", mod_qr_ech, 1, NULL },
};


