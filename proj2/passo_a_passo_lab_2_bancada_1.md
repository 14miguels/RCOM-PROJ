# Lab. 2 - Redes de Computadores (Passo a Passo - Bancada 1, `Y = 1`)

## Preparação Inicial

1. **Privilégios e pasta limpa** (executar no `tux12`, `tux13` e `tux14`):
   ```bash
   sudo su
   mkdir -p /home/netedu/lab2_grupo
   ```
2. **Acesso à consola série (Switch / Router MikroTik):**
   * Liga o cabo de consola no *patch panel* à porta **`2 (SW CONS)`** para o Switch ou **`1 (ROUTER CONS)`** para o Router $R_C$.
   * Abre o `gtkterm` no computador ligado à porta série (`/dev/ttyS0`, velocidade **115200 bps**).
   * Login: utilizador `admin`, palavra-passe em branco.
   * *(Opcional)* Repor configuração de fábrica:
     ```text
     /system reset-configuration
     ```
     Escreve `y` e carrega em `ENTER`.

---

## Mapa de IPs da Bancada 1 (`Y = 1`)

| Equipamento | Interface | Endereço IP | Endereço MAC (anotar) | Bridge no Switch |
| :--- | :--- | :--- | :--- | :--- |
| **`tux13`** | `if_e1` | `172.16.10.1/24` | `8c:90:2d:fd:c6:1d` | `bridge10` |
| **`tux14`** | `if_e1` | `172.16.10.254/24` | *(anotar)* | `bridge10` |
| **`tux14`** | `if_e2` | `172.16.11.253/24` | *(anotar)* | `bridge11` |
| **`tux12`** | `if_e1` | `172.16.11.1/24` | *(anotar)* | `bridge11` |
| **Router $R_C$** | `ether2` | `172.16.11.254/24` | *(anotar)* | `bridge11` |
| **Router $R_C$** | `ether1` | `172.16.1.11/24` | *(cabo azul -> porta 24)* | — |
| **Servidor FTP** | — | `172.16.1.10` | — | *(rede `172.16.1.0/24`)* |
| **Servidor DNS** | — | `10.227.20.3` | — | *(rede `if_mng`)* |

---

## Parte 1 — Testar o protocolo FTP manualmente (Telnet)

1. Abrir ligação de controlo na porta `21`:
   ```bash
   telnet ftp.netlab.fe.up.pt 21
   ```
2. Enviar os comandos um a um:
   ```text
   USER anonymous
   PASS anonymous@
   TYPE I
   PASV
   ```
3. A resposta ao `PASV` devolve `(h1,h2,h3,h4,p1,p2)`. Calcular a porta de dados:
   $$\text{porta} = 256 \times p_1 + p_2$$
4. **Noutro terminal**, abrir a ligação de dados:
   ```bash
   telnet <h1.h2.h3.h4> <porta>
   ```
5. **No 1.º terminal**, pedir o ficheiro e encerrar:
   ```text
   RETR /pub/<nome_do_ficheiro>
   QUIT
   ```

---

## Parte 2 / Exp. 1 — Configurar uma rede IP (`tux13` e `tux14`)

1. **No `tux13`**, configurar `if_e1` e confirmar estado (`UP` e `RUNNING`):
   ```bash
   ifconfig if_e1 up
   ifconfig if_e1 172.16.10.1/24
   ifconfig if_e1
   ```
2. **No `tux14`**, configurar `if_e1` e anotar o MAC:
   ```bash
   ifconfig if_e1 up
   ifconfig if_e1 172.16.10.254/24
   ifconfig if_e1
   ```
3. **No `tux13`**, testar conectividade, consultar tabelas e limpar entrada ARP:
   ```bash
   ping -c 4 172.16.10.254
   route -n
   arp -a
   arp -d 172.16.10.254
   ```
4. **Wireshark no `tux13`:** executar `wireshark &`, selecionar **`if_e1`** e clicar em **Start**.
5. **No `tux13`**, executar ping durante alguns segundos (`Ctrl+C` para parar):
   ```bash
   ping 172.16.10.254
   ```
6. **Wireshark no `tux13`:** clicar em **Stop**, aplicar o filtro `arp || icmp` e guardar em `/home/netedu/lab2_grupo/exp1.pcapng`.

---

## Parte 2 / Exp. 2 — Duas Bridges no Switch (`bridge10` e `bridge11`)

1. **No `tux12`**, configurar `if_e1` e anotar o MAC:
   ```bash
   ifconfig if_e1 up
   ifconfig if_e1 172.16.11.1/24
   ifconfig if_e1
   ```
2. **Confirmar portas físicas no Switch:** verificar em que portas (`etherA`, `etherB`, `etherC`) estão ligados `tux13 E1`, `tux14 E1` e `tux12 E1`.
3. **Na consola do Switch MikroTik (`SW CONS`)**, criar as bridges e mover as portas:
   ```text
   /interface bridge add name=bridge10
   /interface bridge add name=bridge11
   /interface bridge port print brief

   /interface bridge port remove [find interface=etherA]
   /interface bridge port remove [find interface=etherB]
   /interface bridge port remove [find interface=etherC]

   /interface bridge port add bridge=bridge10 interface=etherA
   /interface bridge port add bridge=bridge10 interface=etherB
   /interface bridge port add bridge=bridge11 interface=etherC
   /interface bridge port print brief
   ```
   *(onde `etherA` = `tux13 E1`, `etherB` = `tux14 E1`, `etherC` = `tux12 E1`)*
4. **Wireshark no `tux13` (`if_e1`):** clicar em **Start**.
5. **No `tux13`**, testar ping ao `tux14` (passa) e ao `tux12` (falha):
   ```bash
   ping -c 4 172.16.10.254
   ping -c 4 172.16.11.1
   ```
6. **Wireshark no `tux13`:** clicar em **Stop** e guardar (`exp2_pings.pcapng`).
7. **Broadcast 1:** iniciar captura Wireshark na `if_e1` nos **3 PCs** (`tux12`, `tux13`, `tux14`) e executar no **`tux13`** (`Ctrl+C` após uns segundos):
   ```bash
   ping -b 172.16.10.255
   ```
   Parar as 3 capturas, observar com o filtro `icmp` e guardar.
8. **Broadcast 2:** reiniciar capturas na `if_e1` nos **3 PCs** e executar no **`tux12`**:
   ```bash
   ping -b 172.16.11.255
   ```
   Parar as 3 capturas e guardar.

---

## Parte 2 / Exp. 3 — Configurar um Router em Linux (`tux14`)

1. **Na consola do Switch MikroTik**, mover a porta de `tux14 E2` (`etherD`) para a `bridge11`:
   ```text
   /interface bridge port remove [find interface=etherD]
   /interface bridge port add bridge=bridge11 interface=etherD
   /interface bridge port print brief
   ```
2. **No `tux14`**, configurar `if_e2`, ativar forwarding, desativar *echo ignore broadcast* e abrir `FORWARD` no `iptables`:
   ```bash
   ifconfig if_e2 up
   ifconfig if_e2 172.16.11.253/24
   sysctl net.ipv4.ip_forward=1
   sysctl net.ipv4.icmp_echo_ignore_broadcasts=0
   iptables -P FORWARD ACCEPT
   iptables -F FORWARD
   ifconfig if_e1
   ifconfig if_e2
   ```
3. **Adicionar rotas nos hosts e verificar `route -n` nos 3 PCs:**
   * **No `tux13`:**
     ```bash
     route add -net 172.16.11.0/24 gw 172.16.10.254
     route -n
     ```
   * **No `tux12`:**
     ```bash
     route add -net 172.16.10.0/24 gw 172.16.11.253
     route -n
     ```
   * **No `tux14`:**
     ```bash
     route -n
     ```
4. **Wireshark no `tux13` (`if_e1`):** iniciar captura e executar no **`tux13`**:
   ```bash
   ping -c 4 172.16.10.254
   ping -c 4 172.16.11.253
   ping -c 4 172.16.11.1
   ```
   Parar captura e guardar (`exp3_tux13.pcapng`).
5. **Wireshark duplo no `tux14`:** abrir **2 janelas** do Wireshark — uma em **`if_e1`** e outra em **`if_e2`**.
6. **Nos 3 PCs (`tux12`, `tux13`, `tux14`)**, limpar a cache ARP:
   ```bash
   ip -s -s neigh flush all
   ```
7. **No `tux13`**, fazer ping ao `tux12`:
   ```bash
   ping -c 5 172.16.11.1
   ```
8. **Wireshark no `tux14`:** parar ambas as capturas, filtrar por `arp || icmp` e guardar os dois registos.

---

## Parte 2 / Exp. 4 — Router Comercial ($R_C$) e NAT

1. **Na consola do Switch MikroTik**, mover a porta ligada à `ether2` do $R_C$ (`etherE`) para a `bridge11`:
   ```text
   /interface bridge port remove [find interface=etherE]
   /interface bridge port add bridge=bridge11 interface=etherE
   /interface bridge port print brief
   ```
2. **Na consola do Router $R_C$ (`ROUTER CONS`)**, configurar IPs, rotas e verificar NAT:
   ```text
   /ip address add address=172.16.1.11/24 interface=ether1
   /ip address add address=172.16.11.254/24 interface=ether2
   /ip address print

   /ip route add dst-address=172.16.10.0/24 gateway=172.16.11.253
   /ip route add dst-address=0.0.0.0/0 gateway=172.16.1.254
   /ip route print

   /ip firewall nat print
   ```
   *(Se não existir regra de NAT, criar: `/ip firewall nat add chain=srcnat action=masquerade out-interface=ether1`.)*
3. **Adicionar rotas para `172.16.1.0/24` nos 3 PCs:**
   * **No `tux13`:**
     ```bash
     route add -net 172.16.1.0/24 gw 172.16.10.254
     ```
   * **No `tux14`:**
     ```bash
     route add -net 172.16.1.0/24 gw 172.16.11.254
     ```
   * **No `tux12`:**
     ```bash
     route add -net 172.16.1.0/24 gw 172.16.11.254
     ```
4. **Teste de conectividade (`tux13` + Wireshark em `if_e1`):**
   ```bash
   ping -c 3 172.16.10.254
   ping -c 3 172.16.11.253
   ping -c 3 172.16.11.1
   ping -c 3 172.16.11.254
   ping -c 3 172.16.1.11
   ```
5. **Teste de ICMP Redirect (no `tux12` + Wireshark em `if_e1`):**
   * **Sem redirect (via $R_C$):**
     ```bash
     sysctl net.ipv4.conf.all.accept_redirects=0
     sysctl net.ipv4.conf.if_e1.accept_redirects=0
     route del -net 172.16.10.0/24 gw 172.16.11.253
     route add -net 172.16.10.0/24 gw 172.16.11.254
     ping -c 4 172.16.10.1
     traceroute 172.16.10.1
     ```
   * **Voltar à rota via `tux14` e comparar `traceroute`:**
     ```bash
     route del -net 172.16.10.0/24 gw 172.16.11.254
     route add -net 172.16.10.0/24 gw 172.16.11.253
     traceroute 172.16.10.1
     ```
   * **Com redirect ativo (via $R_C$ — filtrar `icmp` no Wireshark):**
     ```bash
     sysctl net.ipv4.conf.all.accept_redirects=1
     sysctl net.ipv4.conf.if_e1.accept_redirects=1
     route del -net 172.16.10.0/24 gw 172.16.11.253
     route add -net 172.16.10.0/24 gw 172.16.11.254
     ping -c 4 172.16.10.1
     ```
   * **Repor rota correta no `tux12`:**
     ```bash
     route del -net 172.16.10.0/24 gw 172.16.11.254
     route add -net 172.16.10.0/24 gw 172.16.11.253
     ```
6. **Teste de NAT:**
   * **No `tux13`** (NAT ativo — responde):
     ```bash
     ping -c 4 172.16.1.10
     ```
   * **No Router $R_C$** (desativar NAT):
     ```text
     /ip firewall nat disable 0
     ```
   * **No `tux13`** (NAT desativado — falha):
     ```bash
     ping -c 4 172.16.1.10
     ```
   * **No Router $R_C$** (**voltar a ativar NAT**):
     ```text
     /ip firewall nat enable 0
     ```

---

## Parte 2 / Exp. 5 — DNS

1. **Nos 3 PCs (`tux12`, `tux13`, `tux14`)**:
   ```bash
   echo "nameserver 10.227.20.3" > /etc/resolv.conf
   cat /etc/resolv.conf
   ```
2. **Wireshark no `tux13`:** iniciar captura em **`if_mng`** (ou **`any`**).
3. **No `tux13`**, testar resolução de nomes:
   ```bash
   ping -c 4 ftp.netlab.fe.up.pt
   ping -c 4 youtube.com
   ```
4. **Wireshark:** parar captura, aplicar filtro `dns` e guardar (`exp5_dns.pcapng`).

---

## Parte 2 / Exp. 6 — Ligações TCP e Aplicação `download`

1. **No `tux13`**, compilar a aplicação:
   ```bash
   gcc -Wall -o download download.c
   ```
2. **Download simples:** iniciar Wireshark no `tux13` em **`if_e1`**, executar:
   ```bash
   ./download ftp://ftp.netlab.fe.up.pt/pub/<caminho_do_ficheiro>
   ls -lh
   ```
   Parar captura e guardar (`exp6_single.pcapng`).
3. **Dois downloads em simultâneo (concorrência TCP):**
   * Iniciar Wireshark no `tux13` em **`if_e1`**.
   * Arrancar download de um ficheiro grande no **`tux13`**:
     ```bash
     ./download ftp://ftp.netlab.fe.up.pt/pub/<ficheiro_grande>
     ```
   * A meio da transferência, executar o mesmo comando no **`tux12`**.
   * Quando ambos terminarem, parar captura no `tux13` e guardar (`exp6_concurrent.pcapng`).

---

## Folha Rápida de Wireshark

| O que analisar | Filtro / Menu no Wireshark |
| :--- | :--- |
| ARP e Ping (Exp. 1–4) | Filtro: `arp \|\| icmp` |
| Pedidos e respostas DNS (Exp. 5) | Filtro: `dns` |
| Comandos FTP de controlo (Exp. 6) | Filtro: `ftp` -> botão direito -> `Follow -> TCP Stream` |
| Fases TCP (SYN, dados, FIN) | `Statistics -> Flow Graph` (marcar *Limit to display filter*) |
| Evolução do débito / 2 ligações | Selecionar pacote de dados -> `Statistics -> TCP Stream Graphs -> Throughput` (ou `Statistics -> I/O Graphs`) |
| ARQ (Seq/Ack) e Controlo de Congestão | Selecionar pacote de dados -> `Statistics -> TCP Stream Graphs -> Time-Sequence (tcptrace)` e `Window Scaling` |