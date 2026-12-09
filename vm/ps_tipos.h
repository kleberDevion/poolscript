/*
 * Consulta à tabela de tipos (`ps_tipos.def`) para quem não é a VM: parser,
 * compilador e `--metadata`. A VM monta a própria `TIPOS[]` (com os testes de
 * pertinência) do mesmo `.def`.
 */
#ifndef PS_TIPOS_H
#define PS_TIPOS_H

#include <string.h>
#include <math.h>

enum {
#define PS_TIPO(suf, nome, aceita, decl, expr, count, model) PS_TIPO_##suf,
#define PS_APELIDO(grafia, suf)
#include "ps_tipos.def"
#undef PS_TIPO
#undef PS_APELIDO
    PS_TIPO__N
};

typedef struct {
    const char *nome;
    int cod;
    unsigned char decl, expr, count, model;
} PSTipoInfo;

static const PSTipoInfo PS_TIPOS_INFO[] = {
#define PS_TIPO(suf, nome, aceita, decl, expr, count, model) \
    { nome, PS_TIPO_##suf, decl, expr, count, model },
#define PS_APELIDO(grafia, suf)
#include "ps_tipos.def"
#undef PS_TIPO
#undef PS_APELIDO
};

/* Fora dos laços de alias (hoje vazios), a lista existe pra quem ainda monta
 * alias a partir da macro `PS_APELIDO` — `ps_tipos.def` não tem nenhuma, e o
 * array satisfaz o C sem tamanho zero (compila com -Wall -Wextra). */
static const struct { const char *grafia; int cod; } PS_TIPOS_APELIDOS[] = {
#define PS_TIPO(suf, nome, aceita, decl, expr, count, model)
#define PS_APELIDO(grafia, suf) { grafia, PS_TIPO_##suf },
#include "ps_tipos.def"
#undef PS_TIPO
#undef PS_APELIDO
    { (const char *)0, -1 }
};

#define PS_N_TIPOS    ((int)(sizeof(PS_TIPOS_INFO) / sizeof(PS_TIPOS_INFO[0])))
#define PS_N_APELIDOS ((int)(sizeof(PS_TIPOS_APELIDOS) / sizeof(PS_TIPOS_APELIDOS[0])))

/* O tipo por nome canônico; NULL se o nome não é tipo da tabela (aí pode ser
 * classe, Entity ou objeto nativo — quem decide é o chamador). Sem apelido:
 * `String`, `json`, `object` e `Long` deixaram de valer como tipo em
 * 2026-12-09, e a tabela só tem a grafia canônica de cada um. */
static inline const PSTipoInfo *ps_tipo_info(const char *nome)
{
    if (!nome) return NULL;
    for (int i = 0; i < PS_N_TIPOS; i++)
        if (strcmp(PS_TIPOS_INFO[i].nome, nome) == 0) return &PS_TIPOS_INFO[i];
    return NULL;
}

/* O código do tipo (a ordem da tabela, que é a do bytecode), ou -1. */
static inline int ps_tipo_codigo(const char *nome)
{
    const PSTipoInfo *t = ps_tipo_info(nome);
    return t ? t->cod : -1;
}

/* O nome canônico (o mesmo que entrou; a tabela não tem mais apelido), ou
 * NULL se não é tipo da tabela. */
static inline const char *ps_tipo_canonico(const char *nome)
{
    const PSTipoInfo *t = ps_tipo_info(nome);
    return t ? t->nome : NULL;
}

/* Quantos bits de MANTISSA o double precisa para guardar `x` exato. É a
 * precisão do `floN_t`: `0.5` precisa de 1 (cabe em flo8_t), `0.1` precisa de
 * 53 (só flo64_t para cima). Mesma conta no checador e na VM. */
static inline int ps_mantissa_bits_de(double x)
{
    if (x == 0.0) return 1;
    int e = 0;
    double m = frexp(x < 0 ? -x : x, &e);     /* m em [0.5, 1) */
    int n = 0;
    for (int k = 0; k < 1100; k++) {
        m *= 2.0;
        double ip = floor(m);
        if (ip != 0.0) n = k + 1;
        m -= ip;
        if (m == 0.0) break;
    }
    return n;
}

/* A largura fixa do tipo, para quem não é a VM (o checador): `bits` é a
 * largura total (mantissa, no `floN_t`); `frac` != 0 diz ponto flutuante
 * (0 = inteiro com sinal). Falso se o tipo não é de largura. */
static inline int ps_tipo_largura(int cod, int *bits, int *frac)
{
    switch (cod) {
        case PS_TIPO_INT256: *bits = 256; *frac = 0;   return 1;
        case PS_TIPO_INT128: *bits = 128; *frac = 0;   return 1;
        case PS_TIPO_INT64:  *bits = 64;  *frac = 0;   return 1;
        case PS_TIPO_INT32:  *bits = 32;  *frac = 0;   return 1;
        case PS_TIPO_INT16:  *bits = 16;  *frac = 0;   return 1;
        case PS_TIPO_INT8:   *bits = 8;   *frac = 0;   return 1;
        /* `frac` != 0 = ponto flutuante de mantissa `bits` */
        case PS_TIPO_FLO256: *bits = 256; *frac = -1; return 1;
        case PS_TIPO_FLO128: *bits = 128; *frac = -1; return 1;
        case PS_TIPO_FLO64:  *bits = 64;  *frac = -1; return 1;
        case PS_TIPO_FLO32:  *bits = 32;  *frac = -1; return 1;
        case PS_TIPO_FLO16:  *bits = 16;  *frac = -1; return 1;
        case PS_TIPO_FLO8:   *bits = 8;   *frac = -1; return 1;
        default: return 0;
    }
}

#endif /* PS_TIPOS_H */
