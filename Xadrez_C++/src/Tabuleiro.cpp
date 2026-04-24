#include "Tabuleiro.hpp"
#include <cmath>
#include <stdexcept>
#include <sstream>

Tabuleiro::Tabuleiro() {
    inicializar();
}

void Tabuleiro::limpar() {
    for (auto& p : casas) p = Peca{};
    turno = Cor::Branco;
    roque = DireitosRoque{};
    enPassantColuna = -1;
    meiosMoveSemCaptura = 0;
    numeroMovimento = 1;
    historicoNotacao.clear();
}

void Tabuleiro::colocarPeca(int linha, int coluna, TipoPeca tipo, Cor cor) {
    casas[coordParaIndice(linha, coluna)] = {tipo, cor};
}

void Tabuleiro::inicializar() {
    limpar();
    // Torres
    colocarPeca(0, 0, TipoPeca::Torre,  Cor::Preto);
    colocarPeca(0, 7, TipoPeca::Torre,  Cor::Preto);
    colocarPeca(7, 0, TipoPeca::Torre,  Cor::Branco);
    colocarPeca(7, 7, TipoPeca::Torre,  Cor::Branco);
    // Cavalos
    colocarPeca(0, 1, TipoPeca::Cavalo, Cor::Preto);
    colocarPeca(0, 6, TipoPeca::Cavalo, Cor::Preto);
    colocarPeca(7, 1, TipoPeca::Cavalo, Cor::Branco);
    colocarPeca(7, 6, TipoPeca::Cavalo, Cor::Branco);
    // Bispos
    colocarPeca(0, 2, TipoPeca::Bispo,  Cor::Preto);
    colocarPeca(0, 5, TipoPeca::Bispo,  Cor::Preto);
    colocarPeca(7, 2, TipoPeca::Bispo,  Cor::Branco);
    colocarPeca(7, 5, TipoPeca::Bispo,  Cor::Branco);
    // Rainhas
    colocarPeca(0, 3, TipoPeca::Rainha, Cor::Preto);
    colocarPeca(7, 3, TipoPeca::Rainha, Cor::Branco);
    // Reis
    colocarPeca(0, 4, TipoPeca::Rei,    Cor::Preto);
    colocarPeca(7, 4, TipoPeca::Rei,    Cor::Branco);
    // Peões
    for (int col = 0; col < 8; ++col) {
        colocarPeca(1, col, TipoPeca::Peao, Cor::Preto);
        colocarPeca(6, col, TipoPeca::Peao, Cor::Branco);
    }
}

EstadoAnterior Tabuleiro::fazerMovimento(const Movimento& mov) {
    EstadoAnterior estado;
    estado.roque               = roque;
    estado.enPassantColuna     = enPassantColuna;
    estado.meioMoveSemCaptura  = meiosMoveSemCaptura;
    estado.numeroCasa          = -1;

    Peca& pecaOrigem  = casas[mov.origem];
    Peca& pecaDestino = casas[mov.destino];

    estado.pecaCapturada = pecaDestino;

    int linhaOrig = indiceParaLinha(mov.origem);
    int colOrig   = indiceParaColuna(mov.origem);
    int linhaDestino = indiceParaLinha(mov.destino);
    int colDestino   = indiceParaColuna(mov.destino);

    // Atualizar relógio de 50 movimentos
    if (pecaOrigem.tipo == TipoPeca::Peao || !pecaDestino.vazia())
        meiosMoveSemCaptura = 0;
    else
        ++meiosMoveSemCaptura;

    // En passant novo
    enPassantColuna = -1;
    if (pecaOrigem.tipo == TipoPeca::Peao && std::abs(linhaDestino - linhaOrig) == 2)
        enPassantColuna = colOrig;

    // En passant captura
    if (mov.tipo == TipoMovimento::EnPassant) {
        int linhaCaptura = (pecaOrigem.cor == Cor::Branco) ? linhaDestino + 1 : linhaDestino - 1;
        int idxCaptura   = coordParaIndice(linhaCaptura, colDestino);
        estado.pecaCapturada = casas[idxCaptura];
        estado.numeroCasa    = idxCaptura;
        casas[idxCaptura]    = Peca{};
    }

    // Roque
    if (mov.tipo == TipoMovimento::RoqueRei) {
        int linhaR = linhaOrig;
        casas[coordParaIndice(linhaR, 5)] = casas[coordParaIndice(linhaR, 7)];
        casas[coordParaIndice(linhaR, 7)] = Peca{};
    } else if (mov.tipo == TipoMovimento::RoqueDama) {
        int linhaR = linhaOrig;
        casas[coordParaIndice(linhaR, 3)] = casas[coordParaIndice(linhaR, 0)];
        casas[coordParaIndice(linhaR, 0)] = Peca{};
    }

    // Promoção
    if (mov.tipo == TipoMovimento::Promocao && mov.promocao != TipoPeca::Nenhuma)
        pecaOrigem.tipo = mov.promocao;

    // Mover peça
    pecaDestino = pecaOrigem;
    pecaOrigem  = Peca{};

    // Atualizar direitos de roque
    if (pecaDestino.tipo == TipoPeca::Rei) {
        if (pecaDestino.cor == Cor::Branco) { roque.brancoRei = false; roque.bracoDama = false; }
        else                               { roque.pretoRei  = false; roque.pretoDama = false; }
    }
    if (mov.origem == 56 || mov.destino == 56) roque.bracoDama = false; // a1
    if (mov.origem == 63 || mov.destino == 63) roque.brancoRei = false; // h1
    if (mov.origem ==  0 || mov.destino ==  0) roque.pretoDama = false; // a8
    if (mov.origem ==  7 || mov.destino ==  7) roque.pretoRei  = false; // h8

    // Trocar turno
    turno = (turno == Cor::Branco) ? Cor::Preto : Cor::Branco;
    if (turno == Cor::Branco) ++numeroMovimento;

    return estado;
}

void Tabuleiro::desfazerMovimento(const Movimento& mov, const EstadoAnterior& estado) {
    turno = (turno == Cor::Branco) ? Cor::Preto : Cor::Branco;
    if (turno == Cor::Preto) --numeroMovimento;

    Peca& pecaOrigem  = casas[mov.origem];
    Peca& pecaDestino = casas[mov.destino];

    pecaOrigem = pecaDestino;

    // Reverter promoção
    if (mov.tipo == TipoMovimento::Promocao)
        pecaOrigem.tipo = TipoPeca::Peao;

    if (mov.tipo == TipoMovimento::EnPassant && estado.numeroCasa >= 0) {
        pecaDestino = Peca{};
        casas[estado.numeroCasa] = estado.pecaCapturada;
    } else {
        pecaDestino = estado.pecaCapturada;
    }

    // Reverter roque
    if (mov.tipo == TipoMovimento::RoqueRei) {
        int linhaR = indiceParaLinha(mov.origem);
        casas[coordParaIndice(linhaR, 7)] = casas[coordParaIndice(linhaR, 5)];
        casas[coordParaIndice(linhaR, 5)] = Peca{};
    } else if (mov.tipo == TipoMovimento::RoqueDama) {
        int linhaR = indiceParaLinha(mov.origem);
        casas[coordParaIndice(linhaR, 0)] = casas[coordParaIndice(linhaR, 3)];
        casas[coordParaIndice(linhaR, 3)] = Peca{};
    }

    roque               = estado.roque;
    enPassantColuna     = estado.enPassantColuna;
    meiosMoveSemCaptura = estado.meioMoveSemCaptura;
}

int Tabuleiro::encontrarRei(Cor cor) const {
    for (int i = 0; i < 64; ++i)
        if (casas[i].tipo == TipoPeca::Rei && casas[i].cor == cor)
            return i;
    return -1;
}

bool Tabuleiro::casaAtacada(int indice, Cor atacante) const {
    int linhaAlvo = indiceParaLinha(indice);
    int colAlvo   = indiceParaColuna(indice);

    // Ataques de cavalos
    static const int dxCavalo[] = {-2,-2,-1,-1, 1, 1, 2, 2};
    static const int dyCavalo[] = {-1, 1,-2, 2,-2, 2,-1, 1};
    for (int k = 0; k < 8; ++k) {
        int l = linhaAlvo + dxCavalo[k];
        int c = colAlvo   + dyCavalo[k];
        if (dentroDoTabuleiro(l, c)) {
            const Peca& p = casas[coordParaIndice(l, c)];
            if (p.tipo == TipoPeca::Cavalo && p.cor == atacante) return true;
        }
    }

    // Ataques de rei
    for (int dl = -1; dl <= 1; ++dl)
        for (int dc = -1; dc <= 1; ++dc) {
            if (dl == 0 && dc == 0) continue;
            int l = linhaAlvo + dl, c = colAlvo + dc;
            if (dentroDoTabuleiro(l, c)) {
                const Peca& p = casas[coordParaIndice(l, c)];
                if (p.tipo == TipoPeca::Rei && p.cor == atacante) return true;
            }
        }

    // Ataques em linha reta (torre e rainha)
    static const int dirsRetas[][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (auto& d : dirsRetas) {
        int l = linhaAlvo + d[0], c = colAlvo + d[1];
        while (dentroDoTabuleiro(l, c)) {
            const Peca& p = casas[coordParaIndice(l, c)];
            if (!p.vazia()) {
                if (p.cor == atacante && (p.tipo == TipoPeca::Torre || p.tipo == TipoPeca::Rainha))
                    return true;
                break;
            }
            l += d[0]; c += d[1];
        }
    }

    // Ataques diagonais (bispo e rainha)
    static const int dirsDiag[][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    for (auto& d : dirsDiag) {
        int l = linhaAlvo + d[0], c = colAlvo + d[1];
        while (dentroDoTabuleiro(l, c)) {
            const Peca& p = casas[coordParaIndice(l, c)];
            if (!p.vazia()) {
                if (p.cor == atacante && (p.tipo == TipoPeca::Bispo || p.tipo == TipoPeca::Rainha))
                    return true;
                break;
            }
            l += d[0]; c += d[1];
        }
    }

    // Ataques de peão
    int direcaoAtaque = (atacante == Cor::Branco) ? 1 : -1;
    for (int dc : {-1, 1}) {
        int l = linhaAlvo + direcaoAtaque, c = colAlvo + dc;
        if (dentroDoTabuleiro(l, c)) {
            const Peca& p = casas[coordParaIndice(l, c)];
            if (p.tipo == TipoPeca::Peao && p.cor == atacante) return true;
        }
    }

    return false;
}

bool Tabuleiro::emXeque(Cor cor) const {
    int posRei = encontrarRei(cor);
    if (posRei < 0) return false;
    Cor oponente = (cor == Cor::Branco) ? Cor::Preto : Cor::Branco;
    return casaAtacada(posRei, oponente);
}

std::string Tabuleiro::movimentoParaNotacao(const Movimento& mov) const {
    static const char colunas[] = "abcdefgh";
    auto toNot = [&](int idx) -> std::string {
        return std::string(1, colunas[indiceParaColuna(idx)]) +
               std::to_string(8 - indiceParaLinha(idx));
    };
    std::string nota = toNot(mov.origem) + toNot(mov.destino);
    if (mov.tipo == TipoMovimento::Promocao) {
        switch(mov.promocao) {
            case TipoPeca::Rainha: nota += "q"; break;
            case TipoPeca::Torre:  nota += "r"; break;
            case TipoPeca::Bispo:  nota += "b"; break;
            case TipoPeca::Cavalo: nota += "n"; break;
            default: break;
        }
    }
    return nota;
}
