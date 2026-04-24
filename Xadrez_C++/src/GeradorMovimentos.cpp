#include "GeradorMovimentos.hpp"
#include <cstdlib>

// ──────────────────────────────────────────────
// Helpers internos
// ──────────────────────────────────────────────
static void adicionarMovimento(std::vector<Movimento>& lista, int orig, int dest,
                                TipoMovimento tipo = TipoMovimento::Normal,
                                TipoPeca prom = TipoPeca::Nenhuma)
{
    lista.emplace_back(orig, dest, tipo, prom);
}

// ──────────────────────────────────────────────
// Peão
// ──────────────────────────────────────────────
void GeradorMovimentos::gerarPeao(const Tabuleiro& tab, int indice, std::vector<Movimento>& lista)
{
    const Peca& peca = tab.casa(indice);
    int linha  = indiceParaLinha(indice);
    int coluna = indiceParaColuna(indice);

    int direcao      = (peca.cor == Cor::Branco) ? -1 : 1;
    int linhaInicial = (peca.cor == Cor::Branco) ?  6 : 1;
    int linhaPromocao= (peca.cor == Cor::Branco) ?  0 : 7;
    Cor oponente     = (peca.cor == Cor::Branco) ? Cor::Preto : Cor::Branco;

    auto adicionarComPromocao = [&](int orig, int dest) {
        if (indiceParaLinha(dest) == linhaPromocao) {
            for (TipoPeca p : {TipoPeca::Rainha, TipoPeca::Torre,
                               TipoPeca::Bispo, TipoPeca::Cavalo})
                adicionarMovimento(lista, orig, dest, TipoMovimento::Promocao, p);
        } else {
            adicionarMovimento(lista, orig, dest);
        }
    };

    // Avanço simples
    int linhaFrente = linha + direcao;
    if (dentroDoTabuleiro(linhaFrente, coluna)) {
        int destSimples = coordParaIndice(linhaFrente, coluna);
        if (tab.casa(destSimples).vazia()) {
            adicionarComPromocao(indice, destSimples);
            // Avanço duplo na posição inicial
            if (linha == linhaInicial) {
                int linhaDupla = linha + 2 * direcao;
                int destDuplo  = coordParaIndice(linhaDupla, coluna);
                if (tab.casa(destDuplo).vazia())
                    adicionarMovimento(lista, indice, destDuplo);
            }
        }
    }

    // Capturas diagonais
    for (int dc : {-1, 1}) {
        int lc = linhaFrente, cc = coluna + dc;
        if (!dentroDoTabuleiro(lc, cc)) continue;
        int dest = coordParaIndice(lc, cc);

        if (tab.casa(dest).cor == oponente) {
            adicionarComPromocao(indice, dest);
        } else if (dc + coluna == tab.enPassantColuna && cc == tab.enPassantColuna) {
            // En passant: verifica se a coluna bate
            int linhaEP = (peca.cor == Cor::Branco) ? 3 : 4;
            if (linha == linhaEP)
                adicionarMovimento(lista, indice, dest, TipoMovimento::EnPassant);
        }
    }
}

// ──────────────────────────────────────────────
// Cavalo
// ──────────────────────────────────────────────
void GeradorMovimentos::gerarCavalo(const Tabuleiro& tab, int indice, std::vector<Movimento>& lista)
{
    const Peca& peca = tab.casa(indice);
    int linha = indiceParaLinha(indice), coluna = indiceParaColuna(indice);
    static const int dx[] = {-2,-2,-1,-1, 1, 1, 2, 2};
    static const int dy[] = {-1, 1,-2, 2,-2, 2,-1, 1};

    for (int k = 0; k < 8; ++k) {
        int nl = linha + dx[k], nc = coluna + dy[k];
        if (!dentroDoTabuleiro(nl, nc)) continue;
        int dest = coordParaIndice(nl, nc);
        if (tab.casa(dest).cor != peca.cor)
            adicionarMovimento(lista, indice, dest);
    }
}

// ──────────────────────────────────────────────
// Peças deslizantes (torre, bispo, rainha)
// ──────────────────────────────────────────────
void GeradorMovimentos::gerarDeslizante(const Tabuleiro& tab, int indice,
                                        const int dirs[][2], int numDirs,
                                        std::vector<Movimento>& lista)
{
    const Peca& peca = tab.casa(indice);
    int linha = indiceParaLinha(indice), coluna = indiceParaColuna(indice);

    for (int d = 0; d < numDirs; ++d) {
        int l = linha + dirs[d][0], c = coluna + dirs[d][1];
        while (dentroDoTabuleiro(l, c)) {
            int dest = coordParaIndice(l, c);
            const Peca& alvo = tab.casa(dest);
            if (alvo.vazia()) {
                adicionarMovimento(lista, indice, dest);
            } else {
                if (alvo.cor != peca.cor)
                    adicionarMovimento(lista, indice, dest);
                break;
            }
            l += dirs[d][0]; c += dirs[d][1];
        }
    }
}

// ──────────────────────────────────────────────
// Rei (sem roque — roque é separado)
// ──────────────────────────────────────────────
void GeradorMovimentos::gerarRei(const Tabuleiro& tab, int indice, std::vector<Movimento>& lista)
{
    const Peca& peca = tab.casa(indice);
    int linha = indiceParaLinha(indice), coluna = indiceParaColuna(indice);

    for (int dl = -1; dl <= 1; ++dl)
        for (int dc = -1; dc <= 1; ++dc) {
            if (dl == 0 && dc == 0) continue;
            int nl = linha + dl, nc = coluna + dc;
            if (!dentroDoTabuleiro(nl, nc)) continue;
            int dest = coordParaIndice(nl, nc);
            if (tab.casa(dest).cor != peca.cor)
                adicionarMovimento(lista, indice, dest);
        }
}

// ──────────────────────────────────────────────
// Roque
// ──────────────────────────────────────────────
void GeradorMovimentos::gerarRoque(const Tabuleiro& tab, Cor cor, std::vector<Movimento>& lista)
{
    Cor oponente = (cor == Cor::Branco) ? Cor::Preto : Cor::Branco;
    int linha    = (cor == Cor::Branco) ? 7 : 0;
    int reiIdx   = coordParaIndice(linha, 4);
    int torreRei = coordParaIndice(linha, 7);
    int torreDama = coordParaIndice(linha, 0);

    const Peca& rei = tab.casa(reiIdx);
    if (rei.tipo != TipoPeca::Rei || rei.cor != cor) return;

    if (tab.casaAtacada(reiIdx, oponente)) return;  // não pode rocar em xeque

    // Roque curto (rei)
    bool temDireitoRei  = (cor == Cor::Branco) ? tab.roque.brancoRei  : tab.roque.pretoRei;
    bool temDireitoDama = (cor == Cor::Branco) ? tab.roque.bracoDama  : tab.roque.pretoDama;

    if (temDireitoRei) {
        const Peca& torre = tab.casa(torreRei);
        bool campoLivre = tab.casa(linha, 5).vazia() && tab.casa(linha, 6).vazia();
        if (torre.tipo == TipoPeca::Torre && torre.cor == cor &&
            campoLivre &&
            !tab.casaAtacada(coordParaIndice(linha, 5), oponente) &&
            !tab.casaAtacada(coordParaIndice(linha, 6), oponente))
        {
            adicionarMovimento(lista, reiIdx, coordParaIndice(linha, 6), TipoMovimento::RoqueRei);
        }
    }

    // Roque longo (dama)
    if (temDireitoDama) {
        const Peca& torre = tab.casa(torreDama);
        bool campoLivre = tab.casa(linha, 1).vazia() &&
                          tab.casa(linha, 2).vazia() &&
                          tab.casa(linha, 3).vazia();
        if (torre.tipo == TipoPeca::Torre && torre.cor == cor &&
            campoLivre &&
            !tab.casaAtacada(coordParaIndice(linha, 3), oponente) &&
            !tab.casaAtacada(coordParaIndice(linha, 2), oponente))
        {
            adicionarMovimento(lista, reiIdx, coordParaIndice(linha, 2), TipoMovimento::RoqueDama);
        }
    }
}

// ──────────────────────────────────────────────
// Verificar legalidade (o rei não fica em xeque)
// ──────────────────────────────────────────────
bool GeradorMovimentos::movimentoLegal(Tabuleiro& tab, const Movimento& mov)
{
    Cor corJogador = tab.turno;
    auto estado    = tab.fazerMovimento(mov);
    bool legal     = !tab.emXeque(corJogador);
    tab.desfazerMovimento(mov, estado);
    return legal;
}

// ──────────────────────────────────────────────
// Interface pública
// ──────────────────────────────────────────────
std::vector<Movimento> GeradorMovimentos::gerarMovimentosLegais(Tabuleiro& tab)
{
    static const int dirsRetas[][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    static const int dirsDiag[][2]  = {{-1,-1},{-1,1},{1,-1},{1,1}};
    static const int dirsTodas[][2] = {{-1,0},{1,0},{0,-1},{0,1},{-1,-1},{-1,1},{1,-1},{1,1}};

    std::vector<Movimento> pseudoLegais, legais;
    pseudoLegais.reserve(64);

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.vazia() || p.cor != tab.turno) continue;

        switch (p.tipo) {
            case TipoPeca::Peao:
                gerarPeao(tab, i, pseudoLegais); break;
            case TipoPeca::Cavalo:
                gerarCavalo(tab, i, pseudoLegais); break;
            case TipoPeca::Bispo:
                gerarDeslizante(tab, i, dirsDiag, 4, pseudoLegais); break;
            case TipoPeca::Torre:
                gerarDeslizante(tab, i, dirsRetas, 4, pseudoLegais); break;
            case TipoPeca::Rainha:
                gerarDeslizante(tab, i, dirsTodas, 8, pseudoLegais); break;
            case TipoPeca::Rei:
                gerarRei(tab, i, pseudoLegais); break;
            default: break;
        }
    }

    gerarRoque(tab, tab.turno, pseudoLegais);

    legais.reserve(pseudoLegais.size());
    for (auto& m : pseudoLegais)
        if (movimentoLegal(tab, m))
            legais.push_back(m);

    return legais;
}

bool GeradorMovimentos::temMovimentoLegal(Tabuleiro& tab)
{
    return !gerarMovimentosLegais(tab).empty();
}
