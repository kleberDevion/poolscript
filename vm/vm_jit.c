/*
 * vm/vm_jit.c — ponte de orquestração do JIT x86-64: compilação preguiçosa
 * dos protos, entrada/saída do código nativo e chamada direta entre nativos.
 *
 * Fase 7 do PLANO-VM-MODULAR.md: este codigo morava em jinga_vm.c (incluido
 * via ps_jit_x64.h) e veio para ca como MOVIMENTO — nenhuma linha de logica
 * mudou. O codificador/gabaritos x64 continuam em ps_jit_x64.h; o dispatch
 * (L_uma/TAB_UMA/JIT_TENTA) fica no nucleo.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include "ps_win.h"
#include "jinga_vm_interno.h"
#include "ps_pilha.h"

#if defined(__GNUC__) && !defined(PS_SEM_GOTO)
#  define PS_GOTO 1
#endif

#if defined(PS_GOTO) && defined(__x86_64__) && !defined(PS_SEM_JIT)
#  define PS_JIT 1

/* A fronteira usa os nomes ps_vm_*; os corpos abaixo sao o movimento do
 * codigo que morava em ps_jit_x64.h, com os nomes curtos de antes. */
#define checa_param_tipos     ps_vm_checa_param_tipos
#define jit_compila_proto     ps_vm_jit_compila_proto
#define jit_roda              ps_vm_jit_roda
#define jit_solta             ps_vm_jit_solta

/* Os opcodes vem da mesma tabela do compilador e do nucleo. */
enum {
#define PS_OP(nome, num, texto, tira, deixa) OP_##nome = (num),
#include "ps_opcodes.def"
#undef PS_OP
    OP__ULTIMO
};

#include "ps_jit_x64.h"

/* um trecho executável por proto compilado; solto no `libera_vm` */
typedef struct JitTrecho {
    void  *mem;
    size_t tam;
    struct JitTrecho *prox;
} JitTrecho;

static int g_jit_ativo = -1;   /* -1 = ainda não leu o ambiente */
static int g_jit_log   = 0;
static int g_jit_falha = 0;

static int jit_ligado(void)
{
    if (g_jit_ativo < 0) {
        const char *e = getenv("JINGA_JIT");
        g_jit_ativo = !(e && e[0] == '0');
        g_jit_log   = getenv("JINGA_JIT_LOG") != NULL;
        g_jit_falha = getenv("JINGA_JIT_FALHA") != NULL;
    }
    return g_jit_ativo;
}

/* Compila o proto inteiro. 0 = compilou (p->nativo pronto); -1 = não (e
 * p->jit_estado = 2: não tenta de novo). Nunca aborta o programa. */
int jit_compila_proto(VM *vm, Proto *p)
{
    p->jit_estado = 2;
    if (!jit_ligado() || !p->code || p->ncode < 2) return -1;
    JitGen g;
    memset(&g, 0, sizeof(g));
    g.ninstr = p->ncode / 2;
    g.pos  = malloc(sizeof(int32_t) * (size_t)g.ninstr);
    g.ilha = calloc((size_t)g.ninstr, 1);
    if (!g.pos || !g.ilha) { free(g.pos); free(g.ilha); return -1; }
    JitBuf *j = &g.j;

    /* prólogo: salva os preservados, carrega o estado do frame. O `sub rsp`
     * alinha a pilha C em 16 pro `call` do jit_chama: 6 pushes + o retorno =
     * 56, mais 8. No Win64 são 8 pushes (rsi e rdi também) + o retorno = 72,
     * mais 8 de alinhamento e os 32 da sombra. */
    x_push(j, RBX); x_push(j, RBP); x_push(j, R12); x_push(j, R13); x_push(j, R14); x_push(j, R15);
    if (JIT_WIN64) { x_push(j, RSI); x_push(j, RDI); }
    x_sub_r64_imm8(j, RSP, JIT_WIN64 ? 40 : 8);
    x_mov_r64_r64(j, R12, ARG0);
    x_mov_r64_r64(j, R15, ARG1);
    x_mov_r64_mem(j, R13, R12, (int32_t)offsetof(VM, stack));
    x_mov_r64_mem(j, R14, R12, (int32_t)offsetof(VM, locals));
    x_mov_r32_mem(j, RAX, R15, (int32_t)offsetof(JitCtx, lbase));
    x_shl_r64(j, RAX, 4);
    x_add_r64_r64(j, R14, RAX);
    x_mov_r32_mem(j, RAX, R15, (int32_t)offsetof(JitCtx, sp));
    x_shl_r64(j, RAX, 4);
    x_mov_r64_r64(j, RBX, R13);
    x_add_r64_r64(j, RBX, RAX);
    x_jmp_r64(j, ARG2);                                 /* retoma onde o interpretador mandou */

    for (int32_t i = 0; i < g.ninstr && !j->falhou; i++) jg_instr(&g, p, i);
    x_ud2(j);                                           /* cair do fim é impossível: RETURN/HALT são ilhas */

    /* Sair pro interpretador e voltar custa uns 30 a 90 ciclos — o mesmo que
     * três a oito instruções interpretadas. Um proto em que mais de 15% das
     * instruções SEMPRE saem (membro de objeto, coleção, chamada) fica mais
     * lento em nativo do que interpretado: medido em `p.mais()` num laço,
     * 215 M ciclos contra 163 M. Esse fica com o interpretador. O que conta
     * é o que roda MUITO: quando o proto tem laço, a proporção é medida só
     * dentro dos laços (o `post()` do fim do script não decide nada); sem
     * laço, no proto inteiro. */
    {
        uint8_t *em_laco = calloc((size_t)g.ninstr, 1);
        int32_t n_laco = 0, ilhas_laco = 0;
        if (em_laco) {
            for (int32_t i = 0; i < g.ninstr; i++) {
                int32_t ip = i * 2, op = p->code[ip], alvo = p->code[ip + 1];
                if (op != OP_JUMP || alvo < 0 || alvo >= ip) continue;
                for (int32_t k = alvo / 2; k <= i; k++) em_laco[k] = 1;
            }
            for (int32_t i = 0; i < g.ninstr; i++) {
                if (!em_laco[i]) continue;
                n_laco++;
                if (g.ilha[i] == 2) ilhas_laco++;
            }
            free(em_laco);
        }
        if (n_laco > 0) { if (ilhas_laco * 100 > n_laco * 15) j->falhou = 1; }
        else if (g.ilhas_certas * 100 > g.ninstr * 15) j->falhou = 1;
    }

    /* saídas: ilha (publica o topo, eax = 1), return direto (publica o topo,
     * eax = 2) e propagação (NÃO publica: cx é do frame mais fundo; eax = 1) */
    size_t sai = j->n;
    x_mov_r64_r64(j, RAX, RBX);
    x_sub_r64_r64(j, RAX, R13);
    x_shr_r64(j, RAX, 4);
    x_mov_mem_r32(j, R15, (int32_t)offsetof(JitCtx, sp), RAX);
    x_mov_r32_imm32(j, RAX, JIT_ILHA);
    size_t epilogo = j->n;
    x_add_r64_imm8(j, RSP, JIT_WIN64 ? 40 : 8);
    if (JIT_WIN64) { x_pop(j, RDI); x_pop(j, RSI); }
    x_pop(j, R15); x_pop(j, R14); x_pop(j, R13); x_pop(j, R12); x_pop(j, RBP); x_pop(j, RBX);
    x_ret(j);
    size_t sai_ret = j->n;
    x_mov_r64_r64(j, RAX, RBX);
    x_sub_r64_r64(j, RAX, R13);
    x_shr_r64(j, RAX, 4);
    x_mov_mem_r32(j, R15, (int32_t)offsetof(JitCtx, sp), RAX);
    x_mov_r32_imm32(j, RAX, JIT_RET);
    {
        size_t f = x_jmp(j);
        int32_t rel = (int32_t)epilogo - (int32_t)(f + 4);
        j->b[f] = (uint8_t)rel; j->b[f + 1] = (uint8_t)(rel >> 8); j->b[f + 2] = (uint8_t)(rel >> 16); j->b[f + 3] = (uint8_t)(rel >> 24);
    }
    size_t propaga = j->n;
    x_mov_r32_imm32(j, RAX, JIT_ILHA);
    {
        size_t f = x_jmp(j);
        int32_t rel = (int32_t)epilogo - (int32_t)(f + 4);
        j->b[f] = (uint8_t)rel; j->b[f + 1] = (uint8_t)(rel >> 8); j->b[f + 2] = (uint8_t)(rel >> 16); j->b[f + 3] = (uint8_t)(rel >> 24);
    }

    /* as ilhas: anota o ip (já com o +2, como o interpretador conta) e sai */
    int32_t *ilha_pos = malloc(sizeof(int32_t) * (size_t)g.ninstr);
    if (!ilha_pos) j->falhou = 1;
    for (int32_t i = 0; i < g.ninstr && !j->falhou; i++) {
        ilha_pos[i] = -1;
        if (!g.ilha[i]) continue;
        ilha_pos[i] = (int32_t)j->n;
        x_mov_mem32_imm(j, R15, (int32_t)offsetof(JitCtx, ip), i * 2 + 2);
        jg_fix(&g, x_jmp(j), FIX_SAI, 0);
    }
    /* resolve os saltos */
    for (int k = 0; k < g.nfx && !j->falhou; k++) {
        size_t campo = g.fx[k].campo;
        int32_t alvo_off = g.fx[k].tipo == FIX_INSTR   ? g.pos[g.fx[k].alvo]
                         : g.fx[k].tipo == FIX_ILHA    ? ilha_pos[g.fx[k].alvo]
                         : g.fx[k].tipo == FIX_SAI_RET ? (int32_t)sai_ret
                         : g.fx[k].tipo == FIX_PROPAGA ? (int32_t)propaga
                         : (int32_t)sai;
        if (alvo_off < 0) { j->falhou = 1; break; }
        int32_t rel = alvo_off - (int32_t)(campo + 4);
        j->b[campo] = (uint8_t)rel; j->b[campo + 1] = (uint8_t)(rel >> 8);
        j->b[campo + 2] = (uint8_t)(rel >> 16); j->b[campo + 3] = (uint8_t)(rel >> 24);
    }
    free(ilha_pos);
    free(g.ilha);
    free(g.fx);
    if (j->falhou) { free(j->b); free(g.pos); return -1; }

    /* pra memória executável: RW, copia, RX (a camada de sistema faz; nunca
     * escrita e execução juntas). Recusa = segue interpretado. */
    size_t tam = 0;
    void *mem = g_jit_falha ? NULL : ps_mem_exec_nova(j->b, j->n, &tam);
    if (!mem) { free(j->b); free(g.pos); return -1; }
    JitTrecho *t = malloc(sizeof(*t));
    if (!t) { ps_mem_exec_solta(mem, tam); free(j->b); free(g.pos); return -1; }
    t->mem = mem; t->tam = tam; t->prox = vm->jit_trechos; vm->jit_trechos = t;
    if (g_jit_log)
        fprintf(stderr, "[jit] %s: %d instrucoes, %zu bytes\n",
                (p->nome && p->nome[0]) ? p->nome : "<module>", g.ninstr, j->n);
    free(j->b);
    p->nativo = mem;
    p->nativo_ip = g.pos;
    p->jit_estado = 1;
    return 0;
}

/* Roda o código de máquina do frame a partir de `*ip`; devolve o `sp` e
 * deixa em `*ip` a instrução em que o nativo parou (pra o interpretador
 * executá-la). Fora do laço da VM, e sem inline, de propósito: o bloco em
 * linha mudava a alocação de registradores do laço inteiro e o
 * interpretador ficava mais lento mesmo sem nativo nenhum. */
__attribute__((noinline)) JitCtx jit_roda(VM *vm, Proto *p, int fp, int lbase, int32_t sp,
                                                 int locals_top, int32_t ip, PSClosure *cl, int nargs)
{
    JitCtx cx;
    cx.fp = fp; cx.lbase = lbase; cx.sp = sp; cx.locals_top = locals_top; cx.ip = ip;
    cx.proto = (int32_t)(p - vm->protos); cx.nargs = nargs; cx.direto = 0; cx.cl = cl;
    ((JitFn)p->nativo)(vm, &cx, (const char *)p->nativo + p->nativo_ip[ip / 2]);
    cx.ip -= 2;                        /* a instrução em que parou, pro interpretador executar */
    return cx;
}

/* CALL de dentro do código nativo. Só o caso simples — o alvo é uma funct
 * (V_FUNC) com código nativo, sem gerador/async/@static, aridade exata, sem
 * padrão nem `*args`/`**kwarg` — e só dentro dos mesmos limites que o
 * interpretador confere; qualquer outra forma devolve 1 e o interpretador
 * refaz o CALL do zero, com as frases de sempre. Empilha o registro do
 * chamador exatamente como o `chama_proto`, liga os argumentos e entra no
 * chamado no MESMO cx (o do chamador fica guardado aqui, na pilha C).
 *   0 = o chamado devolveu: resultado no lugar do alvo, cx é o chamador;
 *   2 = o chamado saiu por uma ilha: cx é o frame mais fundo — o chamador
 *       nativo sai sem tocar nele e o interpretador o adota. */
static int jit_chama(VM *vm, JitCtx *cx, int n)
{
    /* A entrada de cada CALL é ponto seguro do GC (o `PONTO_SEGURO` do
     * interpretador). Chamando direto daqui, a recursão nativa nunca passava
     * por um: uma funct recursiva que aloca crescia sem coletar até o fim
     * (medido: `g(22)` alocando uma lista por chamada, 2118 page-faults com o
     * código de máquina contra 662 sem). Com a coleta devida, o CALL vira a
     * ilha e o interpretador coleta e chama. */
    if (vm->alocado > vm->proximo_gc) return 1;
    Value *stack = vm->stack;
    int32_t sp = cx->sp;
    Value alvo = stack[sp - n - 1];
    if (alvo.t != V_FUNC) return 1;
    Proto *np = &vm->protos[alvo.as.proto];
    if (np->eh_gerador || np->eh_async || np->eh_static || np->nparams != n
            || np->ndefaults != 0 || np->slot_vararg >= 0 || np->slot_kwarg >= 0
            || np->jit_estado == 2 || vm->dbg.ativo) return 1;
    if (np->jit_estado == 0 && jit_compila_proto(vm, np) != 0) return 1;
    if (cx->fp + 1 >= vm->frames_teto || cx->locals_top + np->nlocals >= vm->locals_teto
            || sp + np->pilha_max + 8 >= vm->stack_teto || ps_pilha_apertada()) return 1;
    if (np->param_cod && checa_param_tipos(vm, np, &stack[sp - n], n, 0) != 0) {
        /* tipo errado: quem levanta, com a frase e a posição, é o CALL do
         * interpretador ao refazer — o texto que a conferência deixou aqui
         * não pode sobrar pra confundir um erro seguinte */
        vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';
        return 1;
    }

    Frame *f = &vm->frames[cx->fp];
    f->proto = cx->proto; f->ip = cx->ip; f->locals_base = cx->lbase; f->stack_base = sp - n - 1;
    f->nargs = cx->nargs; f->cl = cx->cl; f->devolve_self = 0;
    Value *d = &vm->locals[cx->locals_top];
    for (int k = 0; k < n; k++) d[k] = stack[sp - n + k];
    for (int k = n; k < np->nlocals; k++) d[k] = MK_UNSET();

    JitCtx salvo = *cx;
    cx->fp = salvo.fp + 1; cx->lbase = salvo.locals_top; cx->locals_top = salvo.locals_top + np->nlocals;
    cx->sp = sp - n - 1; cx->ip = 0; cx->proto = alvo.as.proto; cx->nargs = n; cx->direto = 1; cx->cl = NULL;
    /* retoma na PRIMEIRA instrução (offset `nativo_ip[0]`), não no prólogo:
     * o prólogo termina num `jmp` pro ponto de retomada, e retomar nele
     * mesmo era empilhar os registradores sem fim */
    int st = ((JitFn)np->nativo)(vm, cx, (const char *)np->nativo + np->nativo_ip[0]);
    if (st != JIT_RET) return 2;
    Value r = vm->stack[cx->sp - 1];
    *cx = salvo;
    vm->stack[sp - n - 1] = r;
    cx->sp = sp - n;
    return 0;
}

void jit_solta(VM *vm)
{
    JitTrecho *t = vm->jit_trechos;
    while (t) { JitTrecho *px = t->prox; ps_mem_exec_solta(t->mem, t->tam); free(t); t = px; }
    vm->jit_trechos = NULL;
}

#endif /* PS_GOTO && __x86_64__ && !PS_SEM_JIT */
