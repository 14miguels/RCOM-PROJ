# Experiência 6 — Configuração dos PCs e Testes FTP (Bancada 10, `Y = 10`)

## 4. Configurar os 3 computadores (`tux104`, `tux103`, `tux102`)

1. **No `tux104` (router Linux):**
   ```bash
   sudo su
   ifconfig if_e1 up
   ifconfig if_e1 172.16.100.254/24
   ifconfig if_e2 up
   ifconfig if_e2 172.16.101.253/24
   sysctl net.ipv4.ip_forward=1
   sysctl net.ipv4.icmp_echo_ignore_broadcasts=0
   iptables -P FORWARD ACCEPT
   iptables -F FORWARD
   route add -net 172.16.1.0/24 gw 172.16.101.254
   echo "nameserver 10.227.20.3" > /etc/resolv.conf
   ```
   * **Verificação:** `ip -br a` mostra `if_e1` e `if_e2` em estado `UP` com os IPs certos e `route -n` inclui a rota para `172.16.1.0` via `172.16.101.254`.

2. **No `tux103` (cliente FTP principal):**
   ```bash
   sudo su
   ifconfig if_e1 up
   ifconfig if_e1 172.16.100.1/24
   route add -net 172.16.101.0/24 gw 172.16.100.254
   route add -net 172.16.1.0/24 gw 172.16.100.254
   echo "nameserver 10.227.20.3" > /etc/resolv.conf
   ```
   * **Verificação:** Executa `ping -c 3 ftp.netlab.fe.up.pt`. Se receberes resposta de `172.16.1.10`, toda a rede está a funcionar corretamente.

3. **No `tux102` (segundo cliente FTP, para o teste simultâneo):**
   ```bash
   sudo su
   ifconfig if_e1 up
   ifconfig if_e1 172.16.101.1/24
   route add -net 172.16.100.0/24 gw 172.16.101.253
   route add -net 172.16.1.0/24 gw 172.16.101.254
   echo "nameserver 10.227.20.3" > /etc/resolv.conf
   ```
   * **Verificação:** Executa `ping -c 3 ftp.netlab.fe.up.pt` e confirma que responde de `172.16.1.10`.

---

## 5. Executar e testar a Experiência 6

### Ficheiros disponíveis no servidor FTP
* **Modo anónimo:**
  * `pipe.txt` (~189 Bytes)
  * `/pub/teste.txt` (~6 Bytes)
  * `/pub/ubuntu-26.04-desktop-amd64.iso` (~6.6 GB)
* **Modo autenticado (`rcom:rcom`):**
  * `/var/ftp/pipe.txt` (~189 Bytes)
  * `/var/ftp/pub/teste.txt` (~6 Bytes)
  * `/var/ftp/pub/ubuntu-26.04-desktop-amd64.iso` (~6.6 GB)

### Passos de execução

1. **Compilar a aplicação `download` no `tux103`** (e copiar ou compilar também no `tux102` para o teste simultâneo):
   ```bash
   gcc -Wall -o download download.c
   ```
   *(Ajusta o comando se usares `Makefile` ou vários ficheiros `.c`.)*
   * **Verificação:** O executável `download` é criado sem erros de compilação.

2. **Teste 1 — Transferências pequenas (validação funcional e captura limpa de FTP/TCP):**
   * Abre o Wireshark no `tux103` (`wireshark &`), seleciona **`if_e1`** e clica em **Start**.
   * No terminal do `tux103`, testa o modo anónimo e o modo autenticado (`rcom:rcom`):
     ```bash
     # Modo anónimo
     ./download ftp://ftp.netlab.fe.up.pt/pipe.txt
     ./download ftp://ftp.netlab.fe.up.pt/pub/teste.txt

     # Modo autenticado (rcom:rcom)
     ./download ftp://rcom:rcom@ftp.netlab.fe.up.pt/var/ftp/pipe.txt
     ./download ftp://rcom:rcom@ftp.netlab.fe.up.pt/var/ftp/pub/teste.txt
     ```
   * Para a captura no Wireshark e guarda em `exp6_small.pcapng`.
   * **Verificação:** `ls -lh` confirma `pipe.txt` (~189 Bytes) e `teste.txt` (~6 Bytes) na diretoria atual, e `cat pipe.txt` / `cat teste.txt` mostram o conteúdo intacto.

3. **Teste 2 — Transferência grande (controlo de congestão e concorrência TCP entre `tux103` e `tux102`):**
   *(Como o `.iso` tem 6.6 GB, 20 a 30 segundos chegam para observar o controlo de congestão sem encher o disco nem o Wireshark.)*
   * Inicia uma nova captura no Wireshark no `tux103` em **`if_e1`**.
   * Arranca o download do `.iso` no **`tux103`**:
     ```bash
     ./download ftp://ftp.netlab.fe.up.pt/pub/ubuntu-26.04-desktop-amd64.iso
     ```
     *(Em alternativa, em modo autenticado: `./download ftp://rcom:rcom@ftp.netlab.fe.up.pt/var/ftp/pub/ubuntu-26.04-desktop-amd64.iso`.)*
   * **Passados ~10 segundos**, arranca o mesmo download no **`tux102`**:
     ```bash
     ./download ftp://ftp.netlab.fe.up.pt/pub/ubuntu-26.04-desktop-amd64.iso
     ```
   * Deixa ambos correr em paralelo durante **~15 segundos**, depois para os downloads com `Ctrl+C` (ou fecha o do `tux102` primeiro para ver o débito do `tux103` voltar a subir).
   * Para a captura no Wireshark no `tux103`, guarda em `exp6_concurrent.pcapng` e apaga o `.iso` parcial (`rm -f ubuntu-26.04-desktop-amd64.iso`).
   * **Verificação:** A captura guarda os pacotes de dados da transferência no `tux103` antes e durante a entrada do `tux102`.

4. **Teste 3 — Servidores FTP Públicos (Internet — modo anónimo e autenticado):**
   *(Estes testes podem ser executados na bancada, se tiveres rota/NAT para a Internet, ou num PC pessoal com ligação à Internet.)*
   ```bash
   # URL 1 — Modo anónimo (FEUP / UP)
   ./download ftp://ftp.up.pt/pub/archlinux/archive/iso/arch-0.8-base-i686.iso

   # URL 2 — Modo autenticado (demo:password)
   ./download ftp://demo:password@test.rebex.net/readme.txt

   # URL 3 — Modo anónimo explícito (anonymous:anonymous)
   ./download ftp://anonymous:anonymous@ftp.bit.nl/speedtest/100mb.bin
   ```
   * **Verificação:** `readme.txt` é descarregado com sucesso no modo autenticado e os ficheiros binários grandes (`arch-0.8-base-i686.iso` e `100mb.bin`) iniciam a transferência corretamente (podes interromper com `Ctrl+C` após alguns segundos e limpar com `rm -f`).

5. **Em caso de problemas na resolução de nomes (DNS):**
   Se `gethostbyname` ou `ping` falhar ao resolver o hostname com `10.227.20.3`, substitui o servidor DNS em `/etc/resolv.conf` por um dos seguintes:
   ```bash
   # Opção 1 (FEUP/UP)
   echo "nameserver 193.136.28.10" > /etc/resolv.conf

   # Opção 2 (FEUP/UP)
   echo "nameserver 193.136.28.9" > /etc/resolv.conf

   # Opção 3 (Google DNS)
   echo "nameserver 8.8.8.8" > /etc/resolv.conf
   ```

6. **Confirmar os dados no Wireshark antes de sair da bancada:**
   * **Comandos FTP de controlo (usar `exp6_small.pcapng`):** aplica o filtro `ftp`, clica com o botão direito num pacote → `Follow → TCP Stream`.
   * **Fases TCP (estabelecimento, dados, terminação):** `Statistics → Flow Graph` (ativa *Limit to display filter*).
   * **ARQ e controlo de congestão (usar `exp6_concurrent.pcapng`):** seleciona um pacote da ligação TCP de dados → `Statistics → TCP Stream Graphs → Time-Sequence (tcptrace)` e `Throughput` (para observar a queda/partilha de débito quando o `tux102` entra).
   * **Verificação:** Consegues ver os dois fluxos TCP (controlo na porta 21 e dados na porta passiva), os números `Seq`/`Ack` e a evolução do débito no gráfico.