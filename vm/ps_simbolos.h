/*
 * Símbolos fixos da linguagem: enum, struct e consultas.
 *
 * A fonte é `ps_simbolos.def`; este cabeçalho não tem lista própria. Quem
 * precisa comparar palavra-chave/operador compara `PSSym`, não texto. As
 * funções vivem em ps_lexer.c, que é libc pura.
 */
#ifndef PS_SIMBOLOS_H
#define PS_SIMBOLOS_H

#include <stdint.h>

/* Categoria do símbolo. */
enum {
    PS_CAT_KW    = 1,   /* palavra-chave */
    PS_CAT_OP    = 2,   /* operador */
    PS_CAT_PUNCT = 3,   /* pontuação */
    PS_CAT_BOOL  = 4,   /* True/False */
    PS_CAT_NULL  = 5,   /* Null */
    PS_CAT_COR   = 6,   /* cor literal <red> */
    PS_CAT_CTX   = 7    /* identificador contextual (não reservado) */
};

/*
 * Flags. Cada uma responde uma pergunta que antes era uma lista de textos
 * copiada em outro arquivo:
 *   PS_F_ABRE_EXPR    — pode começar expressão (era `kw_abre_expr`)
 *   PS_F_NAO_VALOR    — não vale como valor solto (era `NAO_VALOR`)
 *   PS_F_CLAUSULA     — abriria cláusula, não pode solta (era `CLAUSULAS`)
 *   PS_F_MOD          — modificador de `funct` (era `MODS_DE_POSICAO`)
 *   PS_F_ATRIBUICAO   — operador de atribuição (era `eh_op_atribuicao`)
 *   PS_F_CTX_RES      — contextual que não pode ser nome (`base`)
 *   PS_F_TIPO_TO      — tipo aceito só à direita de `to`
 *   PS_F_MORTA        — grafia que a linguagem NÃO aceita mais (`action`,
 *                       `reaction`, `def`): o parser a reconhece pelo símbolo
 *                       e recusa com a palavra nova na mensagem
 */
enum {
    PS_F_ABRE_EXPR    = 1u << 0,
    PS_F_NAO_VALOR    = 1u << 1,
    PS_F_CLAUSULA     = 1u << 2,
    PS_F_MOD          = 1u << 3,
    PS_F_ATRIBUICAO   = 1u << 4,
    PS_F_CTX_RES      = 1u << 5,
    PS_F_TIPO_TO      = 1u << 7,
    PS_F_MORTA        = 1u << 8
};

typedef enum {
    PS_SYM_NONE = 0,
#define PS_SIMBOLO(suf, grafia, cat, flags) PS_SYM_##suf,
#include "ps_simbolos.def"
#undef PS_SIMBOLO
    PS_SYM__N
} PSSym;

typedef struct {
    const char *grafia;
    uint8_t     cat;
    uint16_t    flags;
} PSSimbolo;

/* Símbolo do texto `s` (de comprimento `n`), ou PS_SYM_NONE. */
PSSym            ps_simbolo_por_texto(const char *s, int n);
/* Ficha do símbolo; NULL para PS_SYM_NONE. */
const PSSimbolo *ps_simbolo_info(PSSym s);
/* Grafia canônica (estática); NULL para PS_SYM_NONE. */
const char      *ps_simbolo_grafia(PSSym s);
/* `ps_simbolo_tem(s, PS_F_X)` — falso para PS_SYM_NONE. */
int              ps_simbolo_tem(PSSym s, unsigned flag);
int              ps_simbolo_cat(PSSym s);
int              ps_simbolo_eh_keyword(PSSym s);
/* O `idx`-ésimo símbolo (0-based) com a flag, na ordem da tabela; NONE no fim.
 * Serve pra montar listas públicas (modificadores, palavras-chave) sem
 * escrever outra lista de textos. */
PSSym            ps_simbolo_por_flag(unsigned flag, int idx);

#endif /* PS_SIMBOLOS_H */
