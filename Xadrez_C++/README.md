# Xadrez C++

Jogo de xadrez grafico em C++ com interface em SDL2 e motor proprio de IA para o lado preto.

## Autor

Luiz Tiago Wilcke

Luiz Tiago Wilcke e o unico autor de todo o projeto.

## Sobre o jogo

Este projeto implementa um jogo de xadrez com:

- tabuleiro grafico em tempo real
- selecao de pecas com mouse
- validacao de movimentos legais
- historico de lances
- avaliacao da posicao pela IA
- IA aplicada as pecas pretas
- reinicio rapido de partida

O jogador humano controla as pecas brancas, enquanto as pecas pretas sao controladas pela IA do jogo.

## Recursos principais

- Interface grafica feita com SDL2
- Renderizacao de textos com FreeType
- Motor de xadrez com geracao de movimentos legais
- Busca com negamax, quiescencia, tabela de transposicao e heuristicas de ordenacao
- Avaliacao posicional para material, mobilidade, estrutura de peoes, seguranca do rei, centro e ameacas

## Requisitos

Para compilar o projeto, tenha instalado:

- `g++`
- `make`
- `pkg-config`
- `libsdl2-dev`
- `libfreetype6-dev`

Em sistemas baseados em Debian ou Ubuntu, por exemplo:

```bash
sudo apt install g++ make pkg-config libsdl2-dev libfreetype6-dev
```

## Compilacao

Na raiz do projeto, execute:

```bash
make
```

O executavel gerado sera:

```bash
./xadrez_grafico
```

## Como jogar

1. Execute o jogo.
2. Clique em uma peca branca sua.
3. Clique em uma casa destacada para realizar o movimento.
4. A IA respondera automaticamente com as pecas pretas.

## Controles

- Mouse esquerdo: selecionar e mover pecas
- `R`: iniciar uma nova partida

## Teste rapido da IA

Existe um modo simples de teste pelo terminal:

```bash
./xadrez_grafico --ai-smoke
```

Esse comando faz a IA calcular um lance legal e imprime o resultado no terminal.

## Estrutura do projeto

- [src/main.cpp](src/main.cpp) - ponto de entrada do programa
- [src/JogoGrafico.cpp](src/JogoGrafico.cpp) - interface grafica e fluxo da partida
- [src/IA.cpp](src/IA.cpp) - motor da IA
- [src/GeradorMovimentos.cpp](src/GeradorMovimentos.cpp) - geracao de movimentos
- [src/Tabuleiro.cpp](src/Tabuleiro.cpp) - regras, estado do tabuleiro e aplicacao de movimentos
- [Makefile](Makefile) - processo de compilacao

## Objetivo

O objetivo deste projeto e oferecer uma implementacao propria de xadrez em C++, com interface grafica, regras completas de movimentacao e uma IA competitiva para desafiar o jogador.
