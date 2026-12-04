#ifndef PS_EXCECOES_H
#define PS_EXCECOES_H

/*
 * O tipo de um erro de runtime é um ID, não um texto.
 *
 * Antes, o erro circulava como `char erro_tipo[64]` e cada consumidor fazia
 * `strcmp` contra a grafia — o `catch (Tipo e)` casava por string, o
 * traceback carregava o nome, a hierarquia (OSError pegar FileNotFoundError)
 * não existia. Um erro que já nasce classificado não precisa ser reconhecido
 * por texto depois: o ID viaja no lugar do texto, e a grafia só aparece na
 * hora de imprimir.
 *
 * A tabela é `ps_excecoes.def`: uma linha por tipo, com o pai. Daqui saem o
 * enum, o pai e a grafia — todos da MESMA linha, então não há como divergirem.
 */

#define EXC(nome, pai) PS_EXC_##nome,

typedef enum
{
    PS_EXC_NENHUM = 0, /* nenhum erro posto */
    PS_EXC_RAIZ,       /* marcador: o topo do que o catch alcança */
#include "ps_excecoes.def"
    PS_EXC_N /* contagem */
} PSExcType;

#undef EXC

/* O pai de cada tipo, como índice do próprio enum. */
static const PSExcType PS_EXC_PAI[PS_EXC_N] = {
    [PS_EXC_NENHUM] = PS_EXC_NENHUM,
    [PS_EXC_RAIZ] = PS_EXC_NENHUM,
#define EXC(nome, pai) [PS_EXC_##nome] = PS_EXC_##pai,
#include "ps_excecoes.def"
#undef EXC
};

/* A grafia do tipo. Não há texto solto: o nome do enum É a grafia. */
static const char *const PS_EXC_GRAFIA[PS_EXC_N] = {
    [PS_EXC_NENHUM] = "",
    [PS_EXC_RAIZ] = "Exception",
#define EXC(nome, pai) [PS_EXC_##nome] = #nome,
#include "ps_excecoes.def"
#undef EXC
};

/* A grafia do tipo, ou "RuntimeError" para "nenhum" — o que o traceback usa
 * quando não há classificação. */
static inline const char *ps_exc_nome(PSExcType t)
{
    if (t <= PS_EXC_NENHUM || t >= PS_EXC_N)
        return PS_EXC_GRAFIA[PS_EXC_RuntimeError];
    return PS_EXC_GRAFIA[t];
}

/* `t` é `base` ou um descendente dela? É a pergunta do `catch (base e)`, e é
 * uma caminhada na tabela: sobe do tipo levantado até a raiz. Profundidade
 * máxima é a da hierarquia (5), então não precisa de laço protegido. */
static inline int ps_exc_e(PSExcType t, PSExcType base)
{
    if (base == PS_EXC_RAIZ)
        return t != PS_EXC_NENHUM;
    if (base <= PS_EXC_NENHUM || base >= PS_EXC_N)
        return 0;
    for (PSExcType c = t; c > PS_EXC_RAIZ && c < PS_EXC_N; c = PS_EXC_PAI[c])
        if (c == base)
            return 1;
    return 0;
}

/* O ID a partir da grafia (`"ValueError"`), ou PS_EXC_NENHUM. É a única
 * direção texto → ID, e existe para a borda: o `catch` escrito com o nome do
 * tipo, e o `raise Tipo(...)` que ainda resolve o nome em tempo de ligação. */
static inline PSExcType ps_exc_por_nome(const char *s)
{
    if (!s)
        return PS_EXC_NENHUM;
    for (int i = PS_EXC_RAIZ; i < PS_EXC_N; i++)
        if (PS_EXC_GRAFIA[i] && PS_EXC_GRAFIA[i][0] && __builtin_strcmp(PS_EXC_GRAFIA[i], s) == 0)
            return (PSExcType)i;
    return PS_EXC_NENHUM;
}

#endif /* PS_EXCECOES_H */
