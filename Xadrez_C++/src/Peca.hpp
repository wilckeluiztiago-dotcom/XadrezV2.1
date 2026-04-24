#pragma once
#include <cstdint>

// Cores dos jogadores
enum class Cor : uint8_t {
    Branco = 0,
    Preto  = 1,
    Nenhuma = 2
};

// Tipos de peças
enum class TipoPeca : uint8_t {
    Nenhuma = 0,
    Peao    = 1,
    Cavalo  = 2,
    Bispo   = 3,
    Torre   = 4,
    Rainha  = 5,
    Rei     = 6
};

// Uma peça: combina tipo + cor
struct Peca {
    TipoPeca tipo = TipoPeca::Nenhuma;
    Cor       cor  = Cor::Nenhuma;

    bool vazia() const { return tipo == TipoPeca::Nenhuma; }
    bool valida() const { return tipo != TipoPeca::Nenhuma; }

    bool operator==(const Peca& outro) const {
        return tipo == outro.tipo && cor == outro.cor;
    }
    bool operator!=(const Peca& outro) const { return !(*this == outro); }
};

// Índice linear (0–63) -> (linha, coluna)
inline int  indiceParaLinha(int idx)   { return idx / 8; }
inline int  indiceParaColuna(int idx)  { return idx % 8; }
inline int  coordParaIndice(int linha, int coluna) { return linha * 8 + coluna; }
inline bool dentroDoTabuleiro(int linha, int coluna) {
    return linha >= 0 && linha < 8 && coluna >= 0 && coluna < 8;
}
