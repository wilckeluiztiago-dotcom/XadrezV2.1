#pragma once
#include <cstdint>
#include "Peca.hpp"

// Tipos de movimento especial
enum class TipoMovimento : uint8_t {
    Normal      = 0,
    RoqueRei    = 1,   // roque curto
    RoqueDama   = 2,   // roque longo
    EnPassant   = 3,
    Promocao    = 4
};

// Representa um único movimento
struct Movimento {
    uint8_t       origem   = 0;
    uint8_t       destino  = 0;
    TipoPeca      promocao = TipoPeca::Nenhuma;  // peça de promoção (se houver)
    TipoMovimento tipo     = TipoMovimento::Normal;

    Movimento() = default;
    Movimento(int orig, int dest,
              TipoMovimento t = TipoMovimento::Normal,
              TipoPeca prom   = TipoPeca::Nenhuma)
        : origem(static_cast<uint8_t>(orig))
        , destino(static_cast<uint8_t>(dest))
        , promocao(prom)
        , tipo(t) {}

    bool operator==(const Movimento& outro) const {
        return origem  == outro.origem  &&
               destino == outro.destino &&
               promocao == outro.promocao;
    }
    bool valido() const { return origem != destino; }
};
