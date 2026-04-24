# Simulador de Memória Virtual

Trabalho 2 de Análise e Aplicação de Sistemas Operacionais. Simulador de memória paginada com MMU, tabela de páginas e algoritmo FIFO para substituição. Usa threads POSIX pra representar os dois processos leves acessando memória.

## Como rodar

Compilar:

```
gcc main.c -o simulador
```

Executar:

```
./simulador
```

## Especificações

- Memória principal: 64 KB, dividida em 8 frames de 8 KB
- Memória virtual: 1 MB por processo, dividida em 128 páginas de 8 KB
- 2 processos leves (threads), com 40 KB e 80 KB
- Cada thread faz 20 acessos (instruções) a endereços virtuais aleatórios
- Algoritmo de substituição: FIFO (Fila)

## Visão geral

O programa simula uma MMU fazendo tradução de endereços virtuais pra endereços físicos. Cada thread representa um processo e fica num laço gerando endereços virtuais aleatórios. Pra cada endereço, a MMU consulta a tabela de páginas: se a página estiver carregada num frame, traduz direto (HIT). Se não estiver, é falta de página (FAULT) e precisa carregar a página em algum frame. Se tiver frame livre usa ele; se não, o FIFO escolhe o frame mais antigo como vítima, expulsa quem estava lá e coloca a nova página no lugar.

## Métodos

### le_conteudo_disco(pid, va)

Simula a leitura de um byte do disco. Como não tem disco real, usa uma fórmula `(pid * 100 + va) & 0xFF` pra gerar um byte entre 0 e 255. Sempre que for chamada com os mesmos parâmetros, devolve o mesmo byte, como se o disco não mudasse.

### carrega_pagina(pid, pagina, frame)

Copia uma página inteira (8192 bytes) do "disco" pra dentro de um frame da memória principal. Usa um laço que chama le_conteudo_disco pra cada byte da página, do início até o fim.

### fifo_escolhe_frame()

Retira e retorna o frame que está há mais tempo na memória (o que entrou primeiro na fila FIFO). Usado quando a memória está cheia e precisa escolher uma vítima pra substituir.

### fifo_adiciona(frame)

Adiciona um frame no final da fila FIFO. Chamado toda vez que uma página é carregada num frame, pra registrar a ordem de chegada.

### procura_frame_livre()

Varre os 8 frames procurando um livre (marcado com -1). Retorna o índice do primeiro livre ou -1 se não tiver nenhum. Usado pela MMU antes de decidir se precisa chamar o FIFO.

### mmu_traduz(pid, va)

Função principal da MMU. Recebe um processo e um endereço virtual e faz todo o fluxo de tradução:

1. Divide o endereço em número da página e offset
2. Consulta a tabela de páginas
3. Se a página está carregada, calcula o endereço físico e mostra o byte (HIT)
4. Se não está, procura frame livre ou chama o FIFO pra escolher vítima, carrega a página, atualiza a tabela e mostra o byte (FAULT)

### processo(arg)

É a função que cada thread executa. Pega o pid da thread, cria uma seed única e entra num laço de 20 iterações. Em cada iteração, sorteia um endereço virtual dentro do tamanho do processo, chama a MMU e sleep de 10 ms

### mostra_estado_final()

No fim da execução, imprime qual processo e qual página estão em cada um dos 8 frames.

### main()

Inicializa a tabela de páginas com -1 (nenhuma página carregada), inicializa os frames como livres, imprime o cabeçalho com as configurações, cria as duas threads, espera elas terminarem e chama mostra_estado_final.
