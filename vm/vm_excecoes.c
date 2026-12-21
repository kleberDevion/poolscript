/*
 * vm/vm_excecoes.c — tabela e casamento de excecoes, erros de sistema e o
 * guarda de quadros do traceback.
 *
 * Fase 5 do PLANO-VM-MODULAR.md: este codigo morava em `jinga_vm.c` e veio
 * para ca como MOVIMENTO — nenhuma linha de logica mudou. So o que atravessa
 * a fronteira ganhou o nome `ps_vm_*` e saiu de `static`.
 */
#include "jinga_vm_interno.h"
#include "ps_retornos.h"
#include "ps_vm.h"
#include <errno.h>

#define BERRO PS_VM_BERRO

/* Falha de SISTEMA (errno) → o par (tipo, mensagem).
 *
 * A taxonomia: cada errno frequente tem a SUA subclasse de
 * OSError e o resto cai no OSError puro. A mensagem é
 * `[Errno N] strerror: 'caminho'`, e `'a' -> 'b'` quando a
 * chamada tem dois caminhos (rename). `strerror` sai em inglês porque a VM
 * não chama setlocale(LC_MESSAGES).
 *
 * Antes TODO erro de sistema do módulo `os` saía como `TypeError` com texto em
 * português: `nao consegui criar '/tmp/x'`. Ninguém escreve
 * `catch (TypeError)` pra pasta já existente — e quem escrevesse pegava junto
 * `1 + "a"`, `len(5)` e aridade errada. */
/* ── HIERARQUIA DE EXCEÇÕES: a única lista ────────────────────────────────
 *
 * O tipo de uma exceção era uma string solta, digitada à mão em cada um dos
 * ~1000 sítios de erro, e o `catch` comparava os dois nomes por IGUALDADE
 * LITERAL. Duas consequências medidas no binário:
 *
 *   catch (Exception e)  não pegava NADA — nem erro de arquivo, nem
 *                        `1 + "a"`, nem um `raise ValueError` explícito
 *   catch (OSError e)    não pegava FileNotFoundError
 *
 * e o motor gera esses nomes de subclasse DE PROPÓSITO: `tipo_do_errno`
 * logo abaixo devolve `FileNotFoundError`, `PermissionError`,
 * `IsADirectoryError`. Nomes que só fazem sentido se o pai os pegasse.
 *
 * Aqui cada exceção é UMA LINHA: o nome e o PAI. `Exception` é a raiz e tem
 * pai NULL. Quem pergunta "este catch pega este erro?" chama `excecao_eh()`,
 * que sobe a cadeia — não existe um segundo lugar com a mesma resposta.
 *
 * Tipo levantado que NÃO estiver nesta tabela continua sendo pego pelo
 * `catch` do próprio nome e pelo `catch (e)` sem tipo: ninguém perde captura
 * que já tinha. A tabela só ACRESCENTA os pais que faltavam. */

const ExcLinha EXCECOES[33] = {
    { "Exception",            NULL },

    /* erro de sistema — os nomes que `tipo_do_errno` já emitia */
    { "OSError",              "Exception" },
    { "FileExistsError",      "OSError" },
    { "FileNotFoundError",    "OSError" },
    { "IsADirectoryError",    "OSError" },
    { "NotADirectoryError",   "OSError" },
    { "PermissionError",      "OSError" },
    { "NetworkError",         "OSError" },
    /* `IOError` fica IRMÃO de OSError, não pai nem filho: a doc do `open()`
     * promete, com teste, que `catch (IOError e)` NÃO pega FileNotFoundError.
     * Pendurar um no outro mudaria comportamento documentado. */
    { "IOError",              "Exception" },

    { "LookupError",          "Exception" },
    { "IndexError",           "LookupError" },
    { "KeyError",             "LookupError" },

    { "ArithmeticError",      "Exception" },
    { "ZeroDivisionError",    "ArithmeticError" },
    { "OverflowError",        "ArithmeticError" },

    { "ValueError",           "Exception" },
    { "UnicodeError",         "ValueError" },
    { "UnicodeDecodeError",   "UnicodeError" },
    { "UnicodeEncodeError",   "UnicodeError" },
    { "AttributedValueError", "ValueError" },
    { "ConversionError",      "ValueError" },

    { "RuntimeError",         "Exception" },
    { "RecursionError",       "RuntimeError" },

    { "TypeError",            "Exception" },
    { "AttributeError",       "Exception" },
    { "NameError",            "Exception" },
    { "ImportError",          "Exception" },
    { "MemoryError",          "Exception" },
    { "AssertionError",       "Exception" },
    { "SyntaxError",          "Exception" },
    { "NotImplementedError",  "RuntimeError" },
    { "TimeoutError",         "OSError" },
    { "DatabaseError",        "Exception" },
};

int ps_vm_tipo_eh_excecao(int64_t t)
{
    return t >= TIPO_EXC_BASE && t < TIPO_EXC_BASE + N_EXCECOES;
}

/* posição do nome em EXCECOES[], ou -1: é o que liga o global `ValueError` */
int64_t ps_vm_excecao_indice(const char *nome)
{
    for (int64_t k = 0; k < N_EXCECOES; k++)
        if (strcmp(EXCECOES[k].nome, nome) == 0) return k;
    return -1;
}

static const char *excecao_pai(const char *nome)
{
    if (!nome) return NULL;
    for (size_t i = 0; i < sizeof(EXCECOES) / sizeof(EXCECOES[0]); i++)
        if (strcmp(EXCECOES[i].nome, nome) == 0) return EXCECOES[i].pai;
    /* Os 251 nomes de erro do postgres vivem na tabela SQLSTATE de
     * `ps_pgerr.h` e todos são `DatabaseError`. Perguntar a ela é o que evita
     * uma segunda cópia da lista aqui — e sem esta linha `catch (DatabaseError
     * e)` não pegava `UniqueViolation`, enquanto a MESMA violação de UNIQUE no
     * sqlite já dava `DatabaseError`: o tipo mudava conforme o driver. */
    if (ps_db_eh_nome_erro(nome)) return "DatabaseError";
    return NULL;   /* fora da tabela: só casa pelo próprio nome */
}

/* `catch (pedido e)` pega um erro do tipo `levantado`? Sobe a cadeia de pais.
 * O limite de voltas é a própria tabela: ciclo escrito por engano para, em vez
 * de pendurar a VM. */
int ps_vm_excecao_eh(const char *levantado, const char *pedido)
{
    if (!levantado || !pedido) return 0;
    /* os sinais internos (`<sys.exit>`, `<gerador.fecha>`) casam entre si: é
     * a pergunta do `catch` sem tipo, "isto é um sinal que eu deixo passar?" */
    if (levantado[0] == '<' && pedido[0] == '<') return 1;
    size_t teto = sizeof(EXCECOES) / sizeof(EXCECOES[0]) + 1;
    for (const char *t = levantado; t && teto--; t = excecao_pai(t))
        if (strcmp(t, pedido) == 0) return 1;
    return 0;
}

/* A mesma regra pro checador: o `catch` deste `try` pega o erro que o
 * import daria? (ps_retornos.h) */
int ps_excecao_eh(const char *levantado, const char *pedido)
{
    return ps_vm_excecao_eh(levantado, pedido);
}

static const char *tipo_do_errno(int e)
{
    switch (e) {
        case EEXIST:  return "FileExistsError";
        case ENOENT:  return "FileNotFoundError";
        case EISDIR:  return "IsADirectoryError";
        case ENOTDIR: return "NotADirectoryError";
        case EACCES:
        case EPERM:   return "PermissionError";
        default:      return "OSError";
    }
}

/* Caminho com quebra de linha não é nome de arquivo: é texto — o conteúdo de
 * um arquivo passado no lugar do caminho dele, ou um nome lido com o `\n`
 * junto. O sistema responde outra coisa ("File name too long", "No such file
 * or directory") e a frase dele, com o texto inteiro despejado, mandava
 * procurar o defeito no nome. Esta diz a causa e mostra o começo do texto com
 * a quebra visível (`\n`), sem partir caractere. Só entra quando a operação
 * JÁ falhou: o caminho com quebra que existe (no Linux é nome válido) abre
 * normalmente. `oque` nomeia o argumento ("o caminho", "o destino").
 * 0 = não tem quebra de linha, e a frase é a do sistema.
 *
 * Fase 3b: virou nome da fronteira porque o driver do mail (drv_mail.c) a
 * usa para o anexo; o corpo continua aqui. */
int ps_vm_frase_caminho_texto(char *buf, size_t cap, const char *oque, const char *cam)
{
    if (!cam || !strpbrk(cam, "\r\n")) return 0;
    long long linhas = 1, nchars = 0;
    for (const unsigned char *q = (const unsigned char *)cam; *q; q++) {
        if ((*q & 0xC0) != 0x80) nchars++;
        if (*q == '\n' && q[1]) linhas++;
    }
    char trecho[128];
    int sobra = ps_trecho_visivel(trecho, sizeof(trecho), cam, strlen(cam));
    if (linhas > 1)
        snprintf(buf, cap, "%s tem %lld linhas (%lld caracteres): e texto, nao nome de arquivo — comeca com '%s%s'",
                 oque, linhas, nchars, trecho, sobra ? "..." : "");
    else
        snprintf(buf, cap, "%s tem quebra de linha: e texto, nao nome de arquivo — '%s%s'",
                 oque, trecho, sobra ? "..." : "");
    return 1;
}

/* Texto com o byte nulo não vira caminho nem argumento de programa
 * (`ps_frase_byte_nulo`): ValueError ANTES da chamada de sistema. Toda
 * entrada de texto que vira caminho, argumento de programa ou nome de
 * variável de ambiente passa por aqui. */
int ps_vm_sem_byte_nulo(VM *vm, const PSString *s, const char *oque, const char *nenhum)
{
    if (!ps_frase_byte_nulo(vm->erro, sizeof(vm->erro), oque, nenhum, s->chars, (size_t)s->len))
        return 0;
    snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "ValueError");
    return -1;
}

int ps_vm_erro_sistema(VM *vm, int e, const char *cam, const char *cam2)
{
    /* o caminho que é texto: a frase da causa, no tipo que o errno já dava
     * (o `catch` de quem pega OSError continua pegando) */
    if (ps_vm_frase_caminho_texto(vm->erro, sizeof(vm->erro), "o caminho", cam)
            || ps_vm_frase_caminho_texto(vm->erro, sizeof(vm->erro), "o destino", cam2)) {
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "%s", tipo_do_errno(e));
        return -1;
    }
    /* As precisoes cabem no `erro[256]` junto com o prefixo `[Errno N] ` e o
     * `strerror` — sem elas o gcc avisa truncamento e o caminho sairia cortado
     * no meio, que e justamente a parte que o usuario precisa ler. */
    if (cam && cam2)
        snprintf(vm->erro, sizeof(vm->erro), "[Errno %d] %s: '%.90s' -> '%.90s'",
                 e, strerror(e), cam, cam2);
    else if (cam)
        snprintf(vm->erro, sizeof(vm->erro), "[Errno %d] %s: '%.190s'",
                 e, strerror(e), cam);
    else
        snprintf(vm->erro, sizeof(vm->erro), "[Errno %d] %s", e, strerror(e));
    snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "%s", tipo_do_errno(e));
    return -1;
}

/* "nao consegui salvar 'x'" (o PNG do QR), com a causa quando o caminho é
 * texto (`frase_caminho_texto`) */
int ps_vm_erro_salvar(VM *vm, const char *caminho)
{
    static const char pre[] = "nao consegui salvar: ";
    memcpy(vm->erro, pre, sizeof(pre));
    if (ps_vm_frase_caminho_texto(vm->erro + sizeof(pre) - 1, sizeof(vm->erro) - (sizeof(pre) - 1), "o caminho", caminho)) {
        snprintf(vm->erro_tipo, sizeof(vm->erro_tipo), "IOError");
        return -1;
    }
    BERRO(vm, "IOError", "nao consegui salvar '%.200s'", caminho);
}

/* ── traceback de DENTRO ────────────────────────────────────────────────────
 * O erro corrente veio de uma execução aninhada — o corpo de um import, uma
 * tarefa, um gerador, uma funct chamada pelo C (`map`, decorador) — que
 * montou o traceback dela em `vm->tb` antes de voltar. Os quadros passam pro
 * `tb_mod`; o `erro_runtime` de fora os junta aos dele, com o `raise` por
 * último, e o `catch` de fora carimba a linha do `raise`, não a de quem
 * chamou. A marca leva o erro junto (`tb_mod_tipo`/`tb_mod_msg`) e só vale
 * pra ele. Quem chama zera o `vm->ntb` antes da execução aninhada, pra saber
 * que o traceback é dela. Só caminho de erro: `cold` e fora de linha, pra
 * não pesar em quem chama (embutido, custava 5 instruções em cada volta de
 * gerador). */
__attribute__((noinline, cold)) void ps_vm_tb_dentro_marca(VM *vm)
{
    vm->import_falhou = 1;
    snprintf(vm->tb_mod_tipo, sizeof(vm->tb_mod_tipo), "%s", vm->erro_tipo);
    snprintf(vm->tb_mod_msg, sizeof(vm->tb_mod_msg), "%s", vm->erro);
}

__attribute__((noinline, cold)) void ps_vm_tb_dentro_poe(VM *vm)
{
    if (vm->ntb <= 0) return;
    vm->ntb_mod = vm->ntb < 64 ? vm->ntb : 64;
    for (int i = 0; i < vm->ntb_mod; i++) {
        vm->tb_mod[i].proto = vm->tb[i].proto;
        vm->tb_mod[i].linha = vm->tb[i].linha;
        vm->tb_mod[i].col   = vm->tb[i].col;
    }
    ps_vm_tb_dentro_marca(vm);
}

/* Erro PEGO por um handler: os quadros que somem agora (do `raise` até o
 * frame do handler) ficam no `tb_mod`. Se o handler relança a mesma
 * mensagem — o `finally` e o `using` (RERAISE; ver `tb_marca_relancado`) —,
 * o `erro_runtime` de lá o reconhece e o traceback volta com eles,
 * terminando na linha do `raise`. Antes acabava na linha do `try`. O `catch` que trata o erro e
 * segue não paga nada além disto: a marca não casa com o erro seguinte. */
__attribute__((noinline, cold)) void ps_vm_tb_guarda_pego(VM *vm, int proto, int linha, int col,
                                                          int fp, int fp_h, int veio, int relancou)
{
    if (!veio) {
        /* sem quadros de dentro: escreve direto, os chamadores que somem e
         * o ponto do erro por último (o caso comum é o próprio frame do
         * `try`: um quadro só) */
        int m = 0;
        for (int f = fp - 1; f >= fp_h && m < 63; f--) {
            Proto *pr = &vm->protos[vm->frames[f].proto];
            int qip = vm->frames[f].ip;
            vm->tb_mod[m].proto = vm->frames[f].proto;
            vm->tb_mod[m].linha = (pr->linhas && qip >= 2 && (qip - 2) < pr->ncode) ? pr->linhas[(qip - 2) / 2] : 0;
            vm->tb_mod[m].col = 0;
            m++;
        }
        if (proto >= 0) { vm->tb_mod[m].proto = proto; vm->tb_mod[m].linha = linha; vm->tb_mod[m].col = col; m++; }
        vm->ntb_mod = m;
        return;
    }
    struct { int proto; int linha; int col; } t[64];
    int n = 0;
    if (veio && vm->ntb_mod > 0) {
        /* o erro já vinha de dentro (módulo, tarefa, gerador, ou um
         * relançado): os quadros de lá, e o ponto em que este frame os
         * chamou — menos o do relançamento, que não é chamada */
        for (int i = 0; i < vm->ntb_mod - 1 && n < 62; i++) {
            t[n].proto = vm->tb_mod[i].proto; t[n].linha = vm->tb_mod[i].linha; t[n].col = vm->tb_mod[i].col; n++;
        }
        if (!relancou) { t[n].proto = proto; t[n].linha = linha; t[n].col = col; n++; }
    }
    /* os chamadores que somem — e o ponto do frame do handler que chamou o
     * primeiro deles —, do mais de dentro pro mais de fora */
    for (int f = fp - 1; f >= fp_h && n < 63; f--) {
        Proto *pr = &vm->protos[vm->frames[f].proto];
        int qip = vm->frames[f].ip;
        t[n].proto = vm->frames[f].proto;
        t[n].linha = (pr->linhas && qip >= 2 && (qip - 2) < pr->ncode) ? pr->linhas[(qip - 2) / 2] : 0;
        t[n].col = 0;
        n++;
    }
    /* o ponto do erro, por último */
    if (veio && vm->ntb_mod > 0) {
        t[n].proto = vm->tb_mod[vm->ntb_mod - 1].proto;
        t[n].linha = vm->tb_mod[vm->ntb_mod - 1].linha;
        t[n].col   = vm->tb_mod[vm->ntb_mod - 1].col;
        n++;
    } else if (proto >= 0) {
        t[n].proto = proto; t[n].linha = linha; t[n].col = col; n++;
    }
    vm->ntb_mod = n;
    for (int i = 0; i < n; i++) {
        vm->tb_mod[i].proto = t[i].proto; vm->tb_mod[i].linha = t[i].linha; vm->tb_mod[i].col = t[i].col;
    }
}

/* O RERAISE relança a mensagem que o handler recebeu: se é o MESMO objeto que
 * o `erro_runtime` empilhou ao pegar (`vm->pego_msg`), os quadros guardados
 * pelo `tb_guarda_pego` são deste erro e valem (a marca do `tb_dentro_*`).
 * Comparar o objeto, e não o texto, deixa o `catch` comum sem custo: só o
 * relançamento escreve a marca. */
static __attribute__((noinline, cold)) void tb_marca_relancado(VM *vm)
{
    if (vm->ntb_mod <= 0) return;
    ps_vm_tb_dentro_marca(vm);
}

/* O RERAISE marca o relançamento numa função à parte: escrito no próprio
 * tratador, trocava o modo dos registradores do laço (fib_int +1,1%,
 * closure +0,7% sem JIT, medido em variantes, 2026-10-09). */
__attribute__((noinline, cold)) void ps_vm_relanca_marca(VM *vm, Value msg)
{
    vm->relanca = 1;
    if (msg.t == V_OBJ && msg.as.obj == vm->pego_msg) tb_marca_relancado(vm);
}

/* O `erro_runtime` lê (e apaga) a marca: vale só se o erro corrente é o que a
 * pôs. Fora do laço da VM, pra não pesar no código dele. */
__attribute__((noinline)) int ps_vm_tb_dentro_consome(VM *vm)
{
    int vale = vm->import_falhou && !strcmp(vm->erro_tipo, vm->tb_mod_tipo)
               && !strcmp(vm->erro, vm->tb_mod_msg);
    vm->import_falhou = 0;
    return vale;
}

/* `int funct`/`bool funct` pegaram um erro (OP_ENGOLE): o erro vai pro stderr
 * no formato do traceback — tipo, mensagem, onde aconteceu — e a linha que diz
 * o que a funct devolveu no lugar. O programa segue com o sentinela. */
void ps_vm_engole_avisa(VM *vm, Proto *pf, int tipo_ret)
{
    fflush(stdout);
    fprintf(stderr, "%s: %s\n", vm->erro_tipo[0] ? vm->erro_tipo : "RuntimeError", vm->erro);
    if (vm->pego_proto >= 0 && vm->pego_proto < vm->nprotos && vm->pego_linha > 0) {
        Proto *pe = &vm->protos[vm->pego_proto];
        const char *arq = pe->arquivo && pe->arquivo[0] ? pe->arquivo
                        : (vm->nome_script[0] ? vm->nome_script : "<script>");
        if (ps_gancho_quadro) ps_gancho_quadro(arq, vm->pego_linha, vm->pego_col);
        else fprintf(stderr, "  em %s, linha %d\n", arq, vm->pego_linha);
    }
    fprintf(stderr, "  %s funct %s() devolveu %s no lugar do erro\n",
            tipo_ret == 1 ? "int" : "bool",
            pf && pf->nome && pf->nome[0] ? pf->nome : "?",
            tipo_ret == 1 ? "500" : "False");
    fflush(stderr);
}

/* Mensagem de um erro levantado SEM texto. `raise IndexError` e `raise erro`
 * saíam como `IndexError: ` — a linha e a coluna, e nada que diga o motivo:
 * quem lê não sabe se faltou argumento, se o script pediu. A frase diz o que
 * o programa fez e o que fazer. Sem quebra de linha, porque o traceback a põe
 * ao lado do tipo. `tipo` pode ser NULL (raise de valor que não é exceção). */
void ps_vm_exc_sem_msg(char *dst, size_t cap, const char *tipo)
{
    snprintf(dst, cap, "%s levantado sem mensagem; passe o motivo: raise %s('...')",
             tipo ? tipo : "RuntimeError", tipo ? tipo : "RuntimeError");
}
