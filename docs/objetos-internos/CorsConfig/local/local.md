# `CorsConfig.local()`

Se o modo **local** da configuração de CORS está valendo: `True` (o
padrão) — localhost e cliente sem header `Origin` passam na checagem de
origem. `False` — modo estrito de
`cors(app, ..., local=False)`: só a lista de [`.origins()`](../origins/origins.md)
vale, nem localhost nem cliente sem `Origin`.

```assinatura
cors.local() -> bool
```

---

## Uso

```ps
from jinker import Jinker, cors
Jinker app = Jinker(__name__)

cors(app, origins=["https://meusite.com"])
post(cors.local())                    # True — local vale

cors(app, origins=["https://meusite.com"], local=False)
post(cors.local())                    # False — modo estrito
```

O que cada modo aceita na prática está em
[`cors.local()`](../../../jinker/cors/local/local.md).

---

## Relacionados

- [`.origins()`](../origins/origins.md) — a lista que o modo estrito respeita
- [`cors()`](../../../jinker/cors/cors.md) — onde `local=False` é passado
