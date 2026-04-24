#pragma once
#include <array>
#include <vector>
#include <string>
#include "Peca.hpp"
#include "Movimento.hpp"

// Estado dos direitos de roque
struct DireitosRoque {
    bool brancoRei  = true;   // roque curto branco
    bool bracoDama  = true;   // roque longo branco
    bool pretoRei   = true;   // roque curto preto
    bool pretoDama  = true;   // roque longo preto
};

// Snapshot para desfazer movimento (undo)
struct EstadoAnterior {
    Peca           pecaCapturada;
    DireitosRoque  roque;
    int            enPassantColuna;  // -1 se inativo
    int            meioMoveSemCaptura;
    int            numeroCasa;       // destino do en passant capture
};

class Tabuleiro {
public:
    Tabuleiro();

    void inicializar();            // posição inicial padrão
    void limpar();

    // Acesso às casas
    Peca& casa(int linha, int coluna)       { return casas[linha * 8 + coluna]; }
    const Peca& casa(int linha, int coluna) const { return casas[linha * 8 + coluna]; }
    Peca& casa(int indice)       { return casas[indice]; }
    const Peca& casa(int indice) const { return casas[indice]; }

    // Movimento
    EstadoAnterior fazerMovimento(const Movimento& mov);
    void           desfazerMovimento(const Movimento& mov, const EstadoAnterior& estado);

    // Consultas
    bool emXeque(Cor cor) const;
    bool casaAtacada(int indice, Cor atacante) const;
    int  encontrarRei(Cor cor) const;

    // Estado
    Cor           turno             = Cor::Branco;
    DireitosRoque roque;
    int           enPassantColuna   = -1;  // coluna válida p/ en passant, -1 = nenhum
    int           meiosMoveSemCaptura = 0;
    int           numeroMovimento   = 1;

    // Histórico em notação algébrica
    std::vector<std::string> historicoNotacao;

    std::string movimentoParaNotacao(const Movimento& mov) const;

private:
    std::array<Peca, 64> casas;

    void colocarPeca(int linha, int coluna, TipoPeca tipo, Cor cor);
};
