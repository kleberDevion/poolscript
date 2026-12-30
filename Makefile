CC      ?= gcc

PKG_CONFIG ?= pkg-config

SO := $(shell uname -s 2>/dev/null)

E_CLANG := $(shell $(CC) --version 2>/dev/null | grep -c -i clang)

E_WIN := $(if $(findstring _NT,$(SO)),1,0)
ifeq ($(E_WIN),1)
EXE     := .exe
PREF_W  := $(or $(MSYSTEM_PREFIX),/ucrt64)
RECURSOS := vm/jinga_rc.o
endif
ifeq ($(E_WIN),1)

CFLAGS_BASE ?= -Wall -Wextra -Wno-unused-parameter -Wduplicated-branches \
           -D__USE_MINGW_ANSI_STDIO=1 -I$(PREF_W)/include/mariadb
else ifeq ($(SO),Darwin)

BREW     := $(shell brew --prefix 2>/dev/null)
BREW_SSL := $(shell brew --prefix openssl@3 2>/dev/null)
BREW_PQ  := $(shell brew --prefix libpq 2>/dev/null)
BREW_MY  := $(shell brew --prefix mariadb-connector-c 2>/dev/null)
BREW_MG  := $(shell brew --prefix mongo-c-driver@1 2>/dev/null)
CFLAGS_BASE ?= -Wall -Wextra -Wno-unused-parameter \
           -I$(BREW_SSL)/include -I$(BREW_PQ)/include -I$(BREW_MY)/include/mariadb \
           -I$(BREW_MG)/include/libmongoc-1.0 -I$(BREW_MG)/include/libbson-1.0 -I$(BREW)/include
else

MONGO2_INC := $(shell $(PKG_CONFIG) --cflags-only-I mongoc2 2>/dev/null)

CFLAGS_BASE ?= -Wall -Wextra -Wno-unused-parameter -Wduplicated-branches \
           -I/usr/include/postgresql -I/usr/include/mariadb -DUTF8PROC_EXPORTS -I/usr/include/libmongoc-1.0 -I/usr/include/libbson-1.0 \
           $(MONGO2_INC)
endif

ifeq ($(E_CLANG),0)
CFLAGS_BASE += --param=max-goto-duplication-insns=64
endif
CFLAGS  ?= -O2 $(CFLAGS_BASE)


ifeq ($(E_WIN),1)

LIBS_SISTEMA   := -lws2_32 -liphlpapi -lbcrypt -lcrypt32 -luser32 -ladvapi32
LIBS_POOL      := -static -Wl,--stack,8388608 -lsqlite3 -lssl -lcrypto -lpng16 -lz -lgmp \
                  -lpthread $(LIBS_SISTEMA)
LIBS_TESTE     := $(LIBS_POOL)
else ifeq ($(SO),Darwin)

LIBS_SISTEMA   := -lpthread -lm -L$(BREW)/lib -lgmp -framework Security -framework CoreFoundation
LIBS_POOL      := $(BREW_SSL)/lib/libssl.a $(BREW_SSL)/lib/libcrypto.a $(BREW)/lib/libpng.a \
                  -lsqlite3 -lz $(LIBS_SISTEMA)
LIBS_TESTE     := -L$(BREW_SSL)/lib -lssl -lcrypto -L$(BREW)/lib -lpng -lsqlite3 -lz $(LIBS_SISTEMA)
else
LIBS_SISTEMA   := -lrt -lpthread -ldl -lm -l:libgmp.so.10

SSL_ESTATICO   := $(filter-out -lssl -lcrypto -lz -ldl -lpthread -lrt -lm,$(shell $(PKG_CONFIG) --static --libs-only-l libcrypto 2>/dev/null))
LIBS_POOL      := $(strip -Wl,-Bstatic -lsqlite3 -lssl -lcrypto -lpng -lz $(SSL_ESTATICO) -Wl,-Bdynamic $(LIBS_SISTEMA))

LIBS_TESTE     := -lsqlite3 -lssl -lcrypto -lpng -lz $(LIBS_SISTEMA)
endif

LIBS_UNIDADE := -lm
ifeq ($(E_WIN),1)
LIBS_UNIDADE += -lbcrypt
endif

ifeq ($(SO),Darwin)
GCC_GNU := $(firstword $(wildcard $(BREW)/bin/gcc-[0-9]*))
else
GCC_GNU := $(CC)
endif

TIMEOUT := $(shell command -v timeout 2>/dev/null || command -v gtimeout 2>/dev/null)
VM      := vm
HELPERS := $(VM)/helpers

BIN     := bin

LIBS := libs

INC_POOL := -I$(VM) -I$(LIBS) -I/usr/include/postgresql -I/usr/include/mariadb \
            -DUTF8PROC_EXPORTS -I/usr/include/libmongoc-1.0 -I/usr/include/libbson-1.0 \
            $(MONGO2_INC)
FONTES  := $(VM)/ps_lexer.c $(VM)/ps_ast.c $(VM)/ps_parser.c \
           $(VM)/ps_compiler.c $(VM)/ps_pilha.c $(LIBS)/libhash.c $(LIBS)/libregex.c $(LIBS)/libmail.c $(LIBS)/libhttp.c $(LIBS)/libqr.c $(LIBS)/libdb.c $(LIBS)/libmongo.c $(LIBS)/libjinker.c $(VM)/ps_pkg.c $(VM)/ps_debug.c $(VM)/ps_retornos.c $(VM)/ps_so.c $(LIBS)/tbunicode.c $(HELPERS)/ps_helper.c $(VM)/jinga_vm.c $(VM)/vm_excecoes.c $(VM)/vm_async.c $(VM)/vm_jit.c $(VM)/vm_debug.c $(VM)/drv_qr.c $(VM)/drv_mail.c $(VM)/drv_mongo.c $(VM)/drv_db.c $(VM)/drv_http.c $(VM)/jinker.c $(VM)/main.c


MK := $(lastword $(MAKEFILE_LIST))

FORCE:
$(VM)/ps_build.h: FORCE
	@printf '/* GERADO pelo Makefile — a data desta compilacao. */\n#define PS_BUILD_DATA "%s"\n' \
	    "$$(date +%Y-%m-%d)" > $@.novo
	@[ -f $@ ] && [ "$$(cat $@.novo)" = "$$(cat $@)" ] || mv $@.novo $@
	@rm -f $@.novo

CABECALHOS := $(wildcard $(VM)/*.h) $(wildcard $(HELPERS)/*.h) $(wildcard $(LIBS)/*.h) $(LIBS)/ps_unicode_tab.inc $(VM)/retornos_medidos.inc $(VM)/aridades_medidas.inc
# O binário é gerado FORA do lugar: compila no temporário e só o MOVE para
# bin/pool. Escrever direto em bin/pool herdava o dono de quem instalou (o
# `sudo make install` com o PREFIXO=repositório deixava bin/ e bin/pool do
# root), e o `make` do usuário passava a falhar com "Permission denied" na
# hora de relinkar — e nada de bump aparecia, porque o binário era o do root.
# O `mv -f` por cima resolve o caso inverso (alvo antigo de root): apagar e
# recriar dentro da pasta do root não funciona, mas substituir o arquivo sim.
SRC := $(BIN)/.pool.tmp$(EXE)
$(BIN)/pool$(EXE): $(FONTES) $(CABECALHOS) $(VM)/ps_versao.h $(VM)/ps_build.h $(VM)/retornos_medidos.inc $(RECURSOS) $(MK)
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) -I$(VM) -I$(LIBS) -o $(SRC) $(FONTES) $(RECURSOS) $(LIBS_POOL)
	@mv -f $(SRC) $@
# `make pool` / `make testar` continuam sendo os nomes; o ARQUIVO mora em
# bin/. (No Windows ele é `bin/pool.exe`.)
.PHONY: $(BIN)/pool testar
pool: $(BIN)/pool$(EXE)
testar: $(BIN)/testar$(EXE)
ifeq ($(E_WIN),1)
# o manifesto (UTF-8 em argv, ambiente e nomes de arquivo): vm/jinga.manifest
$(VM)/jinga_rc.o: $(VM)/jinga.rc $(VM)/jinga.manifest
	windres $(VM)/jinga.rc -O coff -o $@
endif

# Bundle PORTÁTIL: o binário + todas as .so numa pasta lib/, com wrapper. Roda
# em qualquer VPS x86-64 (glibc compatível) SEM apt install — mongo, gnutls,
# krb5, ldap etc. vão junto. Gera dist/jinga-portable/ e dist/jinga-portable.tar.gz.
bundle: pool
	./scripts/build_bundle.sh

#     make logo           regenera a logo (SVG do desktop + PNG dos editores) de scripts/gera_logo.pr
#     make vsix           gera editor/vscode/jinga-<versao>.vsix (Node >= 22)
#     make instala-vsix   gera e instala no VS Code local
EXT := editor/vscode

$(EXT)/node_modules:
	cd $(EXT) && npm install --omit=dev --no-audit --no-fund

# A logo (o J) nasce de UMA geometria, em Jinga: o SVG do tipo MIME e os PNG
# do VS Code e do IntelliJ saem do mesmo script — mudou o desenho, roda isto.
logo: pool
	$(BIN)/pool scripts/gera_logo.pr

.PHONY: logo

vsix: $(EXT)/node_modules
	# O @vscode/vsce 4 (2026-09) exige Node >= 22, e os transitivos das versoes
	# 2 e 3 tambem passaram a exigir Node 20+: com Node 18 o `npx` baixa e
	# estoura no meio ("File is not defined", "styleText is not a function").
	# Dizer isso ANTES e melhor que a pilha do npx. O servidor LSP nao depende
	# disto: o cliente sobe o `jinga-lsp` INSTALADO (o mesmo do IntelliJ e
	# do Neovim), entao `make install` atualiza o servidor do VS Code tambem. A
	# vsix so precisa ser refeita quando o CLIENTE (extension.js) ou a gramatica
	# mudam — o server.js dela e so a reserva de quem nao fez `make install`.
	@n=$$(node -p 'Number(process.versions.node.split(".")[0])'); \
	if [ "$$n" -lt 22 ]; then \
	  echo "vsix: empacotar exige Node >= 22 (aqui: $$(node -v)); o @vscode/vsce e seus transitivos nao rodam mais no 18."; \
	  echo "      Instale um Node novo (nvm/apt) ou aponte um: PATH=/caminho/do/node22/bin:\$$PATH make vsix"; \
	  exit 1; \
	fi
	cd $(EXT) && npx --yes @vscode/vsce package --allow-missing-repository --skip-license
	@ls -1 $(EXT)/*.vsix

instala-vsix: vsix
	code --install-extension $$(ls -t $(EXT)/*.vsix | head -1) --force
	@echo
	@echo "Recarregue a janela: Ctrl+Shift+P -> Developer: Reload Window"
	@echo "O VS Code mantem o processo antigo do servidor ate isso."

.PHONY: vsix instala-vsix

#     sudo make nvim     instala em ~/.config/nvim
NVIM_CFG ?= $(HOME)/.config/nvim

nvim:
	@install -d $(NVIM_CFG)/colors $(NVIM_CFG)/syntax
	install -m644 editor/nvim/colors/ariake-dark.lua $(NVIM_CFG)/colors/
	# O REALCE. Ficou meses só na maquina, fora do repositorio: a copia
	# instalada era de antes da reforma, nao conhecia `funct` e pintava `//`
	# de comentario (nesta linguagem `//` e divisao inteira). Fora do git,
	# nada disso aparecia num diff.
	install -m644 editor/nvim/syntax/jinga.vim $(NVIM_CFG)/syntax/
	rm -f $(NVIM_CFG)/syntax/poolscript.vim
	# GUARDA COPIA E INSTALA, em vez de recusar.
	#
	# Recusar parecia prudente e nao era: o init.lua da maquina ficou DIAS preso
	# numa versao truncada — sem o fechamento automatico de () [] {} e sem o modo
	# de edicao permanente — e o alvo dizia "nao vou sobrescrever" toda vez, o que
	# se le como "esta tudo certo". Um backup datado resolve o medo real (perder
	# edicao sua) sem deixar a config apodrecer.
	@if [ -f $(NVIM_CFG)/init.lua ] && ! cmp -s editor/nvim/jinga.lua $(NVIM_CFG)/init.lua; then \
	  cp $(NVIM_CFG)/init.lua $(NVIM_CFG)/init.lua.bak-$$(date +%Y%m%d-%H%M%S); \
	  echo "  o init.lua anterior virou init.lua.bak-<data> (ele DIFERIA)"; \
	fi
	install -m644 editor/nvim/jinga.lua $(NVIM_CFG)/init.lua
	@echo "  init.lua instalado"
	@echo "  tema + LSP em $(NVIM_CFG)"

.PHONY: nvim

#     sudo make intellij     compila, sincroniza a gramática e instala no IDEA
IJ      := editor/intellij
IJ_HOME ?= $(HOME)/.local/share/JetBrains

intellij:
	$(IJ)/bundle/atualiza.sh
	$(IJ)/plugin/build.sh
	@destino=$$(ls -d $(IJ_HOME)/IntelliJIdea* $(IJ_HOME)/IdeaIC* 2>/dev/null | head -1); \
	if [ -z "$$destino" ]; then \
	  echo "  nao achei instalacao do IntelliJ em $(IJ_HOME)"; \
	  echo "  o jar esta em $(IJ)/plugin/dist/jinga-icons.jar — instale pelo"; \
	  echo "  Settings > Plugins > engrenagem > Install Plugin from Disk"; \
	else \
	  rm -rf "$$destino/poolscript-icons"; \
	  install -d "$$destino/jinga-icons/lib"; \
	  install -m644 $(IJ)/plugin/dist/jinga-icons.jar "$$destino/jinga-icons/lib/"; \
	  echo "  plugin instalado em $$destino/jinga-icons"; \
	  echo "  REINICIE o IDEA (plugin so recarrega no boot)"; \
	fi
	@echo "  realce: automatico — o bundle vai dentro do jar e o plugin registra no boot"
	@echo "  LSP:    automatico — o plugin declara o servidor ao LSP4IJ (plugin do marketplace);"
	@echo "          se ha um 'Jinga' (ou 'PoolScript') cadastrado A MAO em Settings > Language Servers,"
	@echo "          apague-o: senao sobem dois servidores"
	@$(IJ)/plugin/teste_intellij.sh

.PHONY: intellij

# QUEM PRECISA DE ROOT. O prefixo padrão (/usr) e o MIME (/usr/share)
# são do root; sem root, esses alvos usam `sudo`. O teste é de GRAVABILIDADE,
# não de `id -u`: o `sudo` entra só quando o destino não é seu, e a senha é
# pedida UMA vez, no primeiro comando que precisa dela. Prefixo seu
# (PREFIXO=$HOME/.local) não pede nada. `make pool`/`make check` nunca usam.
# `sudo` quando o destino não é seu. No terminal ele pergunta a senha uma
# vez. Em automação (sem terminal) use `SUDO_ASKPASS=<script>`: o sudo chama
# o script para obter a senha (é o mecanismo padrão do sudo, `-A`).
SEDO = $(if $(shell [ -w "$(PREFIXO)" ] || [ -w "$(dir $(PREFIXO))" ] && echo y),,sudo $(if $(SUDO_ASKPASS),-A))
# O mesmo teste para o desinstala (ele apaga em $(PREFIXO) e em $(DADOS)):
SEDO_DADOS = $(if $(shell [ -w "$(DADOS)" ] && echo y),,sudo $(if $(SUDO_ASKPASS),-A))

# Instala no sistema: o binário (como `jinga` e `jpkg`, que são o mesmo — e
# como `pool` e `psl`, os nomes de antes do rename) e o servidor LSP.
# A senha do sudo é pedida uma vez, no primeiro comando que precisa dela;
# o MIME (/usr/share) cai no `install-icone` quando não há root.
# `/usr`, não `/usr/local`: programas que abrem terminal com PATH enxuto
# (`/usr/sbin:/usr/bin:/sbin:/bin`, como o RustDesk) não enxergam `/usr/local/bin`.
PREFIXO ?= /usr

install: pool
	$(SEDO) install -d $(PREFIXO)/bin $(PREFIXO)/share/jinga/lsp
	$(SEDO) rm -f $(PREFIXO)/bin/jinga $(PREFIXO)/bin/jpkg \
	      $(PREFIXO)/bin/pool $(PREFIXO)/bin/psl
	$(SEDO) install -m755 $(BIN)/pool $(PREFIXO)/bin/jinga
	$(SEDO) install -m755 $(BIN)/pool $(PREFIXO)/bin/jpkg
	$(SEDO) install -m755 $(BIN)/pool $(PREFIXO)/bin/pool
	$(SEDO) install -m755 $(BIN)/pool $(PREFIXO)/bin/psl
	$(SEDO) rm -rf $(PREFIXO)/share/poolscript
	$(SEDO) install -m644 editor/vscode/server.js editor/vscode/analise.js \
	        $(PREFIXO)/share/jinga/lsp/
	@for m in vscode-languageserver vscode-languageserver-protocol \
	          vscode-languageserver-types vscode-jsonrpc \
	          vscode-languageserver-textdocument semver; do \
	    if [ -d editor/vscode/node_modules/$$m ]; then \
	      $(SEDO) rm -rf $(PREFIXO)/share/jinga/lsp/node_modules/$$m; \
	      $(SEDO) mkdir -p $(PREFIXO)/share/jinga/lsp/node_modules; \
	      $(SEDO) cp -r editor/vscode/node_modules/$$m $(PREFIXO)/share/jinga/lsp/node_modules/; \
	    fi; \
	  done
	@$(MAKE) --no-print-directory install-doc PREFIXO=$(PREFIXO) SEDO="$(SEDO)"
	$(SEDO) install -d $(PREFIXO)/share/jinga/scripts
	$(SEDO) install -m644 scripts/migra_pr.pr $(PREFIXO)/share/jinga/scripts/
	printf '#!/bin/sh\n# Servidor LSP da Jinga. Ver docs/lsp.md.\nif ! command -v node >/dev/null 2>&1; then\n  echo "jinga-lsp precisa do node (o servidor usa vscode-languageserver)" >&2\n  exit 1\nfi\nexec node %s/share/jinga/lsp/server.js "$${@:---stdio}"\n' \
	        '$(PREFIXO)' | $(SEDO) tee $(PREFIXO)/bin/jinga-lsp >/dev/null
	$(SEDO) chmod 755 $(PREFIXO)/bin/jinga-lsp
	$(SEDO) cp -f $(PREFIXO)/bin/jinga-lsp $(PREFIXO)/bin/poolscript-lsp
ifneq ($(SO),Darwin)
	@$(MAKE) --no-print-directory install-mime PREFIXO=$(PREFIXO) 2>/dev/null \
	  || $(MAKE) --no-print-directory install-icone
endif

# A doc instalada é a da árvore, e só ela: a pasta sai inteira antes da
# cópia (copiar por cima deixava as páginas que saíram do repositório).
install-doc:
	$(SEDO) rm -rf "$(PREFIXO)/share/jinga/docs"
	@cd docs && find . -name '*.md' | while read -r f; do \
	    $(SEDO) install -D -m644 "$$f" "$(PREFIXO)/share/jinga/docs/$$f"; \
	  done

# Tipo MIME + ícone do `.pr` pro desktop. A base MIME é /usr/share, NÃO
# $(PREFIXO): é lá que está o registro das versões de antes, que esta
# instalação precisa sobrescrever. Pede root.
DADOS ?= /usr/share
install-mime:
	$(SEDO) install -d $(DADOS)/mime/packages \
	           $(DADOS)/icons/hicolor/scalable/mimetypes
	$(SEDO) install -m644 dados/zz-jinga.xml $(DADOS)/mime/packages/
	$(SEDO) install -m644 dados/icones/text-jinga.svg \
	        $(DADOS)/icons/hicolor/scalable/mimetypes/
	$(SEDO) rm -f $(DADOS)/mime/packages/zz-poolscript.xml \
	      $(DADOS)/icons/hicolor/scalable/mimetypes/text-poolscript.svg
	-$(SEDO) update-mime-database $(DADOS)/mime 2>/dev/null || true
	@$(SEDO) ./dados/espalha_icone.sh "$(DADOS)" instalar

# Só a LOGO, no diretório do usuário — não precisa de root.
DADOS_USUARIO ?= $(HOME)/.local/share
install-icone:
	@./dados/espalha_icone.sh "$(DADOS_USUARIO)" instalar

.PHONY: install install-doc install-mime install-icone desinstala

desinstala:
	$(SEDO) rm -f $(PREFIXO)/bin/jinga $(PREFIXO)/bin/jpkg $(PREFIXO)/bin/jinga-lsp \
	      $(PREFIXO)/bin/pool $(PREFIXO)/bin/psl $(PREFIXO)/bin/poolscript-lsp
	$(SEDO) rm -rf $(PREFIXO)/share/jinga $(PREFIXO)/share/poolscript
	$(SEDO_DADOS) rm -f $(DADOS)/mime/packages/zz-jinga.xml $(DADOS)/mime/packages/zz-poolscript.xml \
	      $(DADOS)/icons/hicolor/scalable/mimetypes/text-jinga.svg \
	      $(DADOS)/icons/hicolor/scalable/mimetypes/text-poolscript.svg
	-$(SEDO_DADOS) update-mime-database $(DADOS)/mime 2>/dev/null || true
	-$(SEDO_DADOS) ./dados/espalha_icone.sh "$(DADOS)" remover

# Confere que não sobrou nada de Python no binário.
verifica: pool
	@echo "== dependências dinâmicas =="; ldd $(BIN)/pool
	@echo "== símbolos de Python (deve ser vazio) =="; \
	  nm -uD $(BIN)/pool 2>/dev/null | grep -i python || echo "  nenhum"
	@echo "== tamanho =="; ls -lh $(BIN)/pool | awk '{print "  " $$5}'

limpa:
	rm -f $(BIN)/pool

.PHONY: verifica limpa

# ── suíte de testes (em C, sem Python) ──────────────────────────────────────
# Roda o `pool` de VERDADE em subprocesso, um por caso: caso que mata a VM
# (segfault/SIGFPE) vira falha relatada em vez de derrubar a bateria.
TESTE_FONTES := teste/ClangFILES/ps_teste.c teste/ClangFILES/casos_crash.c teste/ClangFILES/casos_inteiros.c \
                teste/ClangFILES/casos_erros.c teste/ClangFILES/casos_linguagem.c \
                teste/ClangFILES/casos_pendentes.c teste/ClangFILES/casos_cobertura.c \
                teste/ClangFILES/casos_diferencial.c teste/ClangFILES/casos_equivalencia.c \
                teste/ClangFILES/casos_oraculo.c teste/ClangFILES/casos_robustez.c \
                teste/ClangFILES/casos_libs.c teste/ClangFILES/casos_regex_re.c teste/ClangFILES/casos_python.c

# o binário se chama `testar` porque `teste` é a PASTA dos casos
# Compila num arquivo temporário e MOVE para bin/: o alvo e `bin/testar` (é
# ele que o `check` roda), e o temporário não é alvo de nada — é o que evitaria
# a dependência circular `bin/testar` → `testar` → `bin/testar`.
TESTE_TMP := $(BIN)/.testar.tmp$(EXE)
$(BIN)/testar$(EXE): $(TESTE_FONTES) teste/ClangFILES/ps_teste.h $(VM)/ps_ext.h $(RECURSOS)
	@mkdir -p $(BIN)
	$(CC) -O2 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Iteste -I$(VM) -I$(LIBS) -o $(TESTE_TMP) $(TESTE_FONTES) $(RECURSOS)
	@mv $(TESTE_TMP) $@

# `make check` = compila os dois e roda a suíte
# ── ferramentas prontas: sanitizers e analisador estático ───────────────────
# Não é caso escrito à mão: o ASan/UBSan instrumenta CADA acesso de memória e
# CADA operação com comportamento indefinido, e para no ponto exato. Acha a
# classe inteira (estouro de buffer, uso após liberar, shift inválido, overflow
# de signed) sem ninguém adivinhar o caso.
$(BIN)/pool-asan: $(FONTES) $(CABECALHOS) $(VM)/ps_versao.h $(MK)
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) -g -fsanitize=address,undefined -fno-omit-frame-pointer \
	  -I$(VM) -I$(LIBS) -o $@ $(FONTES) $(LIBS_TESTE)
# Os nomes sem `bin/` continuam valendo (`make pool-asan`), e são ATAJO: sem
# eles o arquivo velho que ficou na raiz de uma compilação anterior é tomado
# como o alvo — `make pool-debug` respondia "Nada a ser feito" e o binário de
# bin/ nunca saía. `.PHONY` tira o arquivo da raiz da jogada.
.PHONY: pool-asan
pool-asan: $(BIN)/pool-asan

# Análise estática do gcc: caminho de execução simbólico, acha vazamento,
# desreferência de NULL e uso de não-inicializado sem rodar o programa.
#
# `-fsyntax-only` NÃO serve aqui: o gcc para antes do GIMPLE e o analisador
# nunca chega a rodar — o alvo imprimia "nada" acontecesse o que acontecesse.
# Tem que compilar de verdade, jogando o objeto fora.
#
# Um arquivo por invocação, e não todos de uma vez: o `jinga_vm.c` sozinho
# esgota a memória desta máquina quando analisado junto com os outros.
# TETO DE MEMÓRIA, e ele não é opcional. Esta máquina tem 7,7 GB e costuma
# estar com ~3,5 GB livres; o `-fanalyzer` num fonte grande passa de 6 GB
# sozinho e o OOM killer derruba a sessão inteira, não só o gcc. O `ulimit -v`
# faz o GCC desistir e reportar, em vez de levar a máquina junto.
#
# `jinga_vm.c` (30 mil linhas) fica FORA por padrão pelo mesmo motivo: ele
# nunca terminou aqui. Ele é relatado como não coberto — em voz alta, porque
# omitir isso seria dizer "limpo" sobre metade do motor. Pra rodar mesmo assim,
# numa máquina que aguente:
#
#     make analisa ANALISA_TUDO=1 ANALISA_MB=12000
ANALISA_MB   ?= 2000
ANALISA_TUDO ?=
ANALISA_FORA := $(VM)/jinga_vm.c


ANALISA_ACEITOS := libdb.c:[0-9]*:[0-9]*:.*leak.of..strdup \
                   ps_win.h:[0-9]*:[0-9]*:.*leak.of.file.descriptor \
                   ps_lexer.c:[0-9]*:[0-9]*:.*leak.of..nv. \
                   libdb.c:[0-9]*:[0-9]*:.*double-.free..of..grande
ANALISA_ALVO := $(if $(ANALISA_TUDO),$(FONTES),$(filter-out $(ANALISA_FORA),$(FONTES)))

analisa:
	@set -f; achou=0; faltou=""; \
	if [ -z "$(GCC_GNU)" ]; then \
	  echo "  analisa: o -fanalyzer e do gcc; no macOS: brew install gcc"; exit 1; fi; \
	teto=1; \
	if ! (ulimit -v $$(($(ANALISA_MB) * 1024))) 2>/dev/null; then \
	  teto=0; \
	  echo "  analisa: SEM o teto de $(ANALISA_MB) MB — este sistema ($$(uname -s)) recusou o ulimit -v;"; \
	  echo "  o gcc roda com o limite que ja valia (ulimit -v: $$(ulimit -v)), e o que sair com erro sem achado vai pra NAO TERMINARAM"; \
	fi; \
	for f in $(ANALISA_ALVO); do \
	  saida=$$( (if [ $$teto -eq 1 ]; then ulimit -v $$(($(ANALISA_MB) * 1024)); fi; \
	             nice -n 19 $(GCC_GNU) $(CFLAGS) -I$(VM) -I$(LIBS) -fanalyzer -c -o /dev/null $$f) 2>&1 ); \
	  rc=$$?; \
	  aviso=$$(printf '%s\n' "$$saida" | grep -E "warning:|error:" | grep -v "^cc1"); \
	  for ac in $(ANALISA_ACEITOS); do \
	    aviso=$$(printf '%s\n' "$$aviso" | grep -v "$$ac" || true); \
	  done; \
	  aviso=$$(printf '%s\n' "$$aviso" | grep -v '^$$' || true); \
	  if [ -n "$$aviso" ]; then achou=1; printf '%s\n' "$$aviso"; fi; \
	  if [ $$rc -ne 0 ] && [ -z "$$aviso" ]; then faltou="$$faltou $$f"; fi; \
	done; \
	if [ $$achou -eq 0 ]; then echo "  -fanalyzer: nada nos analisados"; fi; \
	if [ -n "$$faltou" ]; then \
	  if [ $$teto -eq 1 ]; then echo "  NAO TERMINARAM (teto de $(ANALISA_MB) MB):$$faltou"; \
	  else echo "  NAO TERMINARAM (sem o teto de $(ANALISA_MB) MB: o gcc saiu com erro sem achado):$$faltou"; fi; fi; \
	$(if $(ANALISA_TUDO),true,echo "  FORA por padrao (grande demais p/ esta maquina): $(ANALISA_FORA)"); \
	if [ $$achou -ne 0 ]; then \
	  echo; \
	  echo "  Achado do analisador REPROVA. Falso positivo conferido vai pra"; \
	  echo "  ANALISA_ACEITOS (com o motivo escrito), nunca ignorado no silencio."; \
	  exit 1; \
	fi

# Valgrind: o que o ASan não pega — leitura de não-inicializado e o mapa de
# vazamento com a pilha de quem alocou. Roda UM script por vez; é ~30x mais
# lento que nativo, então não entra no `check`.
#
#     make memcheck PS=teste/e2e/ws.pr
PS ?= /dev/null
memcheck: pool
	valgrind --leak-check=full --show-leak-kinds=definite,indirect \
	         --track-origins=yes --error-exitcode=1 $(BIN)/pool $(PS)

.PHONY: memcheck


AVISOS_NIVEL ?= 1
avisos:
	@if [ -z "$(GCC_GNU)" ]; then \
	  echo "  avisos: -Wlogical-op e -Wformat-truncation sao do gcc; no macOS: brew install gcc"; exit 1; fi; \
	tudo=$$(for f in $(FONTES); do \
	    nice -n 19 $(GCC_GNU) $(CFLAGS) -Wlogical-op -Wshadow \
	      -Wformat-truncation=$(AVISOS_NIVEL) \
	      -I$(VM) -I$(LIBS) -c -o /dev/null $$f 2>&1 || echo "NAO COMPILOU: $$f"; \
	  done); \
	saida=$$(printf '%s\n' "$$tudo" | grep -E "warning:" | sort -u); \
	naocomp=$$(printf '%s\n' "$$tudo" | grep "^NAO COMPILOU: "); \
	falha=0; \
	if [ -n "$$saida" ]; then \
	  printf '%s\n' "$$saida"; \
	  echo; \
	  echo "avisos: $$(printf '%s\n' "$$saida" | wc -l) achado(s) — reprovando."; \
	  falha=1; \
	fi; \
	if [ -n "$$naocomp" ]; then \
	  printf '%s\n' "$$tudo" | grep -E "^[^ ].*error: "; \
	  printf '%s\n' "$$naocomp"; \
	  echo; \
	  echo "avisos: $$(printf '%s\n' "$$naocomp" | wc -l) fonte(s) nao compilaram com $(GCC_GNU) e nao foram conferidos — reprovando."; \
	  falha=1; \
	fi; \
	if [ $$falha -ne 0 ]; then exit 1; fi; \
	echo "  avisos extra (nivel $(AVISOS_NIVEL)): nenhum"

.PHONY: avisos

.PHONY: analisa

check: $(BIN)/pool testar
	$(BIN)/testar
	@echo
	# A MESMA suite com o codigo de maquina desligado: o interpretador
	# continua sendo a referencia, e os dois tem que concordar em tudo.
	JINGA_JIT=0 $(BIN)/testar
	@echo
	# Unidade em C: os ramos de erro dos modulos puros, que fonte .pr nao alcanca.
	@$(MAKE) --no-print-directory unidade
	@echo
	@$(BIN)/pool teste/jingaFILES/confere_metadata.pr
	@echo
	# A tabela que o --check usa pra quantidade e tipo dos argumentos dos
	# nativos (vm/aridades_medidas.inc) tem que bater com o motor: ela e
	# MEDIDA chamando cada nativo, e a lista de nomes de cada um tem que marcar
	# os opcionais pelo minimo medido. Nativo mudou sem regerar = vermelho.
	@$(BIN)/pool scripts/mede_aridades.pr --confere
	@echo
	# ASSERCOES: nenhum caso pode conferir menos do que o runner sabe conferir.
	# Eram 1577 gravados como `NULL, "<stderr>", -1` — sem stdout e sem rc.
	@$(BIN)/pool teste/jingaFILES/confere_assercoes.pr
	@echo
	# DUPLICADOS: dois casos com o mesmo fonte sao um teste e uma copia. Eram
	# 232 — o contador de casos mentindo sobre o alcance da suite.
	@$(BIN)/pool teste/jingaFILES/confere_duplicados.pr
	@echo
	# BUMP DE VERSAO: commit que mexe no motor tem que subir `vm/ps_versao.h`.
	# Sem isto, cinco commits de 29-30/12 entraram com a versao parada na 20.1.1
	# e dois builds diferentes responderam a mesma versao.
	@$(BIN)/pool scripts/confere_bump.pr
	@echo
	@$(BIN)/pool scripts/audita_doc.pr
	@echo
	# COBERTURA da doc, com catraca. O `audita_doc` acima confere a página que
	# EXISTE contra o motor e passa dizendo "nenhuma divergencia" — o que se le
	# como "esta completa". Ele nunca perguntou se a pagina existe: media 132 e
	# calava sobre 721 membros sem nenhuma, `hash.sha256` e `sys.stdin` entre
	# eles. Portao que aprova medindo 15% sem dizer que sao 15% e' pior que
	# portao nenhum, porque vira base pra afirmar que esta tudo conferido.
	@$(BIN)/pool teste/jingaFILES/confere_cobertura_doc.pr
	@echo
	# `//` na doc. O I11 tirou `//` de comentario e o fez divisao inteira; a doc
	# nao acompanhou e ficaram 179 paginas (725 ocorrencias) ensinando
	# `// comentario`. Quem copia um exemplo escreve codigo que nao compila — e
	# eu mesmo aprendi errado lendo a doc e escrevi `//` num exemplo novo. O
	# `audita_exemplos_doc` nao pegava: essas cercas nao sao ```ps.
	@$(BIN)/pool scripts/conserta_barra_doc.pr --portao
	@echo
	# STDLIB que a suite inteira nao chamava uma vez. O benchmark de cobertura
	# (`teste/jingaFILES/bench_cobertura.pr`) lista as funcoes em ZERO execucao, e eram 115
	# so em jinga_vm.c: `os.cwd`, `sys.platform`, `sys.stdin.read`,
	# `date.now`, as 63 constantes de socket. Documentadas e nao testadas.
	@$(BIN)/pool teste/jingaFILES/cobre_stdlib.pr
	@echo
	@$(BIN)/pool scripts/audita_c.pr
	@echo
	@$(BIN)/pool scripts/audita_exemplos_doc.pr
	@echo
	# P1 dos portoes (notas/PORTOES.md): todo exemplo da doc seguido de ```saida
	# ou ```erro roda e tem que dar exatamente aquilo, como o doctest do Python
	# e o `cargo test --doc` do Rust. Divergencia que ja e item aberto da lista
	# fica em teste/portoes_conhecidas.txt.
	@$(BIN)/pool scripts/confere_saida_doc.pr docs
	@echo
	# P2 dos portoes: cada membro do `--metadata` chamado do mesmo jeito no
	# `--check` (receptor tipado) e rodando (receptor `Object`, com JIT e sem),
	# isolado: o checador nao pode recusar o que o motor aceita (o `forAll`),
	# nem aceitar o que ele promete pegar. Divergencia que ja e item aberto da
	# lista fica em teste/portoes_conhecidas.txt (portao `p2`).
	@$(BIN)/pool scripts/confere_checador.pr
	@echo
	# P3 dos portoes: em cada bloco da doc, o servidor do editor conversado como
	# o VS Code faz (`editor/vscode/server.js`): o diagnostico e o do `--check`,
	# o hover de nenhum nome diz "nao definido" num programa que o `--check`
	# aprova, e o completion depois de `x.` tem o que o motor da ao tipo de `x`.
	# Sem o node ou sem o `npm install` em editor/vscode, vermelho: portao que nao
	# roda calado e falso verde. Divergencia que ja e item aberto da lista fica
	# em teste/portoes_conhecidas.txt (portao `p3`).
	@$(BIN)/pool scripts/confere_editor.pr
	@echo
	# P4 dos portoes, a gramatica: a pagina docs/linguagem/gramatica.md contra o
	# parser, nos dois sentidos, em todo bloco da doc, todo programa da suite
	# (`./testar --programas`) e programas sorteados da propria gramatica; o
	# `--ast` e o `--check` com o mesmo erro de sintaxe; cada token com a forma
	# lexica da classe dele; e toda regra usada. Chama o motor por lacos do
	# `sh`. Divergencia que ja e item aberto da lista fica em
	# teste/portoes_conhecidas.txt (portao `gramatica`).
	@$(BIN)/pool scripts/confere_gramatica.pr
	@echo
	# P4 dos portoes, a suite no checador: cada programa da suite passa pelo
	# `--check`, e a resposta bate com o que o caso espera (roda limpo = passa;
	# erro antes de rodar = recusa com a frase; erro rodando que a doc promete
	# pegar antes = recusa). Antes, a prova: cada regra reprova um caso feito
	# pra contradizer o motor. Divergencia que ja e item aberto fica em
	# teste/portoes_conhecidas.txt (portao `p4`).
	@$(BIN)/pool scripts/confere_suite.pr --prova
	@$(BIN)/pool scripts/confere_suite.pr
	@echo
	# P4 dos portoes, os programas gerados: programas tipados sorteados com a
	# semente fixa, cada um com o --check aprovando, a mesma saida com JIT e
	# sem, rc 0 e dentro do prazo; e uma variante com um erro que a doc
	# promete pegar antes de rodar (a classe e a linha no --check). Os achados
	# encolhidos (teste/p4_achados/) rodam antes; toda regra da gramatica tem
	# que ser usada. Achado que ja e item aberto fica em
	# teste/portoes_conhecidas.txt (portao `p4`).
	@$(BIN)/pool teste/jingaFILES/programas.pr
	@echo
	@$(BIN)/pool teste/jingaFILES/fuzz_replay.pr
	@echo
	# DEPURADOR: fala DAP com o motor igual o editor faz — breakpoint na linha
	# pedida, pilha, variaveis VIVAS no ponto (slot e reaproveitado entre
	# blocos, entao nome errado aqui e' silencioso), passo a passo, parada na
	# excecao e o grafico de execucao. Sobe dois processos `pool --debug`.
	@$(BIN)/pool teste/jingaFILES/depurador.pr
	@echo
	# Os EXEMPLOS de `examples/` — 16 programas que ninguem rodava. Sao a
	# primeira coisa que se le pra aprender a linguagem, e apodreciam em
	# silencio: a mudanca do indice quebrou dois de uma vez sem o gate ver.
	@$(BIN)/pool teste/jingaFILES/exemplos_roda.pr
	@echo
	# LEIS: o que vale pra TODO valor, não pra um exemplo. Barato o bastante
	# pro portão; o noturno roda fundo com a semente do dia.
	@$(MAKE) --no-print-directory leis
	@echo
	# Drivers de LOOPBACK: CLI+jpkg, sockets e o jinker a fundo. Ficavam fora de
	# qualquer alvo — escritos, passando, e sem ninguém rodando.
	@$(BIN)/pool teste/jingaFILES/cli_roda.pr
	@echo
	@$(BIN)/pool teste/jingaFILES/sockets_roda.pr
	@echo
	@$(BIN)/pool teste/jingaFILES/jinker_roda.pr
	@echo
	# Mongo: sobe o proprio mongod numa pasta efemera (em /tmp no Linux e no
	# macOS; no Windows, dentro da pasta corrente) e derruba. PULA se nao
	# houver binario.
	@$(BIN)/pool teste/jingaFILES/mongo_roda.pr
	@echo
	# LSP: o servidor agora e `editor/vscode/server.js`, sobre
	# `vscode-languageserver` (a implementacao de REFERENCIA do protocolo). O
	# teste o dirige como o VS Code faz. PULA sem node — o portao nao exige
	# ambiente de editor, mas nao finge que passou.
	@if command -v node >/dev/null 2>&1 && [ -d editor/vscode/node_modules/vscode-languageserver ]; then \
	    node editor/vscode/teste_servidor.js $(BIN)/pool; \
	  else \
	    echo "PULOU o teste do LSP — falta node ou 'npm install' em editor/vscode"; \
	  fi
	@echo
	# REALCE: as listas (tipos, builtins, excecoes) da gramatica do VS Code e do
	# syntax do Neovim saem do `--metadata`. Ficaram meses sem portao: a
	# gramatica divergiu (JSON, Long, PoolFile) e ninguem viu.
	@$(BIN)/pool scripts/gera_realce.pr --portao
	@echo
	# NEOVIM: a config do editor tambem apodrece. A do desenvolvedor ficou DIAS
	# truncada, sem o fechamento de () [] {}, e nada acusava.
	@editor/nvim/teste_nvim.sh
	@echo
	# INTELLIJ: o plugin contra os jars REAIS do IDEA e do LSP4IJ (stub que nao
	# casa so quebra em runtime), e o servidor respondendo ao LSP4J. PULA sem IDEA.
	@editor/intellij/plugin/teste_intellij.sh
	@echo
	@$(MAKE) --no-print-directory analisa
	@echo
	# Avisos extra (-Wlogical-op, -Wshadow, -Wformat-truncation) que o build
	# normal nao liga. Barato: e so recompilar com mais flags.
	@$(MAKE) --no-print-directory avisos
	@echo
	# A MESMA suite com as invariantes do motor ligadas. Sem isto o portao so
	# acha MORTE; com isto acha estado errado antes de virar morte.
	@$(MAKE) --no-print-directory check-debug
	@echo
	# E2E que nao precisa de servico externo. Ficou FORA do portao por um tempo,
	# e o preco foi libjinker.c e libdb.c em 0% de cobertura: nao por
	# falta de teste, mas porque o teste que os cobre nao entrava em portao nenhum.
	@$(MAKE) --no-print-directory check-e2e-local
	@echo
	@echo "FORA deste portao, e cada um tem alvo proprio porque e caro:"
	@echo "  make check-e2e   banco/mail/socket/mongo (servico externo de verdade)"
	@echo "  make check-asan  a MESMA suite sob ASan+UBSan (~4 min)"
	@echo "  make oom         falha de alocacao ponto a ponto (~5 min)"
	@echo "  make fuzz        fuzzer no front-end (FUZZ_T=<segundos>)"
	@echo "  make cobertura   linha E RAMO, por arquivo, com catraca"

# E2E: cada script sobe o que precisa e checa de ponta a ponta. Fica fora do
# `check` porque depende de serviço externo (Postgres, MySQL, mongod, SMTP) e
# porque é pesado.
#
# A ORDEM IMPORTA, e por isso não é mais um `for` sobre `*.pr`: o shell ordena
# alfabeticamente e `jinker_cli.pr` vinha ANTES de `jinker_srv.pr` — o cliente
# subia sem servidor, morria com "Connection refused", e o servidor ficava
# servindo até o timeout. O driver conhece o papel de cada script (par,
# sozinho, servidor sem cliente), espera a porta ABRIR em vez de dormir no
# escuro, e mata o servidor aconteça o que acontecer.
#
#     make check-e2e            # tudo
#     make check-e2e E2E=jinker # só o que casa com o filtro
E2E ?=
check-e2e: pool
	@$(BIN)/pool teste/jingaFILES/e2e_roda.pr $(E2E)

# E2E que NÃO precisa de serviço externo: arquivo, sqlite (embutida), socket
# (loopback) e o par jinker (loopback). São scripts que
# rodam em qualquer máquina, e são o caminho mais barato pra tirar
# `libjinker.c` e `libdb.c` dos 0% de cobertura — eles estão em
# zero não por serem código morto, mas porque só o e2e os toca e o e2e não
# entrava em portão nenhum.
#
# Os três de uma letra vão COM o `.pr`: o `e2e_roda.pr` escolhe pelo PEDAÇO do
# nome, e `c` sozinho casava também `jinker_cli` (o par jinker inteiro de
# novo), `mail_local`, `socket` e `qrcode`; `d` casava o `db.pr`, que precisa
# de banco, e o `qrcode`. Com o `.pr` cada um casa só o próprio arquivo.
E2E_SEM_SERVICO := arquivo sqlite socket pkg mail_local jinker qrcode c.pr d.pr f.pr
# DIZ QUAL alvo caiu. Antes o laço só levantava uma flag e o fim imprimia
# "e2e local: FALHOU" — treze alvos rodados, nenhum nome. Portão que reprova
# sem dizer o quê obriga a rodar tudo de novo à mão pra descobrir, que é o
# oposto do que ele existe pra fazer.
#
# Cada alvo com TIMEOUT próprio: um servidor que não sobe pendurava o alvo
# inteiro, e o que se via era a máquina travando, não um teste falhando.
#
# Esse TIMEOUT de fora é a rede pro DRIVER travar; o prazo de cada script é do
# próprio `e2e_roda.pr` (120 s por script, 20 s pra porta abrir, 6 s pra sair
# depois do SIGTERM). O pior caso do par jinker é 20 + 2 x (120 + 6) + 6 =
# 278 s, e com 180 o `timeout` de fora matava no meio um par lento e vivo. No
# Windows é pior: o `timeout` do MSYS2 encerra só o `pool.exe` do driver, os
# filhos dele ficam órfãos segurando a porta 28840 e derrubam o alvo seguinte.
# Por isso o de fora fica ACIMA do pior caso do driver.
E2E_TIMEOUT ?= 300

check-e2e-local: pool
	@if [ -z "$(TIMEOUT)" ]; then \
	  echo "e2e local: falta o comando timeout (no macOS ele vem do coreutils: brew install coreutils, que traz o gtimeout)"; \
	  exit 1; \
	fi; \
	caidos=""; \
	for alvo in $(E2E_SEM_SERVICO); do \
	  $(TIMEOUT) $(E2E_TIMEOUT) $(BIN)/pool teste/jingaFILES/e2e_roda.pr $$alvo || caidos="$$caidos $$alvo"; \
	done; \
	if [ -n "$$caidos" ]; then \
	  echo "e2e local: FALHARAM ->$$caidos"; \
	  echo "  rode um por vez: $(BIN)/pool teste/jingaFILES/e2e_roda.pr <alvo>"; \
	  exit 1; \
	fi; \
	echo "e2e local: ok"

.PHONY: check-e2e check-e2e-local

# ── injeção de falha de alocação (a técnica do SQLite) ──────────────────────
# Toda correção da classe C da auditoria é um caminho de falta de memória, e
# NENHUM jamais executou: o gcov mostrava `if (!mn)` avaliado 42x com o ramo
# verdadeiro nunca tomado. O Linux dá /dev/full de graça e por isso o I/O pôde
# ser testado; memória não tem equivalente, então a gente fabrica.
#
# `--wrap` é do linker: nenhuma linha do motor muda, o código testado é o
# código de produção. Ver teste/ClangFILES/ps_oom.c.
# Testes de UNIDADE em C: linka SÓ os módulos puros (hash, regex, ast) e chama
# as funções direto. É o que fura o teto de ~60% de ramo da suíte `.pr`, que
# por construção não alcança tratamento de erro — não existe programa Jinga
# que faça um `malloc` falhar ou passe um buffer curto pro base64.
# No Windows o binário é `unidade.exe`, e as bibliotecas estão em LIBS_UNIDADE.
#
# `.PHONY`: compila e RODA a cada chamada, nos três sistemas. Como alvo de
# arquivo, o binário nascia na mesma receita que o roda: uma rodada que
# reprovava deixava o binário mais novo que os fontes, e o `make unidade`
# seguinte (o do `check`) dizia "is up to date" e saía 0 sem rodar caso
# nenhum. Compilar toda vez também tira o binário velho de quando só um
# cabeçalho da VM mudou, que esta regra não lista.
unidade: teste/ClangFILES/unidade.c $(VM)/ps_pilha.c $(LIBS)/libhash.c $(LIBS)/libregex.c $(LIBS)/tbunicode.c $(VM)/ps_ast.c $(MK)
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) -g -I$(VM) -I$(LIBS) -o $(BIN)/unidade$(EXE) teste/ClangFILES/unidade.c \
	  $(VM)/ps_pilha.c $(LIBS)/libhash.c $(LIBS)/libregex.c $(LIBS)/tbunicode.c $(VM)/ps_ast.c $(LIBS_UNIDADE)
	@./$(BIN)/unidade$(EXE)

.PHONY: unidade

$(BIN)/pool-oom: $(FONTES) $(CABECALHOS) teste/ClangFILES/ps_oom.c $(VM)/ps_versao.h $(MK)
	@mkdir -p $(BIN)
	$(CC) $(CFLAGS) -g -I$(VM) -I$(LIBS) -o $@ $(FONTES) teste/ClangFILES/ps_oom.c \
	  -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=strdup \
	  $(LIBS_POOL)
.PHONY: pool-oom
pool-oom: $(BIN)/pool-oom

# Falha a i-ésima alocação de cada programa de teste/jingaFILES/oom_varre.pr. Passar não é
# "não deu erro": é "morreu limpo" — segfault, liberação dupla e trava reprovam.
oom: $(BIN)/pool-oom
	@$(BIN)/pool teste/jingaFILES/oom_varre.pr

.PHONY: oom

# ── fuzzer no front-end (libFuzzer, clang) ──────────────────────────────────
# A suíte é 100% de entradas FIXAS: nada gera entrada nova. A libFuzzer muta
# guiada por COBERTURA — vê que ramos cada entrada alcançou e prioriza as que
# abrem caminho novo. Roda só o `--check` (lexer+parser+compilador), sem
# executar bytecode: é o caminho onde entrada torta faz estrago.
#
# Achado vira arquivo `crash-*`, que JÁ É o caso de regressão (modelo do Go).
FUZZ_FONTES := $(filter-out $(VM)/main.c,$(FONTES))
FUZZ_T ?= 120
FUZZ_CORPUS := teste/fuzz_corpus

$(BIN)/pool-fuzz: $(FUZZ_FONTES) $(CABECALHOS) teste/ClangFILES/ps_fuzz.c $(VM)/ps_versao.h $(MK)
	@mkdir -p $(BIN)
	clang -O1 -g -fsanitize=fuzzer,address,undefined -fno-omit-frame-pointer \
	  -Wno-everything $(INC_POOL) \
	  -o $@ $(FUZZ_FONTES) teste/ClangFILES/ps_fuzz.c $(LIBS_TESTE)
.PHONY: pool-fuzz
pool-fuzz: $(BIN)/pool-fuzz

# Semeia o corpus com os programas que a suíte já tem: o fuzzer parte de
# entrada VÁLIDA e muta a partir dela, em vez de descobrir a sintaxe do zero.
semeia: pool
	@$(BIN)/pool teste/jingaFILES/fuzz_semeia.pr

# Depois de fuzzar, o que foi achado FICA: `teste/fuzz_achados/` é versionado
# (ver .gitignore) e o `make check` replaya tudo em todo portão. Sem isso, o
# crash de hoje é redescoberto amanhã.
fuzz: pool-fuzz semeia
	@mkdir -p teste/fuzz_achados
	@echo "fuzzando por $(FUZZ_T)s (ajuste com FUZZ_T=<segundos>)"
	@ASAN_OPTIONS=detect_leaks=1 $(BIN)/pool-fuzz $(FUZZ_CORPUS) \
	  -max_total_time=$(FUZZ_T) -max_len=65536 -timeout=10 \
	  -artifact_prefix=teste/fuzz_achados/ -print_final_stats=1

.PHONY: fuzz semeia

# ── teste de propriedade (metamorphic), com entrada NOVA a cada execução ────
# `casos_equivalencia` é a melhor ideia da suíte e estava congelada em 148
# exemplos. Congelado não acha nada novo.
PROP_N ?= 200
PROP_SEMENTE ?= 1
propriedade: pool
	@$(BIN)/pool teste/jingaFILES/propriedade.pr $(PROP_N) $(PROP_SEMENTE)

.PHONY: propriedade

# ── LEIS da linguagem (property testing com shrinking) ──────────────────────
# A única família de teste onde não existe valor esperado gravado: cada lei
# vale pra QUALQUER valor sorteado, então ela não encoda a saída de ontem —
# que é o defeito estrutural do oráculo e do diferencial (fotografia).
# `nice -n 19` porque a máquina de desenvolvimento trava com carga, e este
# alvo entrou no `make check`, que roda o tempo todo.
LEIS_N ?= 300
LEIS_SEMENTE ?= 1
leis: pool
	@nice -n 19 $(BIN)/pool teste/jingaFILES/leis.pr $(LEIS_N) $(LEIS_SEMENTE)

.PHONY: leis

# ── a MESMA suíte, sob ASan+UBSan ───────────────────────────────────────────
# A suíte roda o binário -O2, que é exatamente o que ESCONDE a classe de
# defeito de memória: leitura fora de faixa em -O2 costuma "funcionar". O
# `pool-asan` já existia e nada o rodava — este alvo é a ligação que faltava.
# VAZAMENTO CONTA: a detecção ficava desligada (`detect_leaks=0`), e com ela a
# tabela de capturas de toda closure, que nunca era solta, passava em todo
# portão. Ligada, qualquer memória que o motor não devolve reprova o caso.
check-asan: $(BIN)/pool-asan testar
	@echo "suite inteira sob AddressSanitizer + UBSan + LeakSanitizer…"
	@PS_POOL=$(BIN)/pool-asan ASAN_OPTIONS=detect_leaks=1:abort_on_error=0 \
	  UBSAN_OPTIONS=print_stacktrace=1 nice -n 19 $(BIN)/testar

.PHONY: check-asan

# ── build de asserção: a MESMA suíte com as invariantes valendo ─────────────
# Sem isto, ASan, fuzzer e injeção de falha só acham MORTE, nunca ESTADO
# ERRADO: um `sp` desequilibrado ou um ObjType impossível só viram falha
# quando viram segfault, e com 41% de ramo coberto há muito caminho onde não
# viram. É o `--with-pydebug` do CPython, o `DCHECK` do V8, o `SQLITE_DEBUG`.
#
# Roda a suíte inteira contra o binário com `-DPS_DEBUG`. Invariante quebrada
# vira `abort()`, e o runner (subprocesso por caso) reporta como morte por
# sinal em vez de derrubar a bateria.
#
# O MESMO ambiente do `pool`, senão a suíte mede outro programa. No Windows
# isso é o manifesto de RECURSOS (UTF-8 em argv, ambiente e nomes de arquivo:
# sem ele um caminho com acento chega na página de código antiga) e a pilha de
# 8 MB, que vem no LIBS_TESTE (lá igual ao LIBS_POOL). O arquivo é
# `pool-debug.exe`; o `testar` completa o `.exe` do PS_POOL.
$(BIN)/pool-debug: $(FONTES) $(CABECALHOS) $(VM)/ps_versao.h $(RECURSOS) $(MK)
	@mkdir -p $(BIN)
	$(CC) -O1 -g -DPS_DEBUG $(CFLAGS_BASE) -I$(VM) -I$(LIBS) -o $@ $(FONTES) $(RECURSOS) $(LIBS_TESTE)
.PHONY: pool-debug
pool-debug: $(BIN)/pool-debug

check-debug: $(BIN)/pool-debug testar
	@echo "suite inteira com as invariantes do motor ligadas…"
	@PS_POOL=$(BIN)/pool-debug nice -n 19 $(BIN)/testar

.PHONY: check-debug

# ── cobertura ───────────────────────────────────────────────────────────────
# A auditoria de testes apontou que cobertura NUNCA tinha sido medida. E a
# métrica que importa é RAMO TOMADO, não linha: 93% de linha no parser eram 67%
# de ramos. Linha superestima — é a razão de o SQLite medir MC-DC.
# `pool` como pré-requisito: o alvo TERMINA no portão (`./pool
# teste/jingaFILES/cobertura_portao.pr`), e no CI não havia `./pool` — o job morria no
# último passo sem ter comparado nada.
cobertura: $(BIN)/pool testar
	@rm -rf cob && mkdir -p cob
	# `-fprofile-update=atomic`: o motor tem threads (o pool que faz as
	# chamadas bloqueantes das fibras enquanto o laço de eventos segue), e o
	# contador comum do gcov é `x++` sem trava. Dois `x++` ao mesmo tempo
	# perdem um, os contadores de um mesmo bloco deixam de fechar a conta, e
	# o lcov recusa a medição ("negative count" em ps_so.h, no
	# `ps_sock_escreve` que a thread principal e as do pool chamam).
	$(CC) -O0 -g --coverage -fprofile-update=atomic $(CFLAGS_BASE) -I$(VM) -I$(LIBS) -o cob/pool $(FONTES) $(LIBS_TESTE)
	@echo "rodando a suite contra o binario instrumentado…"
	@PS_POOL=cob/pool nice -n 19 $(BIN)/testar 2>&1 | tail -2
	# O PORTÃO INTEIRO, não só o `testar`. Enquanto a medição rodava apenas a
	# suíte, `libjinker.c`, `libdb.c` e os 113 nativos de socket
	# apareciam em 0% — não por falta de teste, mas porque o teste que os cobre
	# (e2e local, drivers .pr) rodava FORA da medição. Número que ignora metade
	# do portão manda corrigir o que já está coberto.
	# A unidade em C tem que entrar na MEDIÇÃO, senão os ramos que só ela
	# alcança continuam contando como descobertos.
	# O MESMO link do alvo `unidade` (com LIBS_UNIDADE): com outro link a
	# falha acontecia, o `2>/dev/null` escondia e o `|| true` seguia — a
	# unidade nunca entrou na medição. Falha de link ou de teste agora derruba
	# o alvo.
	@echo "rodando os testes de unidade instrumentados…"
	@$(CC) -O0 -g --coverage $(CFLAGS_BASE) -I$(VM) -I$(LIBS) -o cob/unidade teste/ClangFILES/unidade.c \
	  $(VM)/ps_pilha.c $(LIBS)/libhash.c $(LIBS)/libregex.c $(LIBS)/tbunicode.c $(VM)/ps_ast.c $(LIBS_UNIDADE)
	@./cob/unidade > /dev/null
	@echo "rodando os drivers .pr e o e2e local contra o mesmo binario…"
	@for d in teste/jingaFILES/confere_metadata.pr scripts/audita_doc.pr \
	          scripts/audita_exemplos_doc.pr \
	          teste/jingaFILES/fuzz_replay.pr teste/jingaFILES/cli_roda.pr teste/jingaFILES/sockets_roda.pr \
	          teste/jingaFILES/jinker_roda.pr teste/jingaFILES/mongo_roda.pr teste/jingaFILES/depurador.pr; do \
	  nice -n 19 ./cob/pool $$d >/dev/null 2>&1 || true; \
	done
	# E os que PRECISAM de serviço também, quando ele existe: `db` (PostgreSQL,
	# MySQL) e `mongo` cobrem os drivers de `libdb.c` e `libmongo.c` que o
	# sqlite não alcança — pg_exec, a conversão de `?` pra `$1`, o mapa de
	# SQLSTATE. Cada um imprime PULOU e sai 0 quando o serviço não está de pé,
	# então isto é seguro: na máquina com banco a medição sobe, na CI sem banco
	# ela fica igual. O `|| true` não esconde falha de teste — quem cobra esses
	# scripts é o `make check-e2e`; aqui eles só MEDEM.
	@for alvo in $(E2E_SEM_SERVICO) db mongo mail ws; do \
	  nice -n 19 ./cob/pool teste/jingaFILES/e2e_roda.pr $$alvo >/dev/null 2>&1 || true; \
	done
	# A saida de cada lcov vai pra um arquivo em cob/, nao pro /dev/null: la a
	# mensagem de erro sumia, e o log do CI mostrava so o "Error 1" do make.
	# Se o lcov falha, o fim do arquivo dele sai aqui antes de o alvo cair.
	@lcov --capture --directory . --output-file cob/bruto.info \
	  --rc branch_coverage=1 --ignore-errors mismatch,source,empty >cob/lcov_captura.txt 2>&1 \
	  || { echo "cobertura: o lcov --capture falhou; o fim de cob/lcov_captura.txt:"; \
	       tail -n 40 cob/lcov_captura.txt; exit 1; }
	@lcov --extract cob/bruto.info "*/vm/*" --output-file cob/vm.info \
	  --rc branch_coverage=1 --ignore-errors empty >cob/lcov_extrai.txt 2>&1 \
	  || { echo "cobertura: o lcov --extract falhou; o fim de cob/lcov_extrai.txt:"; \
	       tail -n 40 cob/lcov_extrai.txt; exit 1; }
	@genhtml cob/vm.info --output-directory cob/html --branch-coverage \
	  >/dev/null 2>&1 || true
	@echo; lcov --summary cob/vm.info --rc branch_coverage=1 >cob/lcov_resumo.txt 2>&1 \
	  || { echo "cobertura: o lcov --summary falhou; o fim de cob/lcov_resumo.txt:"; \
	       tail -n 40 cob/lcov_resumo.txt; exit 1; }; \
	  tail -6 cob/lcov_resumo.txt
	@echo; echo "detalhe por arquivo:  cob/html/index.html"
	@echo
	# PORTÃO: compara ARQUIVO POR ARQUIVO com o baseline versionado. Percentual
	# agregado não decide nada — queda de 10 pontos num arquivo some na média de
	# 17, e foi assim que a mesma cobertura reapareceu em três auditorias
	# seguidas sem ninguém saber quando piorou.
	@$(BIN)/pool teste/jingaFILES/cobertura_portao.pr

.PHONY: cobertura
