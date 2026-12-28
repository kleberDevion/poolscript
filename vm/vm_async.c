/*
 * vm/vm_async.c — fibras (green threads), futures, o pool de I/O e o
 * escalonador das `async funct`.
 *
 * Fase 6a do PLANO-VM-MODULAR.md: este codigo morava em `jinga_vm.c` e veio
 * para ca como MOVIMENTO — nenhuma linha de logica mudou. So o que atravessa
 * a fronteira ganhou o nome `ps_vm_*` e saiu de `static`.
 */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE 1
#endif
#include "ps_win.h"
#include "jinga_vm_interno.h"
#include "ps_retornos.h"
#include "ps_vm.h"
#include "ps_pilha.h"
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <signal.h>
#include <time.h>
#include <unistd.h>
#if !defined(_WIN32)
#include <poll.h>
#include <sys/wait.h>
#endif

/* O Handler completo fica no laço do nucleo; aqui basta o tipo ja usado pelos
 * campos de transporte do gerador. */
typedef struct Handler_ Handler;

#define BERRO                PS_VM_BERRO
#define g_fibs               ps_vm_fibs
#define g_nfibs              ps_vm_nfibs
#define g_jk_epfd            ps_vm_jk_epfd
#define fib_resume           ps_vm_fib_resume
#define fib_libera           ps_vm_fib_libera
#define jk_serve_uma         ps_jk_serve_uma
#define nova_seq             ps_vm_nova_seq
#define tb_dentro_marca      ps_vm_tb_dentro_marca
#define executa_alvo_c       ps_vm_executa_alvo_c
#define sai_agora            ps_vm_sai_agora
#define marca_obj            ps_vm_marca_obj
#define marca_valor          ps_vm_marca_valor
#define fib_volta_ctx        ps_vm_fib_volta_ctx
#define fib_marca_gc         ps_vm_fib_marca_gc
#define fib_pool_solta       ps_vm_fib_pool_solta
#define fib_e_de_rota        ps_vm_fib_e_de_rota
#define fib_pega_async       ps_vm_fib_pega_async
#define fib_async_vivas      ps_vm_fib_async_vivas
#define sched_roda           ps_vm_sched_roda
#define fut_resolve          ps_vm_fut_resolve
#define fut_passa_traceback  ps_vm_fut_passa_traceback
#define fut_espera_resto     ps_vm_fut_espera_resto
#define avisa_futures_com_erro ps_vm_avisa_futures_com_erro
#define tb_dentro_poe         ps_vm_tb_dentro_poe
#define novo_gerador          ps_vm_novo_gerador
#define ger_retoma            ps_vm_ger_retoma
#define ger_fecha             ps_vm_ger_fecha
#define fecha_donos_na_faixa  ps_vm_fecha_donos_na_faixa
#define fecha_donos_ao_sair   ps_vm_fecha_donos_ao_sair
#define ger_aberto_tira       ps_vm_ger_aberto_tira
#define roda_processo         ps_vm_roda_processo
#define proc_filho_limpa      ps_vm_proc_filho_limpa
#define vm_executa_base       ps_vm_executa_base

/* ── FIBRAS (green-threads) do jinker ─────────────────────────────────────
 * Cada requisição HTTP roda numa fibra: pilha do C própria (ucontext) + arrays
 * de execução (pilha de valores/locais/frames) PRÓPRIOS e pequenos. Quando o
 * handler bate numa I/O que bloquearia — `sleep()` e todo `fib_offload` (DB,
 * mongo, sockets, smtp/imap, request, WS) — a fibra devolve o controle ao
 * poll loop (o escalonador) via swapcontext; outra requisição é atendida
 * enquanto isso; a fibra é retomada quando a condição fica pronta. A VM é
 * thread ÚNICA (o offload roda em thread, mas a fibra só volta quando ele
 * terminou): sem corrida, sem GC concorrente. `async funct`/`await` também
 * rodam aqui, em fibra FIB_ASYNC com future. Pool cheio ENFILEIRA a conexão
 * (back-pressure, drenado por http_drena_fila) — nunca serve inline. */
/* Pool de fibras DINÂMICO: cresce sob demanda (não trava num teto). Cada fibra
 * é malloc'da à parte (ponteiro estável — o vetor g_fibs pode realocar sem
 * invalidar referências). FIB_HARD é só a rede de segurança contra loop maluco.*/
#define FIB_STACK   2048          /* Values na pilha de valores da fibra */
#define FIB_LOCALS  4096          /* Values no pool de locais */
#define FIB_FRAMES  512           /* frames de chamada */
/* Pilha do C da fibra (ucontext). Cada nível de chamada que passa pelo C
 * (callback de map/filter, decorador, retomada de gerador, import) empilha um
 * quadro de `vm_executa_base`, medido em 12 KB (`-fstack-usage`), mais o do
 * `chama_valor_modo`: com 128 KB e a margem de folga, a fibra aceitava 8
 * níveis aninhados e o 9º virava RecursionError — no programa principal são
 * 601. Teto de aninhamento não pode virar limite de uso; com 256 KB são 17.
 * O mapeamento é reservado, não residente: só as páginas tocadas viram RAM.
 *
 * SOB O ASan a pilha é 4x. O sanitizer põe zona vermelha em volta de cada vetor
 * local, e o quadro de `vm_executa_base` cresce junto: medido, a fibra de
 * 256 KB aceitava 7 níveis sob o ASan (17 no binário normal) e o caso dos oito
 * callbacks aninhados reprovava só no job noturno. O binário instrumentado tem
 * que medir o MESMO programa com a mesma folga, não um com teto menor. */
#if defined(__SANITIZE_ADDRESS__)
#  define FIB_SOB_ASAN 1
#elif defined(__has_feature)
#  if __has_feature(address_sanitizer)
#    define FIB_SOB_ASAN 1
#  endif
#endif
#if defined(FIB_SOB_ASAN)
#  define FIB_CSTACK  (4 * 256 * 1024)
#else
#  define FIB_CSTACK  (256 * 1024)
#endif

/* PILHA DE FIBRA COM PÁGINA DE GUARDA.
 *
 * Era `malloc(FIB_CSTACK)`: memória de heap comum, com os blocos do allocator
 * logo ABAIXO dela. Pilha cresce pra baixo, então estourar não dava SIGSEGV —
 * dava escrita silenciosa em cima do que estivesse ali. O pior caso deixa de
 * ser "o servidor morre" e vira "o servidor continua com o heap corrompido",
 * que é bem pior de diagnosticar.
 *
 * Com `mmap` + uma página `PROT_NONE` no fim (o endereço BAIXO, que é onde a
 * pilha chega ao estourar), o estouro vira fault no ponto exato. É o que
 * Boost.Context, o runtime do Go e a libmill fazem, e pela mesma razão.
 *
 * Custa uma página de endereçamento por fibra — sem RSS, porque `PROT_NONE`
 * nunca é tocada. O mapeamento em si é da camada de sistema (ps_so.c). */
static void *fib_pilha_nova(void)
{
    return ps_pilha_fibra_nova(FIB_CSTACK);
}

static void fib_pilha_solta(void *p)
{
    ps_pilha_fibra_solta(p, FIB_CSTACK);
}

Fiber **ps_vm_fibs = NULL;       /* vetor DINÂMICO de ponteiros p/ fibras */
int     ps_vm_nfibs = 0;
static int     g_cap_fibs = 0;
static VM   *g_fib_vm;            /* makecontext não passa args: a fibra lê daqui */
int     ps_vm_jk_epfd = -1;

/* FUTURES COM ERRO AINDA NÃO LIDO — raízes do GC até alguém ler o erro (o
 * `await`, o `gather`) ou o fim do programa avisar dele.
 *
 * "Erro de tarefa não some": era a promessa, e o aviso do fim do programa
 * procurava os futures no heap. Mas depois que a fibra termina ninguém mais
 * segura o future de uma `tarefa()` solta — o GC o levava, e o erro sumia
 * calado, dependendo só de a coleta passar antes do fim. */
static PSFuturo **g_futs_erro = NULL;
static int        g_nfuts_erro = 0, g_cap_futs_erro = 0;

static void fut_guarda_erro(PSFuturo *fu)
{
    if (g_nfuts_erro == g_cap_futs_erro) {
        int nc = g_cap_futs_erro ? g_cap_futs_erro * 2 : 8;
        PSFuturo **nv = realloc(g_futs_erro, sizeof(PSFuturo *) * (size_t)nc);
        if (!nv) return;             /* sem memória: o erro fica sem garantia, como antes */
        g_futs_erro = nv; g_cap_futs_erro = nc;
    }
    g_futs_erro[g_nfuts_erro++] = fu;
}

/* Os três vetores da fibra (pilha de valores, locais e quadros: ~128 KB) num
 * mapeamento só, que vira RAM página a página conforme é TOCADO. Com `calloc`
 * cada fibra ficava com os 128 KB residentes (o calloc zera o bloco inteiro)
 * mesmo usando só o começo: 9000 tarefas suspensas davam 923 MB de RSS
 * (medido), e no runner do macOS o caso do pool cheio passava de 20 s. Sob o
 * ASan continua `calloc`, pro sanitizer vigiar o estouro de cada vetor. */
#define FIB_VET_TAM ((FIB_STACK + FIB_LOCALS) * sizeof(Value) + FIB_FRAMES * sizeof(Frame))
#if defined(FIB_SOB_ASAN)
#  define FIB_VET_CALLOC 1
#endif
static int fib_vetores(Fiber *f)
{
    if (f->stack) return 0;
#if defined(FIB_VET_CALLOC)
    f->stack  = calloc(FIB_STACK,  sizeof(Value));
    f->locals = calloc(FIB_LOCALS, sizeof(Value));
    f->frames = calloc(FIB_FRAMES, sizeof(Frame));
    if (!f->stack || !f->locals || !f->frames) {
        free(f->stack); free(f->locals); free(f->frames);
        f->stack = NULL; f->locals = NULL; f->frames = NULL;
        return -1;
    }
#else
    char *m = ps_mem_zerada(FIB_VET_TAM);
    if (!m) return -1;
    f->stack  = (Value *)m;
    f->locals = (Value *)(m + FIB_STACK * sizeof(Value));
    f->frames = (Frame *)(m + (FIB_STACK + FIB_LOCALS) * sizeof(Value));
#endif
    return 0;
}
static void fib_vetores_solta(Fiber *f)
{
#if defined(FIB_VET_CALLOC)
    free(f->stack); free(f->locals); free(f->frames);
#else
    ps_mem_zerada_solta(f->stack, FIB_VET_TAM);
#endif
    f->stack = NULL; f->locals = NULL; f->frames = NULL;
}

/* Devolve o pool inteiro ao sistema. O pool nunca era desmontado — as pilhas
 * viviam até o processo morrer, o que "funcionava" porque `malloc` some junto.
 * Com `mmap` isso vira mapeamento pendurado, e o valgrind/ASan passam a
 * apontá-lo. Chamado no fim de `libera_vm`. */
void ps_vm_fib_pool_solta(void)
{
    for (int i = 0; i < g_nfibs; i++) {
        Fiber *f = g_fibs[i];
        if (!f) continue;
        ps_ctx_solta(&f->ctx);
        fib_pilha_solta(f->cstack);
        fib_vetores_solta(f);
        free(f);
    }
    free(g_fibs);
    g_fibs = NULL; g_nfibs = 0; g_cap_fibs = 0;
}

/* devolve um slot de fibra livre (reusa) ou cria um novo (cresce o pool). NULL
 * só no teto de segurança / falta de memória. */
static Fiber *fib_slot(void)
{
    for (int i = 0; i < g_nfibs; i++) if (!g_fibs[i]->usada) return g_fibs[i];
    if (g_nfibs >= FIB_HARD) return NULL;
    if (g_nfibs >= g_cap_fibs) {
        int nc = g_cap_fibs ? g_cap_fibs * 2 : 32;
        Fiber **nv = realloc(g_fibs, sizeof(Fiber *) * (size_t)nc);
        if (!nv) return NULL;
        g_fibs = nv; g_cap_fibs = nc;
    }
    Fiber *f = calloc(1, sizeof(Fiber));
    if (!f) return NULL;
    g_fibs[g_nfibs++] = f;
    return f;
}

/* O gerador que está no meio de uma volta (`ger_ativo` 1) quando a fibra
 * troca: os campos de transporte dele vão e voltam com quem estava rodando.
 * Só se chamam quando há um (`fib_resume`); fora de gerador os campos não
 * valem nada — o `ger_retoma` preenche todos antes de usar —, e é o caso de
 * quase toda tarefa.
 *
 * Estas trocas (e as de baixo) são `always_inline`: rodam em toda entrada e
 * saída de fibra. Como funções separadas, o `fib_poe` deixou de ser embutido
 * e cada tarefa custava 36 instruções a mais (callgrind, 2026-10-09). */
static inline __attribute__((always_inline)) void ger_transp_guarda(VM *vm, GerTransp *t)
{
    t->ativo = 1;
    t->cedeu = vm->ger_cedeu;
    t->ip = vm->ger_ip;         t->npilha = vm->ger_npilha;
    t->locais = vm->ger_locais; t->pilha = vm->ger_pilha;
    t->handlers = vm->ger_handlers; t->nh = vm->ger_nh; t->cap_h = vm->ger_cap_h;
}

static inline __attribute__((always_inline)) void ger_transp_poe(VM *vm, const GerTransp *t)
{
    vm->ger_ativo = 1;
    vm->ger_cedeu = t->cedeu;
    vm->ger_ip = t->ip;         vm->ger_npilha = t->npilha;
    vm->ger_locais = t->locais; vm->ger_pilha = t->pilha;
    vm->ger_handlers = t->handlers; vm->ger_nh = t->nh; vm->ger_cap_h = t->cap_h;
}

/* O principal, guardado nos `m_*` enquanto qualquer fibra roda. */
static inline __attribute__((always_inline)) void main_guarda(VM *vm)
{
    vm->m_stack = vm->stack; vm->m_locals = vm->locals; vm->m_frames = vm->frames;
    vm->m_sp = vm->sp; vm->m_locals_top = vm->locals_top; vm->m_frame_topo = vm->frame_topo;
    vm->m_stack_teto = vm->stack_teto; vm->m_locals_teto = vm->locals_teto; vm->m_frames_teto = vm->frames_teto;
    vm->m_jk_req = vm->jk_req;
}

static inline __attribute__((always_inline)) void main_poe(VM *vm)
{
    vm->stack = vm->m_stack; vm->locals = vm->m_locals; vm->frames = vm->m_frames;
    vm->sp = vm->m_sp; vm->locals_top = vm->m_locals_top; vm->frame_topo = vm->m_frame_topo;
    vm->stack_teto = vm->m_stack_teto; vm->locals_teto = vm->m_locals_teto; vm->frames_teto = vm->m_frames_teto;
    vm->jk_req = vm->m_jk_req;
    vm->fib_atual = NULL;
}

/* O estado corrente da fibra, guardado no slot dela (é dali que o GC o marca
 * enquanto ela não roda): ela cedeu, terminou ou entrou na tarefa que criou. */
static inline __attribute__((always_inline)) void fib_guarda(VM *vm, Fiber *f)
{
    f->sp = vm->sp; f->locals_top = vm->locals_top; f->frame_topo = vm->frame_topo;
    f->jk_req = vm->jk_req;
}

/* A fibra passa a ser a corrente: o estado dela vai pra vm->. */
static inline __attribute__((always_inline)) void fib_poe(VM *vm, Fiber *f)
{
    vm->stack = f->stack; vm->locals = f->locals; vm->frames = f->frames;
    vm->sp = f->sp; vm->locals_top = f->locals_top; vm->frame_topo = f->frame_topo;
    vm->stack_teto = FIB_STACK; vm->locals_teto = FIB_LOCALS; vm->frames_teto = FIB_FRAMES;
    vm->jk_req = f->jk_req;
    vm->fib_atual = f;
}

/* corpo da fibra: lê a requisição, serve e devolve o controle ao escalonador.
 * Só roda no PRIMEIRO swap pra dentro; um yield (sleep) retoma DENTRO do sleep,
 * não aqui. */
static void fib_trampolim(void)
{
    /* A fibra tem pilha PRÓPRIA e pequena (FIB_CSTACK, 256 KB) — 32x menor que
     * os 8 MB do processo. A base tem que ser remarcada aqui, senão a medição
     * de folga compara com a pilha do processo e não protege nada. O tamanho é
     * medido até o começo do mapeamento (`f->cstack`, acima da guarda): este
     * quadro já ocupa o topo dele. No Windows a pilha é a da fibra do sistema,
     * reservada com o dobro (`ps_ctx_make`), e o `cstack` não é usado. */
    VM *vm = g_fib_vm;
    Fiber *f = vm->fib_atual;
#if defined(PS_SO_WINDOWS)
    ps_pilha_marca(FIB_CSTACK);
#else
    ps_pilha_marca_ate(f->cstack);
#endif
    ps_pilha_le(&f->pilha_base, &f->pilha_tam);   /* pras retomadas seguintes */
    if (f->kind == FIB_ASYNC) {
        /* roda a async funct nocorpo da fibra; ao ceder num sleep/DB, o
         * escalonador atende outras; ao terminar, resolve o future. Vai
         * direto ao frame: redespachar pelo valor veria `eh_async` de novo e
         * criaria outra fibra. */
        Value res = MK_NULL();
        PSList *tp = COMO_LIST(f->a_pos);
        const Value *kwn = NULL, *kwv = NULL;
        int nkw = 0;
        if (EH_TUPLA(f->a_kwn)) {
            kwn = COMO_LIST(f->a_kwn)->itens;
            kwv = COMO_LIST(f->a_kwv)->itens;
            nkw = COMO_LIST(f->a_kwn)->len;
        }
        int rc = executa_alvo_c(vm, &f->a_alvo, tp->itens, tp->len, kwn, kwv, nkw, &res);
        /* `sys.exit` dentro da tarefa: os finally dela já rodaram; o exit não
         * é erro da tarefa, é o fim do programa. Sai de volta na pilha
         * principal (fib_resume): o `exit()` chamado na pilha da fibra fazia o
         * ASan reclamar da pilha trocada. */
        if (rc != 0 && strcmp(vm->erro_tipo, PS_TIPO_SAIDA) == 0) {
            vm->saida_pendente = 1;
            rc = 0;                                   /* não é erro da tarefa */
            vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';
        }
        if (rc != 0) {
            f->fut->erro = 1;
            f->fut->erro_lido = 0;
            fut_guarda_erro(f->fut);
            snprintf(f->fut->erro_msg, sizeof(f->fut->erro_msg), "%s", vm->erro);
            snprintf(f->fut->erro_tipo, sizeof(f->fut->erro_tipo), "%s", vm->erro_tipo);
            /* guarda ONDE quebrou: os quadros mais internos do traceback da
             * fibra. Quem re-levanta (o `await`, a própria chamada) os
             * prepende, e a linha acusada passa a ser a do `raise`. */
            int n_pega = vm->ntb < 16 ? vm->ntb : 16;
            int base = vm->ntb - n_pega;
            for (int k = 0; k < n_pega; k++) {
                f->fut->tb[k].proto = vm->tb[base + k].proto;
                f->fut->tb[k].linha = vm->tb[base + k].linha;
                f->fut->tb[k].col   = vm->tb[base + k].col;
            }
            f->fut->ntb = n_pega;
            vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';  /* re-levantado no await/gather */
        } else {
            f->fut->valor = res;
        }
        f->fut->done = 1; f->fut->fib = NULL;
        f->status = FIB_PRONTA;
        ps_ctx_swap(&f->ctx, fib_volta_ctx(vm, f));
        return;
    }
    int lido = ph_jk_le_request(f->conn, &f->hr);
    if (lido != PH_JK_OK) {
        /* Requisição TORTA tem que ser recusada com resposta, não com silêncio:
         * fechar calado é o que deixa um intermediário na frente enxergar uma
         * requisição diferente da nossa (request smuggling). RFC 9112 §5.1,
         * §6.3 e §7.1. `PH_JK_FECHA` é o caso legítimo — conexão que acabou —
         * e esse continua fechando sem dizer nada. */
        if (lido == PH_JK_MALFORM)
            ph_jk_responde(f->conn, 400, "text/plain", "requisicao malformada\n", 22, NULL, 0);
        else if (lido == PH_JK_NAOIMPL)
            ph_jk_responde(f->conn, 501, "text/plain", "Transfer-Encoding nao suportado\n", 32, NULL, 0);
        f->leu = 0; f->rc = 0;   /* de qualquer forma, fecha a conexão */
    } else {
        f->leu = 1;
        f->rc = jk_serve_uma(vm, f->j, f->conn, &f->hr, f->ip);
        f->keep_alive = f->hr.keep_alive;
        ph_jk_req_solta(&f->hr);
    }
    f->status = FIB_PRONTA;
    ps_ctx_swap(&f->ctx, fib_volta_ctx(vm, f));   /* volta pro poll loop; não retorna */
}

/* A fibra corrente atende uma rota do jinker? */
int ps_vm_fib_e_de_rota(VM *vm)
{
    return vm->fib_atual && vm->fib_atual->kind != FIB_ASYNC;
}

/* pega um slot livre do pool e o arma pra servir `c`. NULL = pool cheio. */
Fiber *ps_vm_fib_pega_jinker(VM *vm, PSJinker *j, PhJkConn *c, const char *ip)
{
    Fiber *f = fib_slot();
    if (!f) return NULL;
    if (fib_vetores(f) != 0) return NULL;
    if (!f->cstack) f->cstack = fib_pilha_nova();
    if (!f->cstack) return NULL;
    f->pilha_base = NULL; f->pilha_tam = 0;   /* o trampolim remarca */
    f->usada = 1; f->status = FIB_SUSPENSA; f->kind = FIB_HTTP;
    f->sp = 0; f->locals_top = 0; f->frame_topo = 0; f->jk_req = MK_NULL();
    f->j = j; f->conn = c; snprintf(f->ip, sizeof(f->ip), "%s", ip);
    f->leu = 0; f->rc = 0; f->keep_alive = 0; f->tem_timer = 0; f->wait_fd = -1; f->wait_fut = NULL;
    f->ger.ativo = 0; f->volta = NULL;   /* sem gerador no meio: o resto não vale */
    ps_ctx_make(&f->ctx, f->cstack, FIB_CSTACK, fib_trampolim);
    return f;
}

/* aloca um future novo (heap gerenciado pelo GC) */
static PSFuturo *novo_futuro(VM *vm)
{
    PSFuturo *fu = calloc(1, sizeof(PSFuturo));
    if (!fu) return NULL;
    fu->obj.type = OBJ_FUTURO; fu->obj.marked = 0;
    fu->obj.next = vm->objetos; vm->objetos = (Obj *)fu;
    fu->fib = NULL; fu->done = 0; fu->erro = 0;
    fu->erro_msg[0] = '\0'; fu->erro_tipo[0] = '\0'; fu->valor = MK_NULL();
    vm->alocado += sizeof(PSFuturo);
    return fu;
}

/* Tup com uma cópia de `n` valores (a fibra guarda os argumentos além da
 * chamada que os empilhou). */
static int tup_de(VM *vm, const Value *v, int n, Value *out)
{
    PSList *t = nova_seq(vm, n, OBJ_TUPLE);
    if (!t) return -1;
    for (int i = 0; i < n; i++) t->itens[i] = v[i];
    t->len = n;
    *out = MK_OBJ(t);
    return 0;
}

/* arma uma fibra pra rodar a `async funct` do alvo; devolve o future. NULL =
 * pool cheio ou sem memória. A fibra fica PRONTA-P/-RODAR (só corre quando o
 * escalonador — async_roda_ate/poll loop — a resume). */
PSFuturo *ps_vm_fib_pega_async(VM *vm, const Alvo *a, const Value *pos, int npos,
                                const Value *kwn, const Value *kwv, int nkw)
{
    Fiber *f = fib_slot();
    if (!f) return NULL;
    if (fib_vetores(f) != 0) return NULL;
    if (!f->cstack) f->cstack = fib_pilha_nova();
    if (!f->cstack) return NULL;
    /* As tups nascem ANTES de a fibra ficar `usada`: sem memória no meio, o
     * slot continua livre e nenhuma raiz aponta pra lixo. */
    Value tpos, tkwn = MK_NULL(), tkwv = MK_NULL();
    if (tup_de(vm, pos, npos, &tpos) != 0) return NULL;
    if (nkw > 0 && (tup_de(vm, kwn, nkw, &tkwn) != 0 || tup_de(vm, kwv, nkw, &tkwv) != 0)) return NULL;
    PSFuturo *fu = novo_futuro(vm);
    if (!fu) return NULL;
    f->pilha_base = NULL; f->pilha_tam = 0;   /* o trampolim remarca */
    /* O epoll nasce com a PRIMEIRA tarefa: sem ele o `fib_offload` roda a I/O
     * inline, e a tarefa que começa na chamada não cedia no `request`, no banco
     * nem no `os.run` — travava o principal até terminar, ao contrário do que a
     * linguagem promete (o corpo roda até o primeiro ponto em que CEDE). */
    if (g_jk_epfd < 0) g_jk_epfd = ps_ev_cria();
    f->usada = 1; f->status = FIB_SUSPENSA; f->kind = FIB_ASYNC;
    /* A fibra nasce com a requisição de quem a criou: `await helper()` dentro
     * de um handler roda o helper noutra fibra, e o `request` lá dentro é o
     * mesmo do handler. Nascia Null, e o helper não via requisição nenhuma. */
    f->sp = 0; f->locals_top = 0; f->frame_topo = 0; f->jk_req = vm->jk_req;
    f->tem_timer = 0; f->wait_fd = -1; f->wait_fut = NULL; f->conn = NULL;
    /* O slot vem do pool e pode ter servido um handler antes: sem zerar, o
     * `j` de outra conexão sobreviveria aqui e a troca de contexto leria
     * ponteiro morto. */
    f->j = NULL;
    f->ger.ativo = 0; f->volta = NULL;   /* sem gerador no meio: o resto não vale */
    f->a_alvo = *a;
    f->a_pos = tpos; f->a_kwn = tkwn; f->a_kwv = tkwv;
    f->fut = fu; fu->fib = f;
    ps_ctx_make(&f->ctx, f->cstack, FIB_CSTACK, fib_trampolim);
    return fu;
}

void ps_vm_fib_libera(Fiber *f)
{
    f->usada = 0; f->status = FIB_LIVRE; f->conn = NULL; f->jk_req = MK_NULL();
    /* arrays/cstack ficam alocados pra reuso pelo próximo handler */
}

/* entra na fibra e roda até ela CEDER (sleep) ou TERMINAR. Ao voltar, o estado
 * dela já está salvo: f->status diz o que aconteceu.
 *
 * Quem retoma é o principal (o escalonador, ou a chamada da tarefa feita no
 * principal) ou OUTRA fibra: a tarefa criada dentro de uma tarefa começa na
 * chamada, como no principal. Quem retoma fica guardado — o principal nos
 * `m_*`, a fibra no slot dela, que o GC marca — e volta inteiro quando a
 * fibra cede ou termina (`f->volta`).
 *
 * O corpo é embutido duas vezes (`fib_resume`, embaixo): uma com `quem` nulo,
 * o principal, que é quase toda retomada, e o compilador apaga dela os testes
 * de `quem`. */
static inline __attribute__((always_inline)) void fib_resume_de(VM *vm, Fiber *f, Fiber *quem)
{
    /* O gerador no meio de uma volta vai e vem só quando há um: o de quem
     * retoma (`ger_quem`) e o da fibra, se ela cedeu dentro de um. No caso
     * comum, nenhum dos dois, e só a marca fica em 0. */
    int ger_quem = vm->ger_ativo;
    if (quem) fib_guarda(vm, quem); else main_guarda(vm);
    if (ger_quem) ger_transp_guarda(vm, quem ? &quem->ger : &vm->m_ger);
    fib_poe(vm, f);
    if (f->ger.ativo) ger_transp_poe(vm, &f->ger); else vm->ger_ativo = 0;
    f->volta = quem;
    /* A pilha TROCA junto com o contexto, então a referência da medição de
     * folga tem que trocar também. Sem isto, depois que a primeira fibra roda,
     * `ps_pilha_base` fica apontando pro `mmap` dela; de volta na pilha
     * principal a subtração compara endereços de regiões sem relação nenhuma e
     * responde qualquer coisa — na prática dava "pilha no fim" logo no primeiro
     * nível, e `[3, 6]` virava `[...]`.
     *
     * Este é o único ponto que ENTRA numa fibra; todas as cedências voltam por
     * aqui, então salvar/restaurar aqui cobre todas. A marcação de dentro fica
     * no `fib_trampolim`, que é onde a pilha nova de fato começa. */
    const char *base_fora; size_t tam_fora;
    ps_pilha_le(&base_fora, &tam_fora);
    if (f->pilha_base) ps_pilha_repoe(f->pilha_base, f->pilha_tam);
    ps_ctx_swap(quem ? &quem->ctx : &vm->sched_ctx, &f->ctx);
    ps_pilha_repoe(base_fora, tam_fora);
    fib_guarda(vm, f);
    if (vm->ger_ativo) ger_transp_guarda(vm, &f->ger); else f->ger.ativo = 0;
    if (quem) fib_poe(vm, quem); else main_poe(vm);
    if (ger_quem) ger_transp_poe(vm, quem ? &quem->ger : &vm->m_ger); else vm->ger_ativo = 0;
    /* a tarefa terminou num `sys.exit`: o fim do programa, na pilha
     * principal (dentro de outra fibra, a chamada desenrola até lá) */
    if (vm->saida_pendente && !quem) sai_agora(vm, vm->codigo_saida);
}

void ps_vm_fib_resume(VM *vm, Fiber *f)
{
    g_fib_vm = vm;
    if (vm->fib_atual) fib_resume_de(vm, f, vm->fib_atual);
    else fib_resume_de(vm, f, NULL);
}

/* ── thread pool p/ I/O bloqueante (DB) ───────────────────────────────────
 * O driver de banco (libpq/mysql/mongo) faz `recv` BLOQUEANTE dentro do código
 * compilado — não dá pra ceder de dentro dele. Solução: a fibra entrega a
 * chamada bloqueante a uma thread do pool e CEDE; a thread roda, avisa o loop
 * por um aviso (`PsAviso`: eventfd no Linux, pipe no macOS); o loop retoma a
 * fibra com o resultado pronto. A thread só toca
 * o handle do driver e um buffer C (PSDbRes) — NUNCA o heap da VM — então não há
 * corrida com o GC (que roda só na thread principal). */
typedef struct PoolJob {
    void (*fn)(void *);
    void *arg;
    PsAviso aviso;
    struct PoolJob *next;
} PoolJob;
static pthread_mutex_t g_pool_mx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_pool_cv = PTHREAD_COND_INITIALIZER;
static PoolJob *g_pool_head, *g_pool_tail;
static int g_pool_on = 0;

/* O filho do worker herda a fila do pai; o loop do driver reinicia exatamente
 * estes tres campos por esta fronteira fina (a atribuicao era feita aqui). */
void ps_vm_fib_pool_reset_apos_fork(void)
{
    g_pool_on = 0;
    g_pool_head = g_pool_tail = NULL;
}
#define POOL_THREADS 8

static void *pool_worker(void *ign)
{
    (void)ign;
    for (;;) {
        pthread_mutex_lock(&g_pool_mx);
        while (!g_pool_head) pthread_cond_wait(&g_pool_cv, &g_pool_mx);
        PoolJob *j = g_pool_head;
        g_pool_head = j->next;
        if (!g_pool_head) g_pool_tail = NULL;
        pthread_mutex_unlock(&g_pool_mx);
        j->fn(j->arg);                       /* roda a chamada bloqueante */
        ps_aviso_sinaliza(j->aviso);         /* acorda o laço de eventos */
        free(j);
    }
    return NULL;
}
static void pool_garante(void)
{
    if (g_pool_on) return;
    g_pool_on = 1;
    for (int i = 0; i < POOL_THREADS; i++) {
        pthread_t t;
        if (pthread_create(&t, NULL, pool_worker, NULL) == 0) pthread_detach(t);
    }
}
static void pool_submete(void (*fn)(void *), void *arg, PsAviso aviso)
{
    PoolJob *j = malloc(sizeof(PoolJob));
    if (!j) { fn(arg); ps_aviso_sinaliza(aviso); return; }
    j->fn = fn; j->arg = arg; j->aviso = aviso; j->next = NULL;
    pthread_mutex_lock(&g_pool_mx);
    if (g_pool_tail) g_pool_tail->next = j; else g_pool_head = j;
    g_pool_tail = j;
    pthread_cond_signal(&g_pool_cv);
    pthread_mutex_unlock(&g_pool_mx);
}

/* Roda `fn(arg)` (uma chamada C bloqueante) SEM travar o worker: se estamos
 * numa fibra de handler, joga pra thread do pool e cede até terminar; fora de
 * fibra (script comum), roda inline como sempre. */
/* Cede a fibra corrente por `ms` milissegundos — o mesmo mecanismo do
 * `sleep()` dentro de handler (timer + volta pro escalonador). Fora de fibra
 * não há a quem ceder: dorme de verdade, curto. Serve a quem precisa esperar
 * um recurso que outra fibra está usando (a conexão de banco, por exemplo). */
int ps_vm_fib_async_vivas(void);
void ps_vm_sched_roda(VM *vm, PSFuturo **alvos, int nalvos,
                       const struct timespec *prazo, int efd);

/* Um instante `ms` milissegundos à frente, no relógio monotônico. */
static struct timespec prazo_em_ms(long long ms)
{
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    t.tv_sec  += (time_t)(ms / 1000);
    t.tv_nsec += (long)(ms % 1000) * 1000000L;
    if (t.tv_nsec >= 1000000000L) { t.tv_sec++; t.tv_nsec -= 1000000000L; }
    return t;
}

void ps_vm_fib_espera_ms(VM *vm, int ms)
{
    Fiber *f = vm->fib_atual;
    /* no PRINCIPAL, com tarefa viva, a espera roda as tarefas: é assim que a
     * que segura a conexão de banco termina e a solta — dormindo cego, o
     * `while (ocupada)` do principal girava pra sempre */
    if (!f && fib_async_vivas()) {
        struct timespec prazo = prazo_em_ms(ms);
        sched_roda(vm, NULL, 0, &prazo, -1);
        return;
    }
    if (!f || g_jk_epfd < 0) {
        struct timespec t = { ms / 1000, (long)(ms % 1000) * 1000000L };
        nanosleep(&t, NULL);
        return;
    }
    clock_gettime(CLOCK_MONOTONIC, &f->wake_at);
    f->wake_at.tv_sec  += ms / 1000;
    f->wake_at.tv_nsec += (long)(ms % 1000) * 1000000L;
    if (f->wake_at.tv_nsec >= 1000000000L) { f->wake_at.tv_sec++; f->wake_at.tv_nsec -= 1000000000L; }
    f->tem_timer = 1;
    f->status = FIB_SUSPENSA;
    ps_ctx_swap(&f->ctx, fib_volta_ctx(vm, f));
    f->tem_timer = 0;
}

static void fib_offload(VM *vm, void (*fn)(void *), void *arg)
{
    /* PRINCIPAL com tarefa viva: a I/O vai pro pool e, enquanto ela não volta,
     * o principal roda as tarefas. Rodando inline, um `request.get` ou um
     * `os.run` no principal congelava toda tarefa pendente até terminar. Sem
     * tarefa viva, inline como sempre — nada muda pra quem não usa async. */
    if (!vm->fib_atual && fib_async_vivas()) {
        PsAviso av;
        if (ps_aviso_cria(&av) == 0) {
            pool_garante();
            pool_submete(fn, arg, av);
            sched_roda(vm, NULL, 0, NULL, av.le);
            /* a leitura bloqueia até o pool terminar — já terminou se o
             * escalonador viu o aviso; se não pôde registrar, espera aqui */
            ps_aviso_espera(av);
            ps_aviso_fecha(av);
            return;
        }
    }
    if (!vm->fib_atual || g_jk_epfd < 0) { fn(arg); return; }   /* fora de handler: inline */
    PsAviso av;
    if (ps_aviso_cria(&av) != 0) { fn(arg); return; }           /* sem aviso: inline */
    pool_garante();
    Fiber *f = vm->fib_atual;
    f->fibw.tipo = EPW_FIBWAIT; f->fibw.f = f;
    if (ps_ev_poe(g_jk_epfd, av.le, &f->fibw, 1) != 0) { ps_aviso_fecha(av); fn(arg); return; }
    f->wait_fd = av.le;
    f->status = FIB_SUSPENSA;
    pool_submete(fn, arg, av);
    ps_ctx_swap(&f->ctx, fib_volta_ctx(vm, f));      /* cede; retoma quando o aviso dispara */
    ps_ev_tira(g_jk_epfd, av.le);
    ps_aviso_espera(av);
    ps_aviso_fecha(av);
    f->wait_fd = -1;
}

/* A camada fina da fronteira: o driver do mail (vm/drv_mail.c) chama este nome
 * de outro TU; dentro do núcleo, todo mundo continua chamando `fib_offload`. */
void ps_vm_fib_offload(VM *vm, void (*fn)(void *), void *arg)
{
    fib_offload(vm, fn, arg);
}

/* ── escalonador de async actions (top-level) ─────────────────────────────
 * Roda as fibras async PRONTAS (nunca iniciadas, timer vencido ou future
 * resolvido) e espera os eventos (timer de sleep / eventfd de offload) até
 * todos os `alvos` resolverem. Reusa fib_resume + o sleep/offload que já
 * cedem. Só é chamado FORA de fibra: dentro de handler `fut_resolve` desvia
 * pra cedência ao escalonador (vm->fib_atual != NULL) — a async também vira
 * fibra lá, quem dirige é o poll loop do jk_app_run. */
static long fib_ms_ate(struct timespec *wake, struct timespec *agora)
{
    return (long)(wake->tv_sec - agora->tv_sec) * 1000
         + (wake->tv_nsec - agora->tv_nsec) / 1000000;
}
/* Há tarefa (`async funct`) viva? Sem nenhuma, quem espera no programa
 * principal espera como sempre — nada muda pra um script que não usa async. */
int ps_vm_fib_async_vivas(void)
{
    for (int i = 0; i < g_nfibs; i++)
        if (g_fibs[i]->usada && g_fibs[i]->kind == FIB_ASYNC) return 1;
    return 0;
}

static int g_ep_principal = EPW_PRINCIPAL;   /* só o tipo importa: ver `sched_roda` */

/* O PROGRAMA PRINCIPAL ESPERA DIRIGINDO AS TAREFAS.
 *
 * Roda as fibras async prontas (nunca iniciadas, timer vencido, future
 * resolvido) e espera os eventos delas (timer de `sleep`, eventfd de I/O) até
 * a condição de quem chamou:
 *   `alvos`  — todos esses futures resolvidos (é o `await`, o `gather`);
 *   `prazo`  — o relógio passar deste instante (é o `sleep` do principal);
 *   `efd`    — este eventfd disparar (é a I/O do principal que foi pro pool).
 *
 * Era só o primeiro caso: fora do servidor, uma tarefa que cedeu só andava
 * quando alguém dava `await`. Com o principal dormindo 1 s, a tarefa de 0,2 s
 * não terminava — e o mesmo código terminava dentro do `jinker`, cujo laço
 * roda as tarefas sozinho. Agora todo ponto em que o principal ESPERA roda as
 * tarefas, como lá. O fim do programa continua não esperando ninguém. */
void ps_vm_sched_roda(VM *vm, PSFuturo **alvos, int nalvos,
                       const struct timespec *prazo, int efd)
{
    /* O epoll do top-level e UM SO e PERSISTE. Era criado por chamada e
     * fechado quando os alvos desta chamada resolviam — mas as outras fibras
     * que esta rodada iniciou (o `gather` resolve um future por vez) ainda
     * esperavam eventfds registrados NELE. O epoll seguinte ganhava o mesmo
     * numero de fd, os efds antigos nao estavam la, e o `epoll_wait` ficava
     * pra sempre: `gather(pega(1), pega(2), pega(3))` com `request.get`
     * pendurava em metade das rodadas (medido com strace: `close(3)` logo
     * apos o primeiro future, e os writes em 5 e 6 chegando ao epoll morto). */
    if (g_jk_epfd < 0) g_jk_epfd = ps_ev_cria();
    int efd_pronto = 0;
    if (efd >= 0) {
        /* sem registrar não há como ser avisado: quem chamou espera o aviso
         * bloqueando, como antes */
        if (g_jk_epfd < 0 || ps_ev_poe(g_jk_epfd, efd, &g_ep_principal, 1) != 0) return;
    }
    PsEvento evs[64];
    for (;;) {
        int falta = nalvos > 0 ? 0 : 1;
        for (int i = 0; i < nalvos; i++) if (alvos[i] && !alvos[i]->done) { falta = 1; break; }
        if (!falta || efd_pronto) break;

        /* (1) roda toda fibra async pronta pra rodar */
        int rodou = 0;
        struct timespec agora; clock_gettime(CLOCK_MONOTONIC, &agora);
        for (int i = 0; i < g_nfibs; i++) {
            Fiber *f = g_fibs[i];
            if (!f->usada || f->kind != FIB_ASYNC || f->status != FIB_SUSPENSA) continue;
            if (f->wait_fd >= 0) continue;                      /* espera DB (fd) */
            if (f->tem_timer && fib_ms_ate(&f->wake_at, &agora) > 0) continue;  /* dormindo */
            /* espera future: sem esta guarda (que o loop do jinker já tinha) a
             * fibra parada num `await` contava como "rodou", cedia na hora e o
             * laço nunca chegava ao epoll_wait — 100% de CPU durante o sono */
            if (f->wait_fut && !f->wait_fut->done) continue;
            fib_resume(vm, f);
            rodou = 1;
            if (f->status == FIB_PRONTA) fib_libera(f);
        }
        /* o prazo é conferido DEPOIS de rodar as prontas: `sleep(0)` ainda dá
         * a vez a quem já podia andar */
        clock_gettime(CLOCK_MONOTONIC, &agora);
        if (prazo && (agora.tv_sec > prazo->tv_sec
                      || (agora.tv_sec == prazo->tv_sec && agora.tv_nsec >= prazo->tv_nsec))) break;
        if (rodou) continue;

        /* (2) nada pronto: espera o próximo evento */
        int timeout = -1, tem_fd = 0, tem_timer = 0;
        for (int i = 0; i < g_nfibs; i++) {
            Fiber *f = g_fibs[i];
            if (!f->usada || f->kind != FIB_ASYNC || f->status != FIB_SUSPENSA) continue;
            if (f->wait_fd >= 0) tem_fd = 1;
            if (f->tem_timer) {
                long ms = fib_ms_ate(&f->wake_at, &agora); if (ms < 0) ms = 0;
                if (timeout < 0 || ms < timeout) timeout = (int)ms;
                tem_timer = 1;
            }
        }
        if (prazo) {
            /* arredondado pra CIMA: acordar antes do prazo só faria girar */
            long long ns = (long long)(prazo->tv_sec - agora.tv_sec) * 1000000000LL
                         + (prazo->tv_nsec - agora.tv_nsec);
            long ms = (long)((ns + 999999LL) / 1000000LL);
            if (ms < 0) ms = 0;
            if (timeout < 0 || ms < timeout) timeout = (int)ms;
        }
        /* nada pra esperar (nenhuma tarefa com timer ou I/O, sem prazo e sem
         * I/O do principal): alvos abertos não vão fechar — evita travar */
        if (!tem_fd && !tem_timer && !prazo && efd < 0) break;
        int nr = ps_ev_espera(g_jk_epfd, evs, 64, timeout);
        for (int e = 0; e < nr; e++) {
            int tipo = *(int *)evs[e].ptr;
            if (tipo == EPW_PRINCIPAL) { efd_pronto = 1; continue; }
            if (tipo != EPW_FIBWAIT) continue;
            Fiber *f = ((EpFibW *)evs[e].ptr)->f;
            fib_resume(vm, f);
            if (f->status == FIB_PRONTA) fib_libera(f);
        }
        /* timers vencidos são pegos no passo (1) da próxima volta */
    }
    if (efd >= 0) ps_ev_tira(g_jk_epfd, efd);
}

static void async_roda_ate(VM *vm, PSFuturo **alvos, int nalvos)
{
    sched_roda(vm, alvos, nalvos, NULL, -1);
}

/* Resolve UM future: dentro de fibra CEDE ao escalonador; no top-level DIRIGE.
 * Devolve 0 (ok, valor em fu->valor) ou -1 (erro já em vm->erro/erro_tipo). */
/* Passa pro erro corrente o traceback de DENTRO da tarefa. Usa o mesmo
 * mecanismo do erro que vem de dentro de um módulo importado (`tb_mod` +
 * `import_falhou`): o `erro_runtime` prepende os quadros de fora e deixa o
 * quadro do `raise` por último, que é a linha que a pessoa precisa ver. */
void ps_vm_fut_passa_traceback(VM *vm, PSFuturo *fu)
{
    if (fu->ntb <= 0) return;
    vm->ntb_mod = fu->ntb < 64 ? fu->ntb : 64;
    for (int i = 0; i < vm->ntb_mod; i++) {
        vm->tb_mod[i].proto = fu->tb[i].proto;
        vm->tb_mod[i].linha = fu->tb[i].linha;
        vm->tb_mod[i].col   = fu->tb[i].col;
    }
    tb_dentro_marca(vm);   /* depois de o erro da tarefa estar em vm->erro */
}

int ps_vm_fut_resolve(VM *vm, PSFuturo *fu)
{
    if (!fu->done) {
        if (vm->fib_atual) {
            Fiber *cur = vm->fib_atual;
            while (!fu->done) {
                cur->wait_fut = fu; cur->status = FIB_SUSPENSA;
                ps_ctx_swap(&cur->ctx, fib_volta_ctx(vm, cur));
                cur->wait_fut = NULL;
            }
        } else {
            async_roda_ate(vm, &fu, 1);
        }
    }
    if (fu->erro) {
        fu->erro_lido = 1;             /* quem aguardou recebeu o erro */
        snprintf(vm->erro, sizeof(vm->erro), "%s", fu->erro_msg);
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "%s",
                 fu->erro_tipo[0] ? fu->erro_tipo : "RuntimeError");
        fut_passa_traceback(vm, fu);
        return -1;
    }
    return 0;
}

/* GC: marca os contextos que NÃO estão em vm-> (o corrente é marcado pelo
 * gc_coleta normal). Ou seja: o MAIN salvo (quando uma fibra é a corrente) e
 * toda fibra suspensa que não seja a corrente. */
void ps_vm_fib_marca_gc(VM *vm)
{
    if (vm->fib_atual) {   /* uma fibra é a corrente -> o MAIN está salvo em m_* */
        for (int i = 0; i < vm->m_sp; i++)         marca_valor(vm, &vm->m_stack[i]);
        for (int i = 0; i < vm->m_locals_top; i++) marca_valor(vm, &vm->m_locals[i]);
        /* As closures dos frames do MAIN também: elas só existem ali (o CALL
         * já as tirou da pilha de valores). Enquanto uma fibra rodava, só a
         * pilha e os locais do MAIN eram marcados. O MAIN cedeu numa saída
         * pro C, que publica `frames[fp].cl` (PUBLICA_FRAME): todo registro
         * abaixo de `frame_topo` descreve um frame vivo. */
        for (int i = 0; i < vm->m_frame_topo && i < vm->m_frames_teto; i++)
            if (vm->m_frames[i].cl) marca_obj(vm, (Obj *)vm->m_frames[i].cl);
        marca_valor(vm, &vm->m_jk_req);
    }
    for (int i = 0; i < g_nfibs; i++) {
        Fiber *f = g_fibs[i];
        if (!f->usada) continue;
        /* o alvo e os argumentos da async ficam vivos até o corpo terminar */
        if (f->kind == FIB_ASYNC) {
            marca_valor(vm, &f->a_alvo.self);
            if (f->a_alvo.cl) marca_obj(vm, (Obj *)f->a_alvo.cl);
            marca_valor(vm, &f->a_pos);
            marca_valor(vm, &f->a_kwn);
            marca_valor(vm, &f->a_kwv);
            /* E O FUTURE. Faltava: um future que o programa não alcança mais
             * era COLETADO enquanto a fibra dele ainda ia escrever o resultado
             * nele — `heap-use-after-free` confirmado com o ASan dentro do
             * jinker (escrita no campo `valor`, 16 bytes no offset 352 de
             * 368). Enquanto a fibra vive, o future dela é raiz. */
            if (f->fut) marca_obj(vm, (Obj *)f->fut);
        }
        if (f == vm->fib_atual) continue;   /* a corrente é marcada via vm->stack */
        for (int k = 0; k < f->sp; k++)         marca_valor(vm, &f->stack[k]);
        for (int k = 0; k < f->locals_top; k++) marca_valor(vm, &f->locals[k]);
        for (int k = 0; k < f->frame_topo && k < FIB_FRAMES; k++)
            if (f->frames[k].cl) marca_obj(vm, (Obj *)f->frames[k].cl);
        marca_valor(vm, &f->jk_req);
    }
    /* os futures com erro que ninguém leu: raízes até serem lidos ou
     * avisados. Os já lidos saem da lista aqui — daí em diante valem as
     * referências do programa, como qualquer objeto. */
    int w = 0;
    for (int i = 0; i < g_nfuts_erro; i++) {
        if (g_futs_erro[i]->erro_lido) continue;
        marca_obj(vm, (Obj *)g_futs_erro[i]);
        g_futs_erro[w++] = g_futs_erro[i];
    }
    g_nfuts_erro = w;
}

/* Erro de tarefa `async` que NINGUÉM leu.
 *
 * A exceção de uma tarefa fica guardada no future até alguém dar `await`. Se o
 * programa termina sem aguardar, ela sumia: tarefa quebrava e o programa saía
 * 0, calado. Erro é erro — sai no stderr, com a mensagem original. Quem quer
 * tratar continua usando `await`, que é onde o erro é capturável. */
/* Devolve quantos erros avisou: o fim do programa usa pra sair com 1 — um
 * traceback no stderr com "exit code 0" embaixo fazia o CI aprovar a falha. */
int ps_vm_avisa_futures_com_erro(VM *vm)
{
    int avisados = 0;
    /* a lista de raízes (ver `fut_guarda_erro`), e não o heap: o future de
     * uma `tarefa()` solta não é alcançável pelo programa, e o GC o levava
     * antes de o aviso chegar nele */
    for (int i = 0; i < g_nfuts_erro; i++) {
        PSFuturo *f = g_futs_erro[i];
        if (!f->erro || f->erro_lido) continue;
        f->erro_lido = 1;
        fflush(stdout);
        fprintf(stderr, "%s: %s\n", f->erro_tipo[0] ? f->erro_tipo : "RuntimeError", f->erro_msg);
        /* onde quebrou: os quadros de dentro da tarefa, o `raise` por último
         * (saía só o tipo e a mensagem, sem linha nenhuma) */
        for (int k = 0; k < f->ntb; k++) {
            int pi = f->tb[k].proto;
            if (pi < 0 || pi >= vm->nprotos || f->tb[k].linha <= 0) continue;
            Proto *pe = &vm->protos[pi];
            const char *arq = pe->arquivo && pe->arquivo[0] ? pe->arquivo
                            : (vm->nome_script[0] ? vm->nome_script : "<script>");
            if (ps_gancho_quadro) ps_gancho_quadro(arq, f->tb[k].linha, f->tb[k].col);
            else fprintf(stderr, "  em %s, linha %d\n", arq, f->tb[k].linha);
        }
        fprintf(stderr, "  em tarefa async que ninguem aguardou (sem `await`)\n");
        fflush(stderr);
        avisados++;
    }
    return avisados;
}

/* "Mensagem (linha N)", com N a linha do `raise` de dentro da tarefa (o
 * último quadro do traceback dela), se a mensagem ainda não tem linha. */
static void fut_msg_com_linha(SBuf *b, const PSFuturo *fu)
{
    sb_txt(b, fu->erro_msg);
    size_t n = strlen(fu->erro_msg);
    int ja_tem = n > 0 && fu->erro_msg[n - 1] == ')' && strstr(fu->erro_msg, " (linha ") != NULL;
    int linha = fu->ntb > 0 ? fu->tb[fu->ntb - 1].linha : 0;
    if (!ja_tem && linha > 0) {
        char t[32];
        snprintf(t, sizeof(t), " (linha %d)", linha);
        sb_txt(b, t);
    }
}

/* O `gather` e o `await` de uma lista esperam TODAS as tarefas antes de
 * qualquer erro subir. O caminho sem erro fica no laço de quem espera
 * (`nativa_gather` e o `AWAIT` de lista), como sempre foi; na primeira tarefa
 * que falha (`primeiro`, na posição `k0` do valor `i0`), este aqui continua
 * dali: espera as que faltam e levanta. `vals` são os n valores; uma lista
 * (e, com `tuplas`, uma tupla) conta pelos itens, relidos a cada volta porque
 * a tarefa que roda no meio pode mexer nela. Resolver um future já roda TODOS
 * os prontos (o escalonador não para num só): é a concorrência.
 *
 * Levanta o erro da PRIMEIRA (na ordem), com o traceback dela, e as outras na
 * frase: `tarefa 1 (linha 3); mais 1 tarefa do gather falhou: Quebrou:
 * tarefa 2 (linha 3)`. Todas foram aguardadas: nenhuma sai depois como "sem
 * await", e nenhum erro some (decisão dele, 2026-10-09). Parar na primeira
 * deixava as outras rodando, e o erro delas saía no fim como de tarefa "sem
 * await", com o programa saindo 1 mesmo com o catch em volta.
 *
 * A primeira e as outras que falham ficam presas como raiz: a tarefa que roda
 * no meio pode tirar o future da lista, e o GC o levaria (o espaço pra guardar
 * a próxima é feito ANTES de resolvê-la, pra guardar não alocar). A mesma
 * tarefa repetida (`gather(f, f)`) conta uma vez só, pela geração desta
 * espera. Fora do caminho quente: chamar uma função a cada espera custava 83
 * instruções num `await [a, b]` sem tarefa nenhuma (+6,7%, medido). */
static uint64_t g_espera_ger;

__attribute__((noinline, cold)) int ps_vm_fut_espera_resto(VM *vm, Value *vals, int n, int tuplas,
                                                            int i0, int k0, PSFuturo *primeiro,
                                                            const char *quem)
{
    uint64_t ger = ++g_espera_ger;
    if (ps_vm_fixa_raiz(vm, MK_OBJ(primeiro)) != 0) BERRO(vm, "RuntimeError", "estouro da pilha");
    PSList *falhas = ps_vm_lista_com_cap(vm, 4, OBJ_LIST);
    if (!falhas) { vm->sp--; BERRO(vm, "MemoryError", "sem memoria"); }
    if (ps_vm_fixa_raiz(vm, MK_OBJ(falhas)) != 0) { vm->sp--; BERRO(vm, "RuntimeError", "estouro da pilha"); }
    primeiro->visto = ger;
    for (int i = i0; i < n; i++) {
        int seq = EH_LIST(vals[i]) || (tuplas && EH_TUPLA(vals[i]));
        int nk = seq ? COMO_LIST(vals[i])->len : 1;
        for (int k = i == i0 ? k0 + 1 : 0; k < nk; k++) {
            if (seq && k >= COMO_LIST(vals[i])->len) break;
            Value a = seq ? COMO_LIST(vals[i])->itens[k] : vals[i];
            if (!EH_FUTURO(a)) continue;
            if (falhas->len >= falhas->cap && ps_vm_cresce_lista(vm, falhas) != 0) {
                vm->sp -= 2;
                BERRO(vm, "MemoryError", "sem memoria");
            }
            PSFuturo *fu = COMO_FUTURO(a);
            if (fut_resolve(vm, fu) == 0 || fu->visto == ger) continue;
            fu->visto = ger;
            falhas->itens[falhas->len++] = a;
        }
    }
    /* Uma falha só: a mensagem dela, como no `await` de uma tarefa (a linha
     * vem do traceback, e o `catch` a carimba). Mais de uma: a primeira com
     * a linha dela, e as outras. */
    SBUF_AUTO b = {0};
    int mais = falhas->len;
    if (mais > 0) {
        fut_msg_com_linha(&b, primeiro);
        char t[96];
        snprintf(t, sizeof(t), "; mais %d tarefa%s do %s falh%s: ", mais,
                 mais == 1 ? "" : "s", quem, mais == 1 ? "ou" : "aram");
        sb_txt(&b, t);
        for (int k = 0; k < falhas->len; k++) {
            PSFuturo *fu = COMO_FUTURO(falhas->itens[k]);
            if (k > 0) sb_txt(&b, "; ");
            sb_txt(&b, fu->erro_tipo[0] ? fu->erro_tipo : "RuntimeError");
            sb_txt(&b, ": ");
            fut_msg_com_linha(&b, fu);
        }
        sb_bytes(&b, "", 1);
    }
    snprintf(vm->erro, sizeof(vm->erro), "%s", b.b ? b.b : primeiro->erro_msg);
    snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "%s",
             primeiro->erro_tipo[0] ? primeiro->erro_tipo : "RuntimeError");
    fut_passa_traceback(vm, primeiro);
    vm->sp -= 2;   /* solta `primeiro` e `falhas` da raiz */
    return -1;
}


/* ── Fase 6b: geradores e o fecho dos donos ─────────────────────────── */

/* O gerador nasce com os locais UNSET: quem chama liga os argumentos em
 * `g->locais` com o `liga_args` — o mesmo binding de qualquer chamada. */
PSGerador *ps_vm_novo_gerador(VM *vm, int32_t proto)
{
    Proto *pr = &vm->protos[proto];
    PSGerador *g = calloc(1, sizeof(PSGerador));
    if (!g) return NULL;
    g->obj.type = OBJ_GERADOR; g->obj.marked = 0;
    g->obj.next = vm->objetos; vm->objetos = (Obj *)g;
    g->proto = proto;
    g->ip = 0;
    g->nlocais = pr->nlocals > 0 ? pr->nlocals : 1;
    g->npilha = 0;
    g->estado = GER_NOVO;
    g->rodando = 0;
    g->handlers = NULL;
    g->nh = 0;
    g->cap_handlers = 0;
    g->cl = NULL;          /* preenchido pelo CALL quando a geradora captura */
    g->dono = 0;
    g->idx_aberto = -1;
    /* pilha do gerador dimensionada como a cota do CALL: cada instrução
     * empilha no máximo um valor */
    int32_t cap_pilha = pr->ncode / 2 + 8;
    g->locais = calloc((size_t)g->nlocais, sizeof(Value));
    g->pilha  = calloc((size_t)cap_pilha, sizeof(Value));
    /* O gerador JÁ entrou em `vm->objetos` lá em cima, então o finalizador vai
     * passar por ele mesmo com a construção falhando. Liberar sem zerar deixa
     * ponteiro pendurado que o `fin_gerador` libera de novo — liberação dupla
     * confirmada pela varredura de falha de alocação (`make oom`, gerador,
     * alocações 83 e 84). Zerar o tamanho também: é o que o finalizador usa
     * pra descontar de `vm->alocado`. */
    if (!g->locais || !g->pilha) {
        free(g->locais); g->locais = NULL;
        free(g->pilha);  g->pilha  = NULL;
        g->nlocais = 0;  g->npilha = 0;
        return NULL;
    }
    for (int32_t k = 0; k < g->nlocais; k++) g->locais[k] = MK_UNSET();
    vm->alocado += sizeof(PSGerador) + sizeof(Value) * (size_t)(g->nlocais + cap_pilha);
    return g;
}

/* O registro dos geradores suspensos com `try`/`using` aberto (`vm->
 * ger_abertos`): entra quem cede com handler, sai quem termina ou fecha
 * (troca com o último, pela posição guardada no próprio gerador). */
static int ger_aberto_poe(VM *vm, PSGerador *g)
{
    if (vm->n_ger_abertos >= vm->cap_ger_abertos) {
        int nc = vm->cap_ger_abertos ? vm->cap_ger_abertos * 2 : 16;
        PSGerador **nv = realloc(vm->ger_abertos, sizeof(PSGerador *) * (size_t)nc);
        if (!nv) return -1;
        vm->ger_abertos = nv; vm->cap_ger_abertos = nc;
    }
    g->idx_aberto = vm->n_ger_abertos;
    vm->ger_abertos[vm->n_ger_abertos++] = g;
    return 0;
}

void ps_vm_ger_aberto_tira(VM *vm, PSGerador *g)
{
    int32_t i = g->idx_aberto;
    if (i < 0 || i >= vm->n_ger_abertos || vm->ger_abertos[i] != g) { g->idx_aberto = -1; return; }
    PSGerador *ult = vm->ger_abertos[--vm->n_ger_abertos];
    vm->ger_abertos[i] = ult;
    ult->idx_aberto = i;
    g->idx_aberto = -1;
}

/* Roda até o próximo `yield`. Devolve 1 se cedeu (com o valor em `out`),
 * 0 se o gerador acabou, -1 em erro (com o traceback de dentro do gerador
 * passado adiante: o erro aponta a linha do `raise`, não só a de quem
 * consome). */
int ps_vm_ger_retoma(VM *vm, PSGerador *g, Value *out)
{
    if (g->estado == GER_FIM) return 0;
    if (g->rodando) {
        snprintf(vm->erro, sizeof(vm->erro), "generator already executing");
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "ValueError");
        return -1;
    }
    Proto *pr = &vm->protos[g->proto];
    int fp0 = vm->frame_topo, sp0 = vm->sp, lb0 = vm->locals_top;
    /* Retomar aninha um `vm_executa_base` na pilha do C: um gerador que
     * consome outro gerador dele mesmo (`for each x in g(n + 1)`) descia a
     * pilha do C sem gastar frame da VM e morria com SIGSEGV. Medido ANTES de
     * mexer no estado, pro gerador continuar retomável depois do erro. */
    if (fp0 + 1 >= vm->frames_teto || ps_pilha_apertada()) { snprintf(vm->erro, sizeof(vm->erro), "maximum recursion depth exceeded");
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "RecursionError"); return -1; }
    if (lb0 + pr->nlocals >= vm->locals_teto) { snprintf(vm->erro, sizeof(vm->erro), "maximum recursion depth exceeded");
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "RecursionError"); return -1; }
    /* a pilha salva do gerador (`npilha`) já está dentro de `pilha_max`: é a
     * profundidade que o código alcança a partir de `sp0` */
    if (sp0 + pr->pilha_max + 8 >= vm->stack_teto) {
        if (pr->pilha_max + 8 >= vm->stack_teto)
            snprintf(vm->erro, sizeof(vm->erro), "pilha de valores insuficiente (%d valores)", pr->pilha_max);
        else
            snprintf(vm->erro, sizeof(vm->erro), "maximum recursion depth exceeded");
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "RecursionError"); return -1;
    }

    /* descongela: locais e pilha voltam pros pools da VM */
    memcpy(&vm->locals[lb0], g->locais, sizeof(Value) * (size_t)pr->nlocals);
    if (g->npilha > 0) memcpy(&vm->stack[sp0], g->pilha, sizeof(Value) * (size_t)g->npilha);

    int ativo_salvo = vm->ger_ativo;
    Value *loc_salvo = vm->ger_locais, *pil_salvo = vm->ger_pilha;
    int32_t ip_salvo = vm->ger_ip, np_salvo = vm->ger_npilha;

    vm->ger_ativo = 1;
    vm->ger_cedeu = 0;
    vm->ger_ip = g->ip;
    vm->ger_npilha = g->npilha;
    vm->ger_locais = g->locais;
    vm->ger_pilha = g->pilha;
    Handler *h_salvo = vm->ger_handlers;
    int hn_salvo = vm->ger_nh, hc_salvo = vm->ger_cap_h;
    vm->ger_handlers = g->handlers;
    vm->ger_nh = g->nh;
    vm->ger_cap_h = g->cap_handlers;
    g->rodando = 1;

    Value r;
    int rc = vm_executa_base(vm, g->proto, NULL, -1, NULL, NULL, 0, NULL, 0, 0, fp0, sp0, lb0, g->cl, &r);
    int cedeu = vm->ger_cedeu;
    /* lê o estado ANTES de restaurar os campos de transporte */
    if (cedeu) {
        g->ip = vm->ger_ip;
        g->npilha = vm->ger_npilha;
        /* o YIELD pode ter realocado o array de handlers */
        g->handlers = vm->ger_handlers;
        g->nh = vm->ger_nh;
        g->cap_handlers = vm->ger_cap_h;
    } else {
        g->handlers = vm->ger_handlers;
        g->cap_handlers = vm->ger_cap_h;
        g->nh = 0;
    }

    g->rodando = 0;
    vm->ger_ativo = ativo_salvo;
    vm->ger_locais = loc_salvo;
    vm->ger_pilha = pil_salvo;
    vm->ger_ip = ip_salvo;
    vm->ger_npilha = np_salvo;
    vm->ger_handlers = h_salvo;
    vm->ger_nh = hn_salvo;
    vm->ger_cap_h = hc_salvo;
    vm->sp = sp0; vm->locals_top = lb0; vm->frame_topo = fp0;

    /* o gerador retomado só falha pelo `erro_runtime` dele, que monta o
     * `vm->tb` na hora: o traceback é sempre deste erro, e vai adiante */
    if (rc != 0) {
        if (g->idx_aberto >= 0) ger_aberto_tira(vm, g);
        tb_dentro_poe(vm); g->estado = GER_FIM; return -1;
    }
    if (!cedeu) {
        if (g->idx_aberto >= 0) ger_aberto_tira(vm, g);
        g->estado = GER_FIM; return 0;
    }
    g->estado = GER_SUSPENSO;
    /* suspenso com `try`/`using` aberto: tem o que rodar ao fechar */
    if (g->nh > 0) {
        if (g->idx_aberto < 0 && ger_aberto_poe(vm, g) != 0) {
            snprintf(vm->erro, sizeof(vm->erro), "sem memoria ao suspender o gerador");
            snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "MemoryError");
            return -1;
        }
    } else if (g->idx_aberto >= 0) {
        ger_aberto_tira(vm, g);
    }
    *out = r;
    return 1;
}

/* Fecha um gerador suspenso (o `for each` dono saiu antes do fim, ou o fim
 * do programa): ele volta no `yield` em que parou com o sinal
 * `<gerador.fecha>`, que nenhum `catch` pega, e os `finally` e os `using`
 * abertos rodam. Sem `try`/`using` aberto não há o que rodar: só acaba.
 * 0 = fechou; -1 = o `finally` levantou outro erro (ou fez `sys.exit`), que
 * sobe; o `yield` dentro do `finally` enquanto fecha é RuntimeError. */
int ps_vm_ger_fecha(VM *vm, PSGerador *g)
{
    if (g->rodando) return 0;
    if (g->estado != GER_SUSPENSO || g->nh == 0) {
        if (g->idx_aberto >= 0) ger_aberto_tira(vm, g);
        g->estado = GER_FIM;
        return 0;
    }
    vm->ger_fechando = 1;
    Value item;
    int r = ger_retoma(vm, g, &item);
    vm->ger_fechando = 0;
    if (r < 0) {
        if (strcmp(vm->erro_tipo, PS_TIPO_FECHA) != 0) return -1;
        vm->erro[0] = '\0'; vm->erro_tipo[0] = '\0';
        vm->import_falhou = 0;      /* a marca do traceback era deste sinal */
        return 0;
    }
    if (r == 1) {
        if (g->idx_aberto >= 0) ger_aberto_tira(vm, g);
        g->estado = GER_FIM;
        snprintf(vm->erro, sizeof(vm->erro), "o gerador fez yield enquanto era fechado (yield dentro do finally)");
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "RuntimeError");
        return -1;
    }
    return 0;
}

/* O erro (ou o `sys.exit`, ou o fecho de outro gerador) sai de laços donos de
 * gerador (ITER_DONO): os geradores deles, na faixa [de, ate) da pilha que o
 * `erro_runtime` vai descartar, fecham agora, do mais de dentro pro de fora,
 * e o `finally` deles roda. O erro que está saindo segue como estava, com o
 * traceback de dentro; se um desses `finally` levantar outro erro, é o novo
 * que segue (como o `finally` que levanta). Fora do laço da VM: só o caminho
 * de erro paga a varredura. */
__attribute__((noinline, cold)) int ps_vm_fecha_donos_na_faixa(VM *vm, Value *pilha, int de, int ate, int fp, PSClosure *cl)
{
    int mudou = 0, sp_antes = vm->sp, publicou = 0;
    for (int k = ate - 1; k >= de; k--) {
        Value v = pilha[k];
        if (!EH_GERADOR(v) || !COMO_GER(v)->dono) continue;
        PSGerador *g = COMO_GER(v);
        g->dono = 0;
        if (!publicou) {
            /* a faixa fica viva (raiz) e o fecho roda por cima dela */
            vm->sp = ate;
            if (fp >= 0) { vm->frame_topo = fp + 1; vm->frames[fp].cl = cl; }
            publicou = 1;
        }
        static char erro[sizeof(((VM *)0)->erro)], tipo[sizeof(((VM *)0)->erro_tipo)];
        static char mt[sizeof(((VM *)0)->tb_mod_tipo)], mm[sizeof(((VM *)0)->tb_mod_msg)];
        static char tbm[sizeof(((VM *)0)->tb_mod)];
        memcpy(erro, vm->erro, sizeof erro);
        memcpy(tipo, vm->erro_tipo, sizeof tipo);
        memcpy(mt, vm->tb_mod_tipo, sizeof mt);
        memcpy(mm, vm->tb_mod_msg, sizeof mm);
        memcpy(tbm, vm->tb_mod, sizeof tbm);
        int ntbm = vm->ntb_mod, falhou = vm->import_falhou, codigo = vm->codigo_saida;
        if (ger_fecha(vm, g) != 0) { mudou = 1; continue; }   /* o erro novo é o que segue */
        memcpy(vm->erro, erro, sizeof erro);
        memcpy(vm->erro_tipo, tipo, sizeof tipo);
        memcpy(vm->tb_mod_tipo, mt, sizeof mt);
        memcpy(vm->tb_mod_msg, mm, sizeof mm);
        memcpy(vm->tb_mod, tbm, sizeof tbm);
        vm->ntb_mod = ntbm; vm->import_falhou = falhou; vm->codigo_saida = codigo;
    }
    vm->sp = sp_antes;
    return mudou;
}

/* O erro sai desta execução sem handler: os geradores donos de laços dela
 * fecham agora. O traceback já está montado; se um `finally` deles levantar
 * outro erro, é o novo que sobe, com os quadros dele. */
__attribute__((noinline, cold)) void ps_vm_fecha_donos_ao_sair(VM *vm, int de, int ate)
{
    vm->relanca = 0;
    if (ate <= de) return;
    static char tb[sizeof(((VM *)0)->tb)];
    memcpy(tb, vm->tb, sizeof tb);
    int ntb = vm->ntb;
    if (fecha_donos_na_faixa(vm, vm->stack, de, ate, -1, NULL)) {
        vm->ntb = vm->ntb_mod < 64 ? vm->ntb_mod : 64;
        for (int i = 0; i < vm->ntb; i++) {
            vm->tb[i].proto = vm->tb_mod[i].proto; vm->tb[i].linha = vm->tb_mod[i].linha; vm->tb[i].col = vm->tb_mod[i].col;
        }
        vm->import_falhou = 0;
        return;
    }
    memcpy(vm->tb, tb, sizeof tb);
    vm->ntb = ntb;
}


/* ── Fase 6c: `os.cmd`/`os.run`: drenar e esperar o processo ──────────── */

/* O programa não pôde ser disparado (não existe, sem permissão): o erro sai
 * como o `[Errno N] ...` padrão, com o TIPO `IOError` porque
 * docs/os/run/run.md:73 fixa ("`os.run` **levanta `IOError`**") e o exemplo
 * de lá é um `catch (IOError e)`. */
static int proc_nao_disparou(VM *vm, int err, const char *prog)
{
    ps_vm_erro_sistema(vm, err, prog ? prog : "", NULL);
    snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "IOError");
    return -1;
}

/* O texto do `capture=True`: sem as quebras e espaços das pontas, e
 * `stdout` vazio cai pro `stderr` — comando que falhou tem a mensagem lá, e
 * devolver vazio esconderia o motivo. */
static int devolve_saida(VM *vm, SBuf *so, SBuf *se, Value *out)
{
    SBuf *escolhido = so;
    int fim = so->n;
    while (fim > 0 && (so->b[fim-1] == '\n' || so->b[fim-1] == ' ' || so->b[fim-1] == '\t' || so->b[fim-1] == '\r')) fim--;
    if (fim == 0) {
        escolhido = se;
        fim = se->n;
        while (fim > 0 && (se->b[fim-1] == '\n' || se->b[fim-1] == ' ' || se->b[fim-1] == '\t' || se->b[fim-1] == '\r')) fim--;
    }
    int ini = 0;
    while (ini < fim && (escolhido->b[ini] == '\n' || escolhido->b[ini] == ' ')) ini++;
    return ps_vm_devolve_texto(vm, out, escolhido->b ? escolhido->b + ini : "", fim - ini);
}

#if !defined(PS_SO_WINDOWS)
/* Se o `execvp` falhar (programa inexistente), o filho manda o errno pelo
 * exec-error pipe (FD_CLOEXEC: exec bem-sucedido fecha o cano e o pai lê 0
 * bytes). Espelha o FileNotFoundError que o subprocess do os_lib levanta —
 * `os.run(["nao_existe"])` erra IOError nos dois motores, não devolve Null. */
static int checa_exec_erro(VM *vm, int rfd, const char *prog)
{
    int err = 0;
    ssize_t r = read(rfd, &err, sizeof(err));
    close(rfd);
    if (r == (ssize_t)sizeof(err) && err != 0) return proc_nao_disparou(vm, err, prog);
    return 0;
}

/* Lê tudo que o processo escreveu. `stdout` vazio cai pro `stderr`: comando
 * que falhou tem a mensagem lá, e devolver vazio esconderia o motivo. */

/* Drena os dois canos do filho e espera ele terminar. Roda numa THREAD (pelo
 * `fib_offload`), então não toca na VM: só fds, SBuf e waitpid.
 *
 * OS DOIS CANOS AO MESMO TEMPO, com poll(). Antes era `while(read(stdout))`
 * até o fim e SÓ DEPOIS o stderr. O cano tem 64 KB: um comando que escreve
 * mais que isso no stderr antes de o stdout acabar trava o filho na escrita, o
 * filho nunca fecha o stdout, e o pai fica esperando para sempre. Não é
 * lentidão, é impasse — medido: 200 KB no stderr e o `pool` pendurou até o
 * timeout matar.
 *
 * E o TETO: os dois buffers cresciam sem limite, então a saída inteira do
 * comando virava RSS do processo. Instalar um pacote grande derrubava a
 * máquina por falta de memória. Passando do teto, o erro diz o que fazer em
 * vez de o sistema matar o processo. */
typedef struct {
    int    fds[2];
    SBuf  *destino[2];
    pid_t  pid;
    int    st;
    int    estourou;
} DrenaProc;

static void drena_proc_off(void *v)
{
    DrenaProc *d = (DrenaProc *)v;
    char buf[65536];
    int vivos = 2;
    while (vivos > 0 && !d->estourou) {
        struct pollfd pf[2];
        int np = 0, idx[2];
        for (int k = 0; k < 2; k++)
            if (d->fds[k] >= 0) { pf[np].fd = d->fds[k]; pf[np].events = POLLIN; pf[np].revents = 0; idx[np] = k; np++; }
        if (np == 0) break;
        if (poll(pf, (nfds_t)np, -1) < 0) { if (errno == EINTR) continue; break; }
        for (int j = 0; j < np; j++) {
            if (!(pf[j].revents & (POLLIN | POLLHUP | POLLERR))) continue;
            int k = idx[j];
            ssize_t r = read(d->fds[k], buf, sizeof(buf));
            if (r > 0) {
                if (sb_bytes(d->destino[k], buf, (int)r) != 0) { d->estourou = 1; break; }
            } else if (r == 0 || (r < 0 && errno != EINTR)) {
                close(d->fds[k]); d->fds[k] = -1; vivos--;
            }
        }
    }
    /* Falta de memória de verdade: continua DRENANDO e jogando fora, senão o
     * filho fica travado na escrita e o waitpid abaixo nunca volta —
     * trocaríamos um impasse por outro. */
    if (d->estourou)
        for (int k = 0; k < 2; k++)
            while (d->fds[k] >= 0) {
                ssize_t r = read(d->fds[k], buf, sizeof(buf));
                if (r > 0) continue;
                if (r < 0 && errno == EINTR) continue;
                close(d->fds[k]); d->fds[k] = -1; vivos--;
            }
    for (int k = 0; k < 2; k++) if (d->fds[k] >= 0) close(d->fds[k]);
    waitpid(d->pid, &d->st, 0);
}

/* Espera um filho terminar sem travar as outras fibras. */
typedef struct { pid_t pid; int st; } EsperaProc;
static void espera_proc_off(void *v)
{
    EsperaProc *e = (EsperaProc *)v;
    waitpid(e->pid, &e->st, 0);
}

int ps_vm_roda_processo(VM *vm, const char *cmd_sh, char *const *argv_,
                         int capturar, Value *out)
{
    /* exec-error pipe: o child escreve errno aqui se o exec falhar */
    int ep[2];
    if (pipe(ep) != 0) BERRO(vm, "RuntimeError", "sem pipe");
    fcntl(ep[0], F_SETFD, FD_CLOEXEC);
    fcntl(ep[1], F_SETFD, FD_CLOEXEC);

    if (!capturar) {
        pid_t pid = fork();
        if (pid < 0) { close(ep[0]); close(ep[1]); BERRO(vm, "RuntimeError", "nao consegui criar processo"); }
        if (pid == 0) {
            close(ep[0]);
            proc_filho_limpa(ep[1]);
            if (cmd_sh) execl("/bin/sh", "sh", "-c", cmd_sh, (char *)NULL);
            else        execvp(argv_[0], argv_);
            int err = errno;
            if (write(3, &err, sizeof(err)) < 0) { /* filho sai a seguir; nada a tratar */ }
            _exit(127);
        }
        close(ep[1]);
        if (checa_exec_erro(vm, ep[0], cmd_sh ? NULL : argv_[0]) != 0) {
            int st; waitpid(pid, &st, 0);
            return -1;
        }
        EsperaProc e; e.pid = pid; e.st = 0;
        ps_vm_fib_offload(vm, espera_proc_off, &e);   /* não trava as outras fibras */
        *out = MK_NULL();
        return 0;
    }

    int po[2], pe[2];
    if (pipe(po) != 0) { close(ep[0]); close(ep[1]); BERRO(vm, "RuntimeError", "sem pipe"); }
    if (pipe(pe) != 0) { close(ep[0]); close(ep[1]); close(po[0]); close(po[1]); BERRO(vm, "RuntimeError", "sem pipe"); }
    pid_t pid = fork();
    if (pid < 0) { close(ep[0]); close(ep[1]); close(po[0]); close(po[1]); close(pe[0]); close(pe[1]);
                   BERRO(vm, "RuntimeError", "nao consegui criar processo"); }
    if (pid == 0) {
        close(ep[0]);
        dup2(po[1], 1); dup2(pe[1], 2);
        close(po[0]); close(po[1]); close(pe[0]); close(pe[1]);
        proc_filho_limpa(ep[1]);
        if (cmd_sh) execl("/bin/sh", "sh", "-c", cmd_sh, (char *)NULL);
        else        execvp(argv_[0], argv_);
        int err = errno;
        if (write(3, &err, sizeof(err)) < 0) { /* filho sai a seguir; nada a tratar */ }
        _exit(127);
    }
    close(po[1]); close(pe[1]); close(ep[1]);
    if (checa_exec_erro(vm, ep[0], cmd_sh ? NULL : argv_[0]) != 0) {
        close(po[0]); close(pe[0]);
        int st; waitpid(pid, &st, 0);
        return -1;
    }
    SBUF_AUTO so = {0};
    SBUF_AUTO se = {0};
    char buf[65536];

    /* OS DOIS CANOS AO MESMO TEMPO, com poll().
     *
     * Antes era `while(read(stdout))` até o fim e SÓ DEPOIS o stderr. O cano
     * tem 64 KB: um comando que escreve mais que isso no stderr antes de o
     * stdout acabar trava o filho na escrita, o filho nunca fecha o stdout, e
     * o pai fica esperando para sempre. Não é lentidão, é impasse — medido:
     * 200 KB no stderr e o `pool` pendurou até o timeout matar.
     *
     * E o TETO: os dois buffers cresciam sem limite, então a saída inteira do
     * comando virava RSS do processo. Instalar um pacote grande derrubava a
     * máquina por falta de memória. Passando do teto, o erro diz o que fazer
     * em vez de o sistema matar o processo. */
    (void)buf;
    DrenaProc dp;
    dp.fds[0] = po[0]; dp.fds[1] = pe[0];
    dp.destino[0] = &so; dp.destino[1] = &se;
    dp.pid = pid; dp.st = 0; dp.estourou = 0;
    /* A espera CEDE: dentro do jinker ou de um `async`, esperar o comando
     * terminar travava o worker inteiro — as outras requisições ficavam na
     * fila atrás de um `os.cmd`. */
    ps_vm_fib_offload(vm, drena_proc_off, &dp);
    if (dp.estourou) BERRO(vm, "MemoryError", "sem memoria");
    return devolve_saida(vm, &so, &se, out);
}

#else /* PS_SO_WINDOWS */


/* Windows: o mesmo contrato, pelo CreateProcess. Programa que não existe
 * falha já no disparo (o CreateProcess devolve o erro), sem o cano do erro de
 * exec do Linux. */
typedef struct {
    int      fds[2];
    SBuf    *destino[2];
    PsWProc *w;
    int      st;
    int      estourou;
} DrenaProc;

/* Um cano até o fim. Passando do teto continua LENDO e jogando fora: o filho
 * travado na escrita nunca terminaria. */
typedef struct { int fd; SBuf *destino; int estourou; } DrenaUm;
static void *drena_um(void *v)
{
    DrenaUm *d = (DrenaUm *)v;
    char buf[65536];
    for (;;) {
        int r = read(d->fd, buf, sizeof(buf));
        if (r > 0) {
            if (!d->estourou && sb_bytes(d->destino, buf, r) != 0) d->estourou = 1;
            continue;
        }
        if (r < 0 && errno == EINTR) continue;
        break;
    }
    close(d->fd);
    return NULL;
}

/* Os DOIS canos ao mesmo tempo (o impasse do stderr cheio está explicado no
 * ramo do Linux): o Windows não espera dois canos anônimos numa chamada só,
 * então o stderr é drenado numa thread e o stdout nesta. */
static void drena_proc_off(void *v)
{
    DrenaProc *d = (DrenaProc *)v;
    DrenaUm err = { d->fds[1], d->destino[1], 0 };
    DrenaUm sai = { d->fds[0], d->destino[0], 0 };
    pthread_t th;
    int com_thread = pthread_create(&th, NULL, drena_um, &err) == 0;
    if (!com_thread) {
        /* sem thread (falta de memória): drenar um cano de cada vez pode
         * travar; o comando é encerrado e o erro é o de memória */
        ps_w_proc_mata(d->w, 9);
        err.estourou = 1;
    }
    drena_um(&sai);
    if (com_thread) pthread_join(th, NULL);
    else drena_um(&err);
    d->estourou = sai.estourou || err.estourou;
    ps_w_proc_espera(d->w, &d->st);
}

typedef struct { PsWProc *w; int st; } EsperaProc;
static void espera_proc_off(void *v)
{
    EsperaProc *e = (EsperaProc *)v;
    ps_w_proc_espera(e->w, &e->st);
}

int ps_vm_roda_processo(VM *vm, const char *cmd_sh, char *const *argv_,
                         int capturar, Value *out)
{
    PsWProc w;
    if (!capturar) {
        if (ps_w_proc_cria(cmd_sh, argv_, -1, -1, -1, 0, &w) != 0)
            return proc_nao_disparou(vm, errno, cmd_sh ? NULL : argv_[0]);
        EsperaProc e; e.w = &w; e.st = 0;
        ps_vm_fib_offload(vm, espera_proc_off, &e);   /* não trava as outras fibras */
        ps_w_proc_solta(&w);
        *out = MK_NULL();
        return 0;
    }
    int po[2], pe[2];
    if (ps_w_cano(po) != 0) BERRO(vm, "RuntimeError", "sem pipe");
    if (ps_w_cano(pe) != 0) { close(po[0]); close(po[1]); BERRO(vm, "RuntimeError", "sem pipe"); }
    int rc = ps_w_proc_cria(cmd_sh, argv_, -1, po[1], pe[1], 0, &w);
    int e = errno;
    close(po[1]); close(pe[1]);
    if (rc != 0) {
        close(po[0]); close(pe[0]);
        return proc_nao_disparou(vm, e, cmd_sh ? NULL : argv_[0]);
    }
    SBUF_AUTO so = {0};
    SBUF_AUTO se = {0};
    DrenaProc dp;
    dp.fds[0] = po[0]; dp.fds[1] = pe[0];
    dp.destino[0] = &so; dp.destino[1] = &se;
    dp.w = &w; dp.st = 0; dp.estourou = 0;
    ps_vm_fib_offload(vm, drena_proc_off, &dp);
    ps_w_proc_solta(&w);
    if (dp.estourou) BERRO(vm, "MemoryError", "sem memoria");
    return devolve_saida(vm, &so, &se, out);
}
#endif /* PS_SO_WINDOWS */

