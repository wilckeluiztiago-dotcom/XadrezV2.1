#include "IA.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <limits>
#include <vector>

namespace {

constexpr std::array<int, 64> PST_PEAO = {{
      0,   0,   0,   0,   0,   0,   0,   0,
     50,  50,  50,  50,  50,  50,  50,  50,
     10,  10,  20,  30,  30,  20,  10,  10,
      5,   5,  10,  25,  25,  10,   5,   5,
      0,   0,   0,  20,  20,   0,   0,   0,
      5,  -5, -10,   0,   0, -10,  -5,   5,
      5,  10,  10, -20, -20,  10,  10,   5,
      0,   0,   0,   0,   0,   0,   0,   0
}};

constexpr std::array<int, 64> PST_CAVALO = {{
    -50, -40, -30, -30, -30, -30, -40, -50,
    -40, -20,   0,   5,   5,   0, -20, -40,
    -30,   5,  10,  15,  15,  10,   5, -30,
    -30,   0,  15,  20,  20,  15,   0, -30,
    -30,   5,  15,  20,  20,  15,   5, -30,
    -30,   0,  10,  15,  15,  10,   0, -30,
    -40, -20,   0,   0,   0,   0, -20, -40,
    -50, -40, -30, -30, -30, -30, -40, -50
}};

constexpr std::array<int, 64> PST_BISPO = {{
    -20, -10, -10, -10, -10, -10, -10, -20,
    -10,   5,   0,   0,   0,   0,   5, -10,
    -10,  10,  10,  10,  10,  10,  10, -10,
    -10,   0,  10,  10,  10,  10,   0, -10,
    -10,   5,   5,  10,  10,   5,   5, -10,
    -10,   0,   5,  10,  10,   5,   0, -10,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -20, -10, -10, -10, -10, -10, -10, -20
}};

constexpr std::array<int, 64> PST_TORRE = {{
      0,   0,   5,  10,  10,   5,   0,   0,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
     -5,   0,   0,   0,   0,   0,   0,  -5,
      5,  10,  10,  10,  10,  10,  10,   5,
      0,   0,   5,  10,  10,   5,   0,   0
}};

constexpr std::array<int, 64> PST_RAINHA = {{
    -20, -10, -10,  -5,  -5, -10, -10, -20,
    -10,   0,   5,   0,   0,   0,   0, -10,
    -10,   5,   5,   5,   5,   5,   0, -10,
      0,   0,   5,   5,   5,   5,   0,  -5,
     -5,   0,   5,   5,   5,   5,   0,  -5,
    -10,   0,   5,   5,   5,   5,   0, -10,
    -10,   0,   0,   0,   0,   0,   0, -10,
    -20, -10, -10,  -5,  -5, -10, -10, -20
}};

constexpr std::array<int, 64> PST_REI_MG = {{
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -30, -40, -40, -50, -50, -40, -40, -30,
    -20, -30, -30, -40, -40, -30, -30, -20,
    -10, -20, -20, -20, -20, -20, -20, -10,
     20,  20,   0,   0,   0,   0,  20,  20,
     20,  30,  10,   0,   0,  10,  30,  20
}};

constexpr std::array<int, 64> PST_REI_EG = {{
    -50, -40, -30, -20, -20, -30, -40, -50,
    -30, -20, -10,   0,   0, -10, -20, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  30,  40,  40,  30, -10, -30,
    -30, -10,  20,  30,  30,  20, -10, -30,
    -30, -30,   0,   0,   0,   0, -30, -30,
    -50, -30, -30, -30, -30, -30, -30, -50
}};

constexpr std::array<int, 4> CENTRO_FORTE = {{
    27, 28, 35, 36
}};

constexpr std::array<int, 16> CENTRO_ESTENDIDO = {{
    18, 19, 20, 21,
    26, 27, 28, 29,
    34, 35, 36, 37,
    42, 43, 44, 45
}};

struct EstadoLanceNulo {
    Cor turno = Cor::Branco;
    int enPassantColuna = -1;
    int meiosMoveSemCaptura = 0;
    int numeroMovimento = 1;
};

uint64_t misturar64(uint64_t valor) {
    valor += 0x9e3779b97f4a7c15ULL;
    valor = (valor ^ (valor >> 30)) * 0xbf58476d1ce4e5b9ULL;
    valor = (valor ^ (valor >> 27)) * 0x94d049bb133111ebULL;
    return valor ^ (valor >> 31);
}

Cor corOposta(Cor cor) {
    return cor == Cor::Branco ? Cor::Preto : Cor::Branco;
}

EstadoLanceNulo fazerLanceNulo(Tabuleiro& tab) {
    EstadoLanceNulo estado;
    estado.turno = tab.turno;
    estado.enPassantColuna = tab.enPassantColuna;
    estado.meiosMoveSemCaptura = tab.meiosMoveSemCaptura;
    estado.numeroMovimento = tab.numeroMovimento;

    tab.enPassantColuna = -1;
    ++tab.meiosMoveSemCaptura;
    tab.turno = corOposta(tab.turno);
    if (tab.turno == Cor::Branco) {
        ++tab.numeroMovimento;
    }

    return estado;
}

void desfazerLanceNulo(Tabuleiro& tab, const EstadoLanceNulo& estado) {
    tab.turno = estado.turno;
    tab.enPassantColuna = estado.enPassantColuna;
    tab.meiosMoveSemCaptura = estado.meiosMoveSemCaptura;
    tab.numeroMovimento = estado.numeroMovimento;
}

}  // namespace

IA::IA()
    : IA(Config{}) {
}

IA::IA(Config config)
    : config_(config) {
    tabelaTransposicao_.reserve(1'048'576);
}

ResultadoIA IA::escolherMelhorMovimento(Tabuleiro tab) {
    ResultadoIA resultado;
    auto movimentos = GeradorMovimentos::gerarMovimentosLegais(tab);
    if (movimentos.empty()) return resultado;

    if (tabelaTransposicao_.size() > 900000) {
        tabelaTransposicao_.clear();
    }

    inicioBusca_ = std::chrono::steady_clock::now();
    tempoEsgotado_ = false;
    nosVisitados_ = 0;
    resultado.melhorMovimento = movimentos.front();

    const uint64_t hashRaiz = calcularHash(tab);
    for (int profundidade = 1; profundidade <= config_.profundidadeMaxima; ++profundidade) {
        auto itTT = tabelaTransposicao_.find(hashRaiz);
        Movimento melhorTT;
        if (itTT != tabelaTransposicao_.end() && itTT->second.hash == hashRaiz) {
            melhorTT = itTT->second.melhorMovimento;
        }

        ordenarMovimentos(tab, movimentos, melhorTT, 0);

        int melhorScoreIteracao = -INFINITO;
        Movimento melhorMovimentoIteracao = movimentos.front();
        int alpha = -INFINITO;
        int beta = INFINITO;
        bool iteracaoCompleta = true;

        for (size_t indiceMovimento = 0; indiceMovimento < movimentos.size(); ++indiceMovimento) {
            const Movimento& mov = movimentos[indiceMovimento];
            auto estado = tab.fazerMovimento(mov);
            int score;
            if (indiceMovimento == 0) {
                score = -negamax(tab, profundidade - 1, -beta, -alpha, 1);
            } else {
                score = -negamax(tab, profundidade - 1, -alpha - 1, -alpha, 1);
                if (score > alpha && score < beta) {
                    score = -negamax(tab, profundidade - 1, -beta, -alpha, 1);
                }
            }
            tab.desfazerMovimento(mov, estado);

            if (tempoEsgotado_) {
                iteracaoCompleta = false;
                break;
            }

            if (score > melhorScoreIteracao) {
                melhorScoreIteracao = score;
                melhorMovimentoIteracao = mov;
            }
            alpha = std::max(alpha, score);
        }

        if (!iteracaoCompleta) break;

        resultado.melhorMovimento = melhorMovimentoIteracao;
        resultado.avaliacao = melhorScoreIteracao;
        resultado.profundidadeAtingida = profundidade;

        tabelaTransposicao_[hashRaiz] = EntradaTT{
            hashRaiz,
            melhorMovimentoIteracao,
            profundidade,
            scoreParaTT(melhorScoreIteracao, 0),
            TipoLimite::Exato
        };

        auto pos = std::find(movimentos.begin(), movimentos.end(), melhorMovimentoIteracao);
        if (pos != movimentos.end()) {
            std::rotate(movimentos.begin(), pos, pos + 1);
        }
    }

    resultado.nosVisitados = nosVisitados_;
    resultado.tempoMs = static_cast<int>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now() - inicioBusca_).count());
    return resultado;
}

int IA::negamax(Tabuleiro& tab, int profundidade, int alpha, int beta, int ply) {
    if (precisaEncerrarBusca()) return 0;
    ++nosVisitados_;

    if (tab.meiosMoveSemCaptura >= 100) return 0;

    alpha = std::max(alpha, -SCORE_MATE + ply);
    beta = std::min(beta, SCORE_MATE - ply - 1);
    if (alpha >= beta) return alpha;

    const bool emXeque = tab.emXeque(tab.turno);
    const bool noPV = (beta - alpha) <= 1;
    if (emXeque && ply < 16) {
        ++profundidade;
    }

    if (profundidade <= 0) {
        return quiescencia(tab, alpha, beta, ply);
    }

    const uint64_t hash = calcularHash(tab);
    const int alphaOriginal = alpha;
    const int betaOriginal = beta;

    Movimento melhorTT;
    auto itTT = tabelaTransposicao_.find(hash);
    if (itTT != tabelaTransposicao_.end() && itTT->second.hash == hash) {
        melhorTT = itTT->second.melhorMovimento;
        if (itTT->second.profundidade >= profundidade) {
            const int scoreTT = scoreDaTT(itTT->second.score, ply);
            switch (itTT->second.limite) {
                case TipoLimite::Exato:
                    return scoreTT;
                case TipoLimite::Inferior:
                    alpha = std::max(alpha, scoreTT);
                    break;
                case TipoLimite::Superior:
                    beta = std::min(beta, scoreTT);
                    break;
            }
            if (alpha >= beta) return scoreTT;
        }
    }

    if (noPV &&
        profundidade >= 3 &&
        !emXeque &&
        fasePartida(tab) >= 6 &&
        temMaterialParaLanceNulo(tab)) {
        const int reducaoNula = 2 + profundidade / 4;
        auto estadoNulo = fazerLanceNulo(tab);
        const int scoreNulo = -negamax(
            tab,
            std::max(0, profundidade - 1 - reducaoNula),
            -beta,
            -beta + 1,
            ply + 1);
        desfazerLanceNulo(tab, estadoNulo);

        if (tempoEsgotado_) return 0;
        if (scoreNulo >= beta) return beta;
    }

    auto movimentos = GeradorMovimentos::gerarMovimentosLegais(tab);
    if (movimentos.empty()) {
        return emXeque ? -SCORE_MATE + ply : 0;
    }

    ordenarMovimentos(tab, movimentos, melhorTT, ply);

    int melhorScore = -INFINITO;
    Movimento melhorMovimento;
    int movimentosBuscados = 0;

    for (const auto& mov : movimentos) {
        const bool captura = ehCaptura(tab, mov);
        const bool quieto = !captura && mov.tipo != TipoMovimento::Promocao;
        auto estado = tab.fazerMovimento(mov);
        int score = 0;

        if (movimentosBuscados == 0) {
            score = -negamax(tab, profundidade - 1, -beta, -alpha, ply + 1);
        } else {
            int profundidadeReducao = profundidade - 1;
            if (profundidade >= 4 &&
                movimentosBuscados >= 3 &&
                quieto &&
                !emXeque) {
                profundidadeReducao = std::max(0, profundidade - 2 - (movimentosBuscados > 8 ? 1 : 0));
            }

            score = -negamax(tab, profundidadeReducao, -alpha - 1, -alpha, ply + 1);
            if (score > alpha && profundidadeReducao != profundidade - 1) {
                score = -negamax(tab, profundidade - 1, -alpha - 1, -alpha, ply + 1);
            }
            if (score > alpha && score < beta) {
                score = -negamax(tab, profundidade - 1, -beta, -alpha, ply + 1);
            }
        }
        tab.desfazerMovimento(mov, estado);

        if (tempoEsgotado_) return 0;
        ++movimentosBuscados;

        if (score > melhorScore) {
            melhorScore = score;
            melhorMovimento = mov;
        }
        if (score > alpha) {
            alpha = score;
        }
        if (alpha >= beta) {
            if (quieto) {
                killers_[std::min(ply, 63)][1] = killers_[std::min(ply, 63)][0];
                killers_[std::min(ply, 63)][0] = mov;
                const int lado = tab.turno == Cor::Branco ? 0 : 1;
                int& historico = historico_[lado][mov.origem][mov.destino];
                historico = std::min(historico + profundidade * profundidade, 200000);
            }
            break;
        }
    }

    if (!tempoEsgotado_) {
        TipoLimite limite = TipoLimite::Exato;
        if (melhorScore <= alphaOriginal) limite = TipoLimite::Superior;
        else if (melhorScore >= betaOriginal) limite = TipoLimite::Inferior;

        tabelaTransposicao_[hash] = EntradaTT{
            hash,
            melhorMovimento,
            profundidade,
            scoreParaTT(melhorScore, ply),
            limite
        };
    }

    return melhorScore;
}

int IA::quiescencia(Tabuleiro& tab, int alpha, int beta, int ply) {
    if (precisaEncerrarBusca()) return 0;
    ++nosVisitados_;

    if (tab.meiosMoveSemCaptura >= 100) return 0;

    alpha = std::max(alpha, -SCORE_MATE + ply);
    beta = std::min(beta, SCORE_MATE - ply - 1);
    if (alpha >= beta) return alpha;

    const bool emXeque = tab.emXeque(tab.turno);
    const int standPat = avaliar(tab);

    if (!emXeque) {
        if (standPat >= beta) return beta;
        alpha = std::max(alpha, standPat);
    }

    auto movimentos = GeradorMovimentos::gerarMovimentosLegais(tab);
    if (movimentos.empty()) {
        return emXeque ? -SCORE_MATE + ply : 0;
    }

    if (!emXeque) {
        movimentos.erase(
            std::remove_if(movimentos.begin(), movimentos.end(), [&](const Movimento& mov) {
                return !ehCaptura(tab, mov) && mov.tipo != TipoMovimento::Promocao;
            }),
            movimentos.end());
        if (movimentos.empty()) return alpha;
    }

    Movimento vazio;
    ordenarMovimentos(tab, movimentos, vazio, ply);

    for (const auto& mov : movimentos) {
        auto estado = tab.fazerMovimento(mov);
        int score = -quiescencia(tab, -beta, -alpha, ply + 1);
        tab.desfazerMovimento(mov, estado);

        if (tempoEsgotado_) return 0;
        if (score >= beta) return beta;
        alpha = std::max(alpha, score);
    }

    return alpha;
}

int IA::avaliar(const Tabuleiro& tab) const {
    int score =
        (avaliarMaterialPosicional(tab, Cor::Branco) - avaliarMaterialPosicional(tab, Cor::Preto)) +
        (avaliarMobilidade(tab, Cor::Branco) - avaliarMobilidade(tab, Cor::Preto)) +
        (avaliarEstruturaPeoes(tab, Cor::Branco) - avaliarEstruturaPeoes(tab, Cor::Preto)) +
        (avaliarTorres(tab, Cor::Branco) - avaliarTorres(tab, Cor::Preto)) +
        (avaliarSegurancaRei(tab, Cor::Branco) - avaliarSegurancaRei(tab, Cor::Preto)) +
        (avaliarCentroEspaco(tab, Cor::Branco) - avaliarCentroEspaco(tab, Cor::Preto)) +
        (avaliarAmeacas(tab, Cor::Branco) - avaliarAmeacas(tab, Cor::Preto));

    score += (tab.turno == Cor::Branco) ? 12 : -12;
    return (tab.turno == Cor::Branco) ? score : -score;
}

uint64_t IA::calcularHash(const Tabuleiro& tab) const {
    uint64_t hash = 0x6eed0e9da4d94a4fULL;

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.vazia()) continue;
        const uint64_t codigo = static_cast<uint64_t>(p.tipo) +
                                static_cast<uint64_t>(p.cor) * 8ULL;
        hash ^= misturar64((static_cast<uint64_t>(i) + 1ULL) * 131ULL + codigo * 977ULL);
    }

    hash ^= misturar64(static_cast<uint64_t>(tab.turno == Cor::Branco ? 3 : 7));
    hash ^= misturar64(static_cast<uint64_t>(tab.roque.brancoRei) << 1);
    hash ^= misturar64(static_cast<uint64_t>(tab.roque.bracoDama) << 2);
    hash ^= misturar64(static_cast<uint64_t>(tab.roque.pretoRei) << 3);
    hash ^= misturar64(static_cast<uint64_t>(tab.roque.pretoDama) << 4);
    hash ^= misturar64(static_cast<uint64_t>(tab.enPassantColuna + 2) << 5);

    return hash;
}

bool IA::precisaEncerrarBusca() {
    if (tempoEsgotado_) return true;
    if ((nosVisitados_ & 1023) != 0) return false;

    const auto agora = std::chrono::steady_clock::now();
    const auto tempo = std::chrono::duration_cast<std::chrono::milliseconds>(agora - inicioBusca_).count();
    if (tempo >= config_.tempoMaximoMs) {
        tempoEsgotado_ = true;
    }
    return tempoEsgotado_;
}

void IA::ordenarMovimentos(Tabuleiro& tab, std::vector<Movimento>& movimentos,
                           const Movimento& melhorTT, int ply) {
    std::stable_sort(movimentos.begin(), movimentos.end(),
        [&](const Movimento& a, const Movimento& b) {
            return pontuarMovimento(tab, a, melhorTT, ply) >
                   pontuarMovimento(tab, b, melhorTT, ply);
        });
}

int IA::pontuarMovimento(Tabuleiro& tab, const Movimento& mov,
                         const Movimento& melhorTT, int ply) const {
    if (mov == melhorTT && mov.valido()) return 2'000'000;

    int score = 0;
    const Peca& atacante = tab.casa(mov.origem);
    const int camada = std::min(ply, 63);

    if (mov.tipo == TipoMovimento::Promocao) {
        score += 900'000 + valorPeca(mov.promocao) * 8;
    }

    if (ehCaptura(tab, mov)) {
        TipoPeca capturada = TipoPeca::Peao;
        if (mov.tipo != TipoMovimento::EnPassant) {
            capturada = tab.casa(mov.destino).tipo;
        }
        score += 1'000'000 + valorPeca(capturada) * 16 - valorPeca(atacante.tipo);
    }

    if (mov == killers_[camada][0]) score += 850'000;
    else if (mov == killers_[camada][1]) score += 840'000;

    const int lado = atacante.cor == Cor::Branco ? 0 : 1;
    score += historico_[lado][mov.origem][mov.destino];
    return score;
}

bool IA::ehCaptura(const Tabuleiro& tab, const Movimento& mov) const {
    if (mov.tipo == TipoMovimento::EnPassant) return true;
    return !tab.casa(mov.destino).vazia();
}

int IA::avaliarMaterialPosicional(const Tabuleiro& tab, Cor cor) const {
    int score = 0;
    int bispos = 0;
    const int fase = fasePartida(tab);

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.vazia() || p.cor != cor) continue;

        const int idx = (cor == Cor::Branco) ? espelharIndice(i) : i;

        switch (p.tipo) {
            case TipoPeca::Peao:
                score += valorPeca(p.tipo) + PST_PEAO[idx];
                break;
            case TipoPeca::Cavalo:
                score += valorPeca(p.tipo) + PST_CAVALO[idx];
                break;
            case TipoPeca::Bispo:
                score += valorPeca(p.tipo) + PST_BISPO[idx];
                ++bispos;
                break;
            case TipoPeca::Torre:
                score += valorPeca(p.tipo) + PST_TORRE[idx];
                break;
            case TipoPeca::Rainha:
                score += valorPeca(p.tipo) + PST_RAINHA[idx];
                break;
            case TipoPeca::Rei: {
                const int mg = PST_REI_MG[idx];
                const int eg = PST_REI_EG[idx];
                score += (mg * fase + eg * (24 - fase)) / 24;
                break;
            }
            default:
                break;
        }
    }

    if (bispos >= 2) score += 28;
    return score;
}

int IA::avaliarMobilidade(const Tabuleiro& tab, Cor cor) const {
    static const int dirsBispo[][2] = {{-1,-1},{-1,1},{1,-1},{1,1}};
    static const int dirsTorre[][2] = {{-1,0},{1,0},{0,-1},{0,1}};
    static const int dirsRainha[][2] = {
        {-1,-1},{-1,1},{1,-1},{1,1},{-1,0},{1,0},{0,-1},{0,1}
    };
    static const int saltosCavalo[][2] = {
        {-2,-1},{-2,1},{-1,-2},{-1,2},{1,-2},{1,2},{2,-1},{2,1}
    };

    int score = 0;
    const int fase = fasePartida(tab);

    auto contarDeslizante = [&](int indice, const int dirs[][2], int nDirs) {
        int contagem = 0;
        int linha = indiceParaLinha(indice);
        int coluna = indiceParaColuna(indice);
        for (int d = 0; d < nDirs; ++d) {
            int l = linha + dirs[d][0];
            int c = coluna + dirs[d][1];
            while (dentroDoTabuleiro(l, c)) {
                const Peca& alvo = tab.casa(l, c);
                if (alvo.vazia()) {
                    ++contagem;
                } else {
                    if (alvo.cor != cor) ++contagem;
                    break;
                }
                l += dirs[d][0];
                c += dirs[d][1];
            }
        }
        return contagem;
    };

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.vazia() || p.cor != cor) continue;

        switch (p.tipo) {
            case TipoPeca::Cavalo: {
                int contagem = 0;
                const int linha = indiceParaLinha(i);
                const int coluna = indiceParaColuna(i);
                for (const auto& salto : saltosCavalo) {
                    const int nl = linha + salto[0];
                    const int nc = coluna + salto[1];
                    if (!dentroDoTabuleiro(nl, nc)) continue;
                    const Peca& alvo = tab.casa(nl, nc);
                    if (alvo.vazia() || alvo.cor != cor) ++contagem;
                }
                score += contagem * 4;
                break;
            }
            case TipoPeca::Bispo:
                score += contarDeslizante(i, dirsBispo, 4) * 4;
                break;
            case TipoPeca::Torre:
                score += contarDeslizante(i, dirsTorre, 4) * 2;
                break;
            case TipoPeca::Rainha:
                score += contarDeslizante(i, dirsRainha, 8);
                break;
            case TipoPeca::Rei:
                if (fase < 10) {
                    score += contarDeslizante(i, dirsRainha, 8) / 2;
                }
                break;
            default:
                break;
        }
    }

    return score;
}

int IA::avaliarEstruturaPeoes(const Tabuleiro& tab, Cor cor) const {
    int score = 0;
    std::array<int, 8> peoesArquivo{};
    std::vector<int> peoes;
    std::vector<int> peoesInimigos;
    const Cor inimigo = corOposta(cor);

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.tipo != TipoPeca::Peao) continue;
        if (p.cor == cor) {
            peoes.push_back(i);
            ++peoesArquivo[indiceParaColuna(i)];
        } else if (p.cor == inimigo) {
            peoesInimigos.push_back(i);
        }
    }

    for (int arquivo = 0; arquivo < 8; ++arquivo) {
        if (peoesArquivo[arquivo] > 1) {
            score -= (peoesArquivo[arquivo] - 1) * 18;
        }
    }

    for (int peao : peoes) {
        const int linha = indiceParaLinha(peao);
        const int coluna = indiceParaColuna(peao);
        const bool isolado =
            (coluna == 0 || peoesArquivo[coluna - 1] == 0) &&
            (coluna == 7 || peoesArquivo[coluna + 1] == 0);
        if (isolado) score -= 14;

        bool passado = true;
        for (int peaoInimigo : peoesInimigos) {
            const int linhaInimiga = indiceParaLinha(peaoInimigo);
            const int colunaInimiga = indiceParaColuna(peaoInimigo);
            if (std::abs(colunaInimiga - coluna) > 1) continue;
            if ((cor == Cor::Branco && linhaInimiga < linha) ||
                (cor == Cor::Preto && linhaInimiga > linha)) {
                passado = false;
                break;
            }
        }

        if (passado) {
            const int avancado = (cor == Cor::Branco) ? (6 - linha) : (linha - 1);
            score += 22 + avancado * 12;
        }

        const int linhaSuporte = (cor == Cor::Branco) ? linha + 1 : linha - 1;
        bool suportado = false;
        for (int dc : {-1, 1}) {
            const int c = coluna + dc;
            if (!dentroDoTabuleiro(linhaSuporte, c)) continue;
            const Peca& apoio = tab.casa(linhaSuporte, c);
            if (apoio.tipo == TipoPeca::Peao && apoio.cor == cor) {
                suportado = true;
                break;
            }
        }
        if (suportado) score += 8;
    }

    return score;
}

int IA::avaliarTorres(const Tabuleiro& tab, Cor cor) const {
    int score = 0;
    std::array<int, 8> peoesAmigos{};
    std::array<int, 8> peoesInimigos{};

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.tipo != TipoPeca::Peao) continue;
        if (p.cor == cor) ++peoesAmigos[indiceParaColuna(i)];
        else ++peoesInimigos[indiceParaColuna(i)];
    }

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.tipo != TipoPeca::Torre || p.cor != cor) continue;

        const int coluna = indiceParaColuna(i);
        const int linha = indiceParaLinha(i);
        if (peoesAmigos[coluna] == 0) score += 14;
        if (peoesAmigos[coluna] == 0 && peoesInimigos[coluna] == 0) score += 12;
        if ((cor == Cor::Branco && linha == 1) || (cor == Cor::Preto && linha == 6)) {
            score += 18;
        }
    }

    return score;
}

int IA::avaliarSegurancaRei(const Tabuleiro& tab, Cor cor) const {
    const int rei = tab.encontrarRei(cor);
    if (rei < 0) return -5000;

    const int linha = indiceParaLinha(rei);
    const int coluna = indiceParaColuna(rei);
    const int fase = fasePartida(tab);
    const Cor inimigo = corOposta(cor);
    int score = 0;

    if (fase >= 10) {
        const int frente = (cor == Cor::Branco) ? -1 : 1;
        int escudo = 0;
        for (int dc = -1; dc <= 1; ++dc) {
            const int nl = linha + frente;
            const int nc = coluna + dc;
            if (!dentroDoTabuleiro(nl, nc)) continue;
            const Peca& p = tab.casa(nl, nc);
            if (p.tipo == TipoPeca::Peao && p.cor == cor) ++escudo;
        }
        score += escudo * 18;
        score -= (3 - escudo) * 10;

        int quadradosAtacados = 0;
        for (int dl = -1; dl <= 1; ++dl) {
            for (int dc = -1; dc <= 1; ++dc) {
                if (dl == 0 && dc == 0) continue;
                const int nl = linha + dl;
                const int nc = coluna + dc;
                if (!dentroDoTabuleiro(nl, nc)) continue;
                if (tab.casaAtacada(coordParaIndice(nl, nc), inimigo)) {
                    ++quadradosAtacados;
                }
            }
        }
        score -= quadradosAtacados * 10;
        if (coluna >= 2 && coluna <= 5) score -= 8;
    } else {
        const int distanciaCentro = std::abs(linha - 3) + std::abs(coluna - 3);
        score += 20 - distanciaCentro * 4;
    }

    return score;
}

int IA::avaliarCentroEspaco(const Tabuleiro& tab, Cor cor) const {
    int score = 0;
    const Cor inimigo = corOposta(cor);

    auto bonusOcupacao = [](TipoPeca tipo) {
        switch (tipo) {
            case TipoPeca::Peao:   return 18;
            case TipoPeca::Cavalo: return 22;
            case TipoPeca::Bispo:  return 18;
            case TipoPeca::Torre:  return 8;
            case TipoPeca::Rainha: return 6;
            default:               return 0;
        }
    };

    for (int casaCentro : CENTRO_ESTENDIDO) {
        const Peca& p = tab.casa(casaCentro);
        if (!p.vazia() && p.cor == cor) {
            score += bonusOcupacao(p.tipo);
        }
        if (tab.casaAtacada(casaCentro, cor)) {
            score += 4;
            if (!tab.casaAtacada(casaCentro, inimigo)) {
                score += 3;
            }
        }
    }

    for (int casaCentro : CENTRO_FORTE) {
        const Peca& p = tab.casa(casaCentro);
        if (!p.vazia() && p.cor == cor) {
            score += bonusOcupacao(p.tipo) / 2 + 8;
        }
        if (tab.casaAtacada(casaCentro, cor)) {
            score += 6;
            if (!tab.casaAtacada(casaCentro, inimigo)) {
                score += 4;
            }
        }
    }

    return score;
}

int IA::avaliarAmeacas(const Tabuleiro& tab, Cor cor) const {
    int score = 0;
    const Cor inimigo = corOposta(cor);

    for (int i = 0; i < 64; ++i) {
        const Peca& alvo = tab.casa(i);
        if (alvo.vazia() || alvo.cor != inimigo || alvo.tipo == TipoPeca::Rei) continue;
        if (!tab.casaAtacada(i, cor)) continue;

        const int valor = valorPeca(alvo.tipo);
        score += std::max(6, valor / 22);

        if (!tab.casaAtacada(i, inimigo)) {
            score += std::max(10, valor / 10);
        }
        if (alvo.tipo == TipoPeca::Rainha) {
            score += 18;
        }
    }

    return score;
}

bool IA::temMaterialParaLanceNulo(const Tabuleiro& tab) const {
    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        if (p.vazia() || p.cor != tab.turno) continue;
        if (p.tipo != TipoPeca::Peao && p.tipo != TipoPeca::Rei) {
            return true;
        }
    }
    return false;
}

int IA::fasePartida(const Tabuleiro& tab) const {
    int fase = 0;
    for (int i = 0; i < 64; ++i) {
        const Peca& p = tab.casa(i);
        switch (p.tipo) {
            case TipoPeca::Cavalo:
            case TipoPeca::Bispo:
                fase += 1;
                break;
            case TipoPeca::Torre:
                fase += 2;
                break;
            case TipoPeca::Rainha:
                fase += 4;
                break;
            default:
                break;
        }
    }
    return std::min(fase, 24);
}

int IA::valorPeca(TipoPeca tipo) {
    switch (tipo) {
        case TipoPeca::Peao:   return 100;
        case TipoPeca::Cavalo: return 320;
        case TipoPeca::Bispo:  return 335;
        case TipoPeca::Torre:  return 500;
        case TipoPeca::Rainha: return 930;
        case TipoPeca::Rei:    return 20000;
        default:               return 0;
    }
}

int IA::espelharIndice(int indice) {
    return coordParaIndice(7 - indiceParaLinha(indice), indiceParaColuna(indice));
}

int IA::scoreParaTT(int score, int ply) {
    if (score > SCORE_MATE - 1000) return score + ply;
    if (score < -SCORE_MATE + 1000) return score - ply;
    return score;
}

int IA::scoreDaTT(int score, int ply) {
    if (score > SCORE_MATE - 1000) return score - ply;
    if (score < -SCORE_MATE + 1000) return score + ply;
    return score;
}
