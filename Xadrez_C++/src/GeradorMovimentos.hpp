#pragma once
#include <vector>
#include "Tabuleiro.hpp"
#include "Movimento.hpp"

// Gera todos os movimentos pseudo-legais e filtra os ilegais (que deixam o rei em xeque)
class GeradorMovimentos {
public:
    // Retorna movimentos legais para o jogador do turno atual
    static std::vector<Movimento> gerarMovimentosLegais(Tabuleiro& tab);

    // Verifica se há pelo menos um movimento legal (para detectar xeque-mate / afogamento)
    static bool temMovimentoLegal(Tabuleiro& tab);

private:
    static void gerarPeao(const Tabuleiro& tab, int indice, std::vector<Movimento>& lista);
    static void gerarCavalo(const Tabuleiro& tab, int indice, std::vector<Movimento>& lista);
    static void gerarDeslizante(const Tabuleiro& tab, int indice,
                                 const int dirs[][2], int numDirs,
                                 std::vector<Movimento>& lista);
    static void gerarRei(const Tabuleiro& tab, int indice, std::vector<Movimento>& lista);
    static void gerarRoque(const Tabuleiro& tab, Cor cor, std::vector<Movimento>& lista);

    static bool movimentoLegal(Tabuleiro& tab, const Movimento& mov);
};
