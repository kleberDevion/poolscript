# `CorsConfig.permiser()`

Apelido **legado** de [`.origins()`](../origins/origins.md) — devolve a
mesma lista de origens configuradas. Código novo usa `origins()`.

```assinatura
cors.permiser() -> list
```

---

## Uso

```ps
from jinker import Jinker, cors
Jinker app = Jinker(__name__)

cors(app, origins=["https://meusite.com"])
post(cors.permiser())     # ["https://meusite.com"] — igual a cors.origins()
```

---

## Relacionados

- [`.origins()`](../origins/origins.md) — o nome atual
- [`.local()`](../local/local.md) — o modo estrito, que ignora a lista de origens
