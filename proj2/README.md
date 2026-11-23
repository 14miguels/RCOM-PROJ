# RCOM — Lab 2

Aplicação de download por FTP e configuração de rede.

## Estrutura

```text
proj2/
├── ftp/
│   ├── download.c          # aplicação de download (esqueleto inicial)
│   ├── Makefile            # compila download.c com gcc -Wall -Wextra
│   └── examples/
│       └── README.md       # clientTCP.c e getip.c ainda por adicionar (ver abaixo)
├── network/
│   ├── mikrotik/           # scripts MikroTik (futuro)
│   └── gns3/               # configurações GNS3 (futuro)
└── README.md
```

## Compilar e executar

```sh
cd proj2/ftp
make
./download ftp://[<user>:<password>@]<host>/<url-path>
```

Exemplo (por enquanto apenas valida o argumento e mostra o URL recebido):

```sh
./download ftp://ftp.example.org/pub/file.txt
# FTP URL: ftp://ftp.example.org/pub/file.txt
```

Sem argumento (ou com argumentos a mais) mostra a utilização e termina com código 1.
`make clean` remove o executável.

## Estado atual

- `download.c` é só o esqueleto: o cliente FTP (parsing do URL, DNS, ligação TCP, comandos FTP,
  transferência) **ainda não está implementado**.
- `ftp/examples/clientTCP.c` e `ftp/examples/getip.c` (exemplos oficiais dos professores)
  **não existiam no repositório** e por isso não foram inventados; ver `ftp/examples/README.md`.
- `network/` está preparada para os scripts MikroTik e configurações GNS3.
