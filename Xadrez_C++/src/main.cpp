#include "IA.hpp"
#include "JogoGrafico.hpp"
#include <iostream>
#include <string>

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--ai-smoke") {
        Tabuleiro tabuleiro;
        IA ia({4, 700});
        ResultadoIA resultado = ia.escolherMelhorMovimento(tabuleiro);
        if (!resultado.melhorMovimento.valido()) {
            std::cerr << "IA nao encontrou movimento legal.\n";
            return 1;
        }
        std::cout << "Melhor lance: " << tabuleiro.movimentoParaNotacao(resultado.melhorMovimento)
                  << " | score=" << resultado.avaliacao
                  << " | profundidade=" << resultado.profundidadeAtingida
                  << " | nos=" << resultado.nosVisitados << "\n";
        return 0;
    }

    JogoGrafico jogo;
    return jogo.executar();
}
