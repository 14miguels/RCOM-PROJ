# Redes de Computadores
**Lab. 2 - Redes de Computadores**  
*Manuel Ricardo, Filipe B. Teixeira, Eduardo Nuno Almeida*  
*Universidade do Porto*

---

## Estrutura do Trabalho Laboratorial (Duas partes)

- **Parte 1 — Desenvolvimento de uma aplicação de download**
  ```bash
  download ftp://ftp.netlab.fe.up.pt/pub/...
  ```
- **Parte 2 — Configuração e estudo de uma rede de computadores**
  - Topologia envolvendo computadores `tuxY2`, `tuxY3`, `tuxY4`, router comercial $R_C$ (com NAT), switch, router do laboratório $R_{LAB}$, servidor FTP e Internet.

---

## Avaliação

### Organização
- Grupos de 2 estudantes

### Critérios de avaliação
- Participação nas aulas (avaliação contínua)
- Apresentação e demonstração do trabalho
- Teste individual de 15 minutos, realizado na sala de aula, na última aula antes da apresentação
- Relatório final (máximo de 8 páginas A4, letra de 11 pt, entrega via Moodle)

### Demonstração do trabalho
- Reproduzir a topologia de rede descrita na Parte 2 / Exp. 6
- Usar endereços IP diferentes para as bridges (anunciados antes do início da demonstração)

---

# Parte 1 — Desenvolvimento de uma Aplicação de Download

### Requisitos e Especificação
- **Comando:** `download ftp://[<user>:<password>@]<host>/<url-path>`
- A aplicação descarrega um único ficheiro.
- Implementa o protocolo FTP, descrito no **RFC 959**.
- Adota a sintaxe de URL descrita no **RFC 1738**.

### Passos de Desenvolvimento
1. **Experiências com a aplicação Telnet** (Telnet, SMTP, POP, HTTP e FTP), com foco no FTP.
2. **Especificação e conceção:**
   - Caso de uso único: ligar, autenticar no host, entrar em modo passivo (`PASV`), descarregar o ficheiro (`RETR`) para o CWD atual ou reportar insucesso indicando a fase da falha.
   - Programação com sockets: `gethostbyname`, ligação de controlo, modo passivo e ligação de dados.
3. **Implementação em C:**
   - Reutilização dos ficheiros base fornecidos: `clientTCP.c`, `getIP.c`.

### Exemplo de Sessão FTP em Modo Passivo

```text
S: 220-Welcome to the University of Porto's mirror archive (mirrors.up.pt)
S: 220----------------------------------------------------------------
S: 220-All connections and transfers are logged. The max number of connections is 200.
S: 220 
C: USER anonymous
S: 331 Please specify the password.
C: PASS anonymous@
S: 230 Login successful.
C: CWD debian
S: 250 Directory successfully changed.
C: TYPE I
S: 200 Switching to Binary mode.
C: SIZE README
S: 213 1328
C: PASV
S: 227 Entering Passive Mode (193,137,29,15,198,138).
   --> Cálculo da porta: 256 * 198 + 138 = 50826
   --> Cliente liga-se ao IP 193.137.29.15 porta 50826 (ligação de dados)
C: RETR README
S: 150 Opening BINARY mode data connection for README (1328 bytes).
   --> Servidor envia dados e fecha a ligação de dados
S: 226 Transfer complete.
C: QUIT
S: 221 Goodbye.
```

> **Nota:** Em C, CR é `\r` e LF é `\n`. Os comandos terminam com `\r\n` (ex.: `"QUIT\r\n"`).

---

# Parte 2 — Configuração e Estudo de uma Rede

---

### Experiência 1 — Configurar uma rede IP

#### Passos
1. Ligar `E1` de `tuxY3` e `E1` de `tuxY4` ao switch.
2. Configurar a interface `if_e1` do `tuxY3` e do `tuxY4` com `ifconfig`.
3. Anotar os endereços IP e MAC das interfaces de rede.
4. Usar `ping` para verificar a conectividade entre os computadores.
5. Consultar as tabelas de encaminhamento (`route -n`) e ARP (`arp -a`).
6. Eliminar as entradas da tabela ARP em `tuxY3` (`arp -d <ipaddress>`).
7. Iniciar o Wireshark na interface `tuxY3.if_e1` e iniciar captura.
8. No `tuxY3`, executar `ping` para `tuxY4` durante alguns segundos.
9. Parar a captura e guardar o registo (`.pcapng`).

#### Questões
- O que são os pacotes ARP e para que servem?
- Quais são os endereços MAC e IP dos pacotes ARP e porquê?
- Que pacotes são gerados pelo comando ping?
- Quais são os endereços MAC e IP dos pacotes de ping?
- Como determinar se uma trama Ethernet recebida é ARP, IP ou ICMP?
- Como determinar o comprimento de uma trama recebida?
- O que é a interface de loopback e qual é a sua importância?

---

### Experiência 2 — Implementar duas bridges num switch

#### Passos
1. Ligar e configurar a `E1` do `tuxY2` e anotar os seus endereços IP e MAC.
2. Criar duas bridges no switch: `bridgeY0` e `bridgeY1`.
3. Retirar da bridge predefinida (`bridge`) as portas ligadas ao `tuxY3`, `tuxY4` e `tuxY2`, adicionando-as às respetivas bridges `bridgeY0` e `bridgeY1`.
4. Iniciar a captura na interface `tuxY3.if_e1`.
5. No `tuxY3`, executar `ping` para `tuxY4` e depois para `tuxY2`.
6. Parar a captura e guardar o registo.
7. Iniciar novas capturas nas interfaces `tuxY2.if_e1`, `tuxY3.if_e1` e `tuxY4.if_e1`.
8. No `tuxY3`, executar `ping` em broadcast (`ping -b 172.16.Y0.255`) durante alguns segundos.
9. Observar resultados, parar capturas e guardar registos.
10. Repetir os passos anteriores executando broadcast no `tuxY2` (`ping -b 172.16.Y1.255`).

#### Questões
- Como configurar `bridgeY0`?
- Quantos domínios de broadcast existem? Como se pode concluir isso a partir dos registos?

---

### Experiência 3 — Configurar um router em Linux

#### Passos
1. Transformar o `tuxY4` (Linux) num router:
   - Configurar a interface `if_e2` de `tuxY4` e adicioná-la à `bridgeY1` na porta `E2`.
   - Ativar encaminhamento IP: `sysctl net.ipv4.ip_forward=1`
   - Desativar: `sysctl net.ipv4.icmp_echo_ignore_broadcasts=0`
   - Configurar iptables:
     ```bash
     iptables -P FORWARD ACCEPT
     iptables -F FORWARD
     ```
2. Observar endereços MAC e IP nas interfaces `tuxY4.if_e1` e `tuxY4.if_e2`.
3. Reconfigurar `tuxY3` e `tuxY2` para comunicarem entre si (definindo gateways adequadas).
4. Observar as rotas disponíveis nos 3 tux (`route -n`).
5. Iniciar captura no `tuxY3`.
6. A partir do `tuxY3`, fazer `ping` às interfaces: `172.16.Y0.254`, `172.16.Y1.253`, `172.16.Y1.1`.
7. Parar captura e guardar.
8. Iniciar captura no `tuxY4` com 2 instâncias de Wireshark (uma por interface).
9. Limpar tabelas ARP nos 3 computadores.
10. No `tuxY3`, fazer `ping` para `tuxY2` durante alguns segundos.
11. Parar capturas no `tuxY4` e guardar registos.

#### Questões
- Que rotas existem nos tux? Qual é o seu significado?
- Que informação contém uma entrada da tabela de encaminhamento?
- Que mensagens ARP e respetivos endereços MAC se observam e porquê?
- Que pacotes ICMP se observam e porquê?
- Quais são os endereços IP e MAC associados aos pacotes ICMP e porquê?

---

### Experiência 4 — Configurar um router comercial e implementar NAT

#### Passos
1. Ligar `ether1` de $R_C$ à rede do laboratório em `PY.12` (com NAT ativo por omissão) e `ether2` a uma porta da `bridgeY1`. Configurar IPs via consola série.
2. Verificar e adicionar rotas:
   - No `tuxY3`: rotas para `172.16.Y1.0/24` e `172.16.1.0/24`.
   - No `tuxY4`: rota para `172.16.1.0/24`.
   - No `tuxY2`: rotas para `172.16.Y0.0/24` e `172.16.1.0/24`.
   - No $R_C$: rota para `172.16.Y0.0/24`.
3. Testar alcance de todas as interfaces a partir de `tuxY3` usando `ping` e Wireshark.
4. No `tuxY2`:
   - Desativar ICMP redirects temporariamente:
     ```bash
     sysctl net.ipv4.conf.if_e1.accept_redirects=0
     sysctl net.ipv4.conf.all.accept_redirects=0
     ```
   - Alterar rota para usar $R_C$ como gateway para `172.16.Y0.0/24` em vez de `tuxY4`.
   - Executar `ping` para `tuxY3` e analisar percurso (ICMP ECHO/REPLY e MACs).
   - Executar `traceroute tuxY3`.
   - Reverter gateway para `tuxY4` e retestar com `traceroute`.
   - Ativar aceitação de ICMP redirect sem rota direta via `tuxY4` e analisar comportamento.
5. No `tuxY3`, ping para o servidor FTP (`172.16.1.10`).
6. Desativar NAT no router $R_C$.
7. No `tuxY3`, repetir o ping para `172.16.1.10` e analisar a conectividade.

#### Questões
- Como configurar uma rota estática num router comercial?
- Que percursos seguem os pacotes nas experiências realizadas, com e sem ICMP redirect ativo, e porquê?
- Como configurar NAT num router comercial?
- O que faz o NAT?
- O que acontece quando o `tuxY3` executa ping para o servidor FTP com NAT desativado? Porquê?

---

### Experiência 5 — DNS

#### Passos
1. Configurar DNS no `tuxY3`, `tuxY4` e `tuxY2` apontando para `services.netlab.fe.up.pt` (`10.227.20.3`).
2. Testar resolução com `ping <hostname>` ou navegador.
3. Fazer ping a um novo nome na Internet observando os pacotes DNS capturados via Wireshark.

#### Questões
- Como configurar o serviço DNS num computador?
- Que pacotes são trocados pelo DNS e que informação transportam?

---

### Experiência 6 — Ligações TCP

#### Passos
1. Compilar a aplicação `download` no `tuxY3`.
2. Iniciar captura Wireshark no `tuxY3` e executar o download de um ficheiro do FTP do laboratório.
3. Validar a integridade do ficheiro e guardar os registos.
4. No Wireshark, analisar detalhadamente:
   - Ligações TCP de controlo e dados (fases de estabelecimento com handshake de 3 vias, transferência e terminação).
   - Conteúdo da ligação de controlo FTP.
   - Mecanismo de ARQ (Sequence Numbers, ACKs e retransmissões).
   - Mecanismo de controlo de congestão (usar o menu *Statistics* do Wireshark).
5. Repetir o download em `tuxY3` e, a meio, iniciar outro download no `tuxY2` para observar a partilha de débito e concorrência no canal TCP.

#### Questões
- Quantas ligações TCP são abertas pela aplicação FTP?
- Em que ligação é transportada a informação de controlo FTP?
- Quais são as fases de uma ligação TCP?
- Como funciona o mecanismo ARQ do TCP? Quais são os campos TCP relevantes? Que informação relevante se observa nos registos?
- Como funciona o controlo de congestão do TCP? Quais são os campos relevantes? Como evoluiu o débito da ligação de dados? Essa evolução está de acordo com o mecanismo de controlo de congestão do TCP?
- O débito de uma ligação de dados TCP é afetado pelo aparecimento de uma segunda ligação TCP? De que forma?

---

## Comandos Úteis de Referência

### Linux
```bash
# Rede e interfaces
systemctl restart networking
ifconfig eth0 up
ifconfig eth0 172.16.Y0.1/24

# Rotas
route -n
route add -net 172.16.Y1.0/24 gw 172.16.Y0.254
route add default gw 172.16.1.1

# Encaminhamento e Redirects
sysctl net.ipv4.ip_forward=1
sysctl net.ipv4.icmp_echo_ignore_broadcasts=0
sysctl net.ipv4.conf.if_e1.accept_redirects=0

# NAT e Firewall
iptables -t nat -A POSTROUTING -o eth1 -j MASQUERADE
iptables -A FORWARD -i eth1 -m state --state NEW,INVALID -j DROP
iptables -L -n -v
iptables -t nat -L -n -v

# DNS (/etc/resolv.conf)
nameserver 10.227.20.3
```

### MikroTik RouterOS
```routeros
# Repor definições de fábrica
/system reset-configuration

# Switch / Bridges
/interface bridge add name=bridgeY0
/interface bridge remove bridgeY0
/interface bridge port add bridge=bridgeY0 interface=ether1
/interface bridge port remove [find interface=ether1]
/interface bridge port print brief

# Router / IP e Rotas
/ip address add address=172.16.1.Y9/24 interface=ether1
/ip address print
/ip route add dst-address=0.0.0.0/0 gateway=172.16.1.254
/ip route add dst-address=172.16.Y0.0/24 gateway=172.16.Y1.253
/ip route print

# Router / NAT
/ip firewall nat disable 0
/ip firewall nat add chain=srcnat action=masquerade out-interface=ether1
```
