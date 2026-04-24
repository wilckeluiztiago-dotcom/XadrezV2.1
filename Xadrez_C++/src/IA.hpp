#pragma once

#include <array>
#include <chrono>
#include <cstdint>
#include <unordered_map>
#include "GeradorMovimentos.hpp"

struct ResultadoIA {
    Movimento melhorMovimento;
    int avaliacao = 0;
    int profundidadeAtingida = 0;
    int nosVisitados = 0;
    int tempoMs = 0;
};

class IA {
public:
    struct Config {
        int profundidadeMaxima = 7;
        int tempoMaximoMs = 5000;
    };

    IA();
    explicit IA(Config config);

    ResultadoIA escolherMelhorMovimento(Tabuleiro tab);

private:
    enum class TipoLimite : uint8_t {
        Exato,
        Inferior,
        Superior
    };

    struct EntradaTT {
        uint64_t hash = 0;
        Movimento melhorMovimento;
        int profundidade = -1;
        int score = 0;
        TipoLimite limite = TipoLimite::Exato;
    };

    static constexpr int INFINITO = 1'000'000;
    static constexpr int SCORE_MATE = 100'000;

    Config config_;
    std::unordered_map<uint64_t, EntradaTT> tabelaTransposicao_;
    std::array<std::array<Movimento, 2>, 64> killers_{};
    std::array<std::array<std::array<int, 64>, 64>, 2> historico_{};
    std::chrono::steady_clock::time_point inicioBusca_{};
    bool tempoEsgotado_ = false;
    int nosVisitados_ = 0;

    int negamax(Tabuleiro& tab, int profundidade, int alpha, int beta, int ply);
    int quiescencia(Tabuleiro& tab, int alpha, int beta, int ply);
    int avaliar(const Tabuleiro& tab) const;

    uint64_t calcularHash(const Tabuleiro& tab) const;
    bool precisaEncerrarBusca();
    void ordenarMovimentos(Tabuleiro& tab, std::vector<Movimento>& movimentos,
                           const Movimento& melhorTT, int ply);
    int pontuarMovimento(Tabuleiro& tab, const Movimento& mov,
                         const Movimento& melhorTT, int ply) const;
    bool ehCaptura(const Tabuleiro& tab, const Movimento& mov) const;

    int avaliarMaterialPosicional(const Tabuleiro& tab, Cor cor) const;
    int avaliarMobilidade(const Tabuleiro& tab, Cor cor) const;
    int avaliarEstruturaPeoes(const Tabuleiro& tab, Cor cor) const;
    int avaliarTorres(const Tabuleiro& tab, Cor cor) const;
    int avaliarSegurancaRei(const Tabuleiro& tab, Cor cor) const;
    int avaliarCentroEspaco(const Tabuleiro& tab, Cor cor) const;
    int avaliarAmeacas(const Tabuleiro& tab, Cor cor) const;
    int fasePartida(const Tabuleiro& tab) const;
    bool temMaterialParaLanceNulo(const Tabuleiro& tab) const;

    static int valorPeca(TipoPeca tipo);
    static int espelharIndice(int indice);
    static int scoreParaTT(int score, int ply);
    static int scoreDaTT(int score, int ply);
};
