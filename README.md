# Jinga

Doc — **[`jinga.md`](jinga.md)**.

- Sintaxe da linguagem: [`docs/LANGUAGE.md`](docs/LANGUAGE.md)
- Referência das libs (por método): [`docs/INDEX.md`](docs/INDEX.md)
- Editor (VS Code, IntelliJ, Neovim): [`docs/lsp.md`](docs/lsp.md)
- Depurador (breakpoint, passo a passo, gráfico de execução): [`docs/debugger.md`](docs/debugger.md)

## Começo rápido

```bash
make pool       # gera bin/pool
make check      # compila e roda a suíte em C
sudo make install # Instala no PATH 

jinga examples/hello.pr  # binário + servidor LSP + MIME e ícone do .pr
```

Numa máquina onde ainda não há nada (um WSL Debian novo, por exemplo), o
instalador busca sozinho o que faltar:

```bash
curl -fsSL https://raw.githubusercontent.com/kleberDevion/poolscript/main/scripts/instalar.sh | sudo bash
```

linux|mac|windows|

Compilando do fonte (gcc, pkg-config + libs de dev: postgresql, mariadb,
mongoc 1.x ou 2.x, openssl):

```bash
make pool       # gera bin/pool
make check      # compila e roda a suíte em C
sudo make install
```
