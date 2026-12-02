# Guia de Implementação: Aplicação de Download FTP (Parte 1)

Este documento descreve de forma estruturada e abstrata todos os passos para o desenvolvimento do cliente de download FTP em C, conforme as especificações dos RFC 959 e RFC 1738 para o Laboratório 2 de Redes de Computadores.

---

## 1. Princípios do Protocolo FTP

O FTP é um protocolo cliente-servidor baseado em **duas ligações TCP independentes**:

1. **Ligação de Controlo (porta 21 por omissão):**
   - Usada para autenticação e troca de comandos/respostas.
   - O cliente envia comandos textuais ASCII terminados obrigatoriamente por `\r\n` (CRLF).
   - O servidor responde com códigos de estado numéricos de 3 dígitos (ex.: `220`, `331`, `230`, `227`, `150`, `226`).
   - Mantém-se aberta durante toda a sessão.

2. **Ligação de Dados (porta dinâmica efémera):**
   - No **Modo Passivo (`PASV`)**, o servidor abre uma porta e informa o cliente sobre o IP e porta para conexão.
   - O cliente conecta-se a essa porta especificamente para transferir o fluxo de bytes do ficheiro pedido (`RETR`).
   - O servidor fecha esta conexão automaticamente assim que termina a transferência do ficheiro.

---

## 2. Diagrama de Fluxo / Arquitetura

```
[URL: ftp://user:pass@host/path/file]
        │
        ▼ (Passo 1: Parsing do URL)
[User, Pass, Host, Path, Filename]
        │
        ▼ (Passo 2: DNS - gethostbyname)
[Endereço IP do Servidor]
        │
        ▼ (Passo 3: Socket TCP na porta 21)
[Ligação de Controlo Estabelecida (Ler código 220)]
        │
        ▼ (Passo 4: Autenticação USER / PASS)
[Sessão Autenticada (Códigos 331 e 230)]
        │
        ▼ (Passo 5: Modo Passivo - PASV)
[IP e Porta da Ligação de Dados obtidos (Código 227)]
        │
        ▼ (Passo 6: Conexão de Dados + Pedido RETR)
[Receção em stream do ficheiro -> Gravação em disco local (Códigos 150 e 226)]
        │
        ▼ (Passo 7: Terminação limpa - QUIT)
[Fecho de sockets e sucesso (Código 221)]
```

---

## 3. Passo a Passo de Implementação

### Passo 1 — Parsing do URL (RFC 1738)
- **Sintaxe suportada:**
  ```text
  ftp://[<user>:<password>@]<host>/<url-path>
  ```
- **Campos a extrair:**
  - `user`: Se omitido, valor por omissão `"anonymous"`.
  - `password`: Se omitido, valor por omissão `"anonymous@"`.
  - `host`: Nome do domínio ou IP (ex.: `ftp.netlab.fe.up.pt`).
  - `url-path`: Caminho remoto do ficheiro (ex.: `pub/files/test.txt`).
  - `filename`: Apenas o nome final do ficheiro (ex.: `test.txt`), usado para guardar o ficheiro localmente no diretório de trabalho atual (CWD).

---

### Passo 2 — Resolução de Nomes (DNS)
- O URL fornece um hostname em texto, mas a ligação TCP necessita de um endereço IP de 32 bits.
- Utilizar a função `gethostbyname(host)` (presente em `<netdb.h>`).
- Extrair o primeiro IP da lista (`h_addr_list[0]`) e converter com `inet_ntoa()`.

---

### Passo 3 — Estabelecimento da Ligação de Controlo
1. Criar o socket TCP para controlo:
   ```c
   int control_fd = socket(AF_INET, SOCK_STREAM, 0);
   ```
2. Inicializar a estrutura `struct sockaddr_in` com a porta 21 (`htons(21)`) e o IP do servidor.
3. Chamar `connect(control_fd, ...)`.
4. **Ler a mensagem de boas-vindas do servidor (código 220):**
   - *Atenção às respostas multilinhas:* As linhas que continuam têm a forma `220-<texto>` e a última linha tem a forma `220 <texto>` (código de 3 dígitos seguido de espaço). A leitura da resposta só está completa quando se atinge a linha final terminada por `\r\n`.

---

### Passo 4 — Autenticação do Utilizador
1. Enviar comando:
   ```text
   USER <user>\r\n
   ```
   - Ler resposta (geralmente código `331` solicitando password, ou `230` caso não seja necessária).
2. Enviar comando:
   ```text
   PASS <password>\r\n
   ```
   - Ler resposta (espera-se código `230 Login successful`).
   - Se receber código `530`, falha na autenticação.

---

### Passo 5 — Modo Binário e Modo Passivo (PASV)
1. *(Recomendado)* Forçar o tipo binário/imagem:
   - Enviar: `TYPE I\r\n` (esperar resposta `200`).
2. Entrar em modo passivo:
   - Enviar comando: `PASV\r\n`
   - O servidor responde com o código `227`:
     ```text
     227 Entering Passive Mode (h1,h2,h3,h4,p1,p2).
     ```
3. **Cálculo da porta e IP de dados:**
   - Extrair os números inteiros dentro dos parênteses: $h_1, h_2, h_3, h_4, p_1, p_2$.
   - O endereço IP para dados é: `$h_1.$h_2.$h_3.$h_4$`.
   - A porta TCP de dados calcula-se por:
     $$\text{porta} = p_1 \times 256 + p_2$$

---

### Passo 6 — Ligação de Dados e Transferência do Ficheiro
1. **Abrir a Ligação de Dados:**
   - Criar um novo socket TCP:
     ```c
     int data_fd = socket(AF_INET, SOCK_STREAM, 0);
     ```
   - Ligar (`connect()`) ao IP e porta calculados a partir do `PASV`.
2. **Solicitar o Ficheiro:**
   - Na **ligação de controlo**, enviar:
     ```text
     RETR <url-path>\r\n
     ```
   - Ler resposta preliminar na ligação de controlo (espera-se código `150 Opening BINARY mode data connection...`).
3. **Download e Gravação em Disco:**
   - Abrir o ficheiro local para escrita binária (`fopen(filename, "wb")`).
   - Ciclo de leitura no `data_fd` usando `recv()` ou `read()` até devolver `0` (indicação de fim de ficheiro / encerramento da conexão pelo servidor).
   - Escrever os bytes recebidos no ficheiro local (`fwrite()`).
   - Fechar o descritor local (`fclose()`) e fechar o socket de dados (`close(data_fd)`).
4. **Confirmação de Fim de Transferência:**
   - Na **ligação de controlo**, ler a resposta final (espera-se código `226 Transfer complete`).

---

### Passo 7 — Terminação Limpa
1. Na **ligação de controlo**, enviar:
   ```text
   QUIT\r\n
   ```
2. Ler a resposta do servidor (código `221 Goodbye`).
3. Fechar o socket de controlo (`close(control_fd)`).
4. Informar o utilizador do sucesso do download.

---

## 4. Estrutura Modular Sugerida para o Código em C

Para facilitar manutenção, testes e inclusão no relatório técnico:

| Módulo / Função | Responsabilidade |
| :--- | :--- |
| `int parse_url(...)` | Decompõe o URL nos componentes `user`, `password`, `host`, `path`, `filename`. Trata valores por omissão. |
| `int get_ip_from_host(...)` | Executa a resolução DNS (`gethostbyname`) e devolve string com o IP. |
| `int connect_socket(const char *ip, int port)` | Cria o socket e estabelece conexão TCP com o endereço/porta fornecidos. |
| `int ftp_read_response(int sockfd, char *buffer)` | Lê linhas do socket até detetar a linha de resposta final (`código` seguido de espaço) e devolve o código numérico. |
| `int ftp_send_cmd(int sockfd, const char *fmt, ...)` | Formata a string de comando, garante terminação `\r\n` e envia via `write()` ou `send()`. |
| `int parse_pasv_response(...)` | Extrai os 6 inteiros da resposta `227` e calcula a porta e o IP de dados. |
| `int main(int argc, char **argv)` | Orquestra a sequência completa, verificando erros em cada etapa e reportando a fase em que ocorreu qualquer falha. |
