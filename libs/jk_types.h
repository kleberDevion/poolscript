// sei la.
#ifndef LIBS_PS_JINKER_H
#define LIBS_PS_JINKER_H

#include "ps_jinker.h" /* a API em C: tipos, constantes e funções ps_jk_* */
#include "ps_so.h"     /* socket de cada sistema (no Windows, Winsock) */
#include "ps_hash.h"   /* ps_random_bytes, ps_base64_encode (WebSocket/TLS) */

/* Se amanhã a lib mudar o nome de um destes, o apelido quebra o build AQUI —
 * no lugar certo — em vez de o motor quebrar num arquivo que não é dele. */
typedef PSJkConn PJConn;
typedef PSJkReq PJReq;
typedef PSJkParte PJParte;
typedef PSJkHdr PJHdr;

#endif /* LIBS_PS_JINKER_H */
