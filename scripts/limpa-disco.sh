#!/bin/bash
# Limpeza periódica do /var (disco de 18 GB): cache de pacotes, journals
# antigos, cache temporário e log rotacionado. NÃO toca em pacote instalado
# nem em arquivo do sistema — só no que é reconstruível.
#
# Sem "sudo": roda como root pelo unit systemd (limpa-disco.service).
set -u
# 1) .deb já instalados: o apt os baixa de novo se precisar
apt-get clean -y
# 2) journals: mantém os últimos 7 dias e no máximo 200 MB
journalctl --vacuum-time=7d --vacuum-size=200M >/dev/null 2>&1
# 3) cache do apt e restos de instalação
apt-get autoclean -y >/dev/null 2>&1
rm -rf /var/cache/apt/archives/partial/* /var/tmp/* 2>/dev/null
# 4) logs comprimidos velhos
find /var/log -type f \( -name '*.gz' -o -name '*.1' \) -mtime +30 -delete 2>/dev/null
# 5) relatório (vai pro journal deste serviço)
df -h / | tail -1
