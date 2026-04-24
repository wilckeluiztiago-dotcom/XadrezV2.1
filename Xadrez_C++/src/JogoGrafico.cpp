#include "JogoGrafico.hpp"
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <sstream>

namespace {

constexpr int LARGURA_JANELA = 1360;
constexpr int ALTURA_JANELA = 900;
constexpr const char* FONTE_UI = "/usr/share/fonts/truetype/noto/NotoSansDisplay-Regular.ttf";
constexpr const char* FONTE_UI_FALLBACK = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";
constexpr const char* FONTE_LEGENDA = "/usr/share/fonts/opentype/urw-base35/Z003-MediumItalic.otf";
constexpr const char* FONTE_LEGENDA_FALLBACK = "/usr/share/fonts/truetype/noto/NotoSerif-Italic.ttf";
constexpr const char* FONTE_PECAS = "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf";

SDL_Point tamanhoJanelaInicial() {
    SDL_Rect areaUtil{};
    if (SDL_GetDisplayUsableBounds(0, &areaUtil) != 0) {
        return SDL_Point{LARGURA_JANELA, ALTURA_JANELA};
    }

    constexpr int MARGEM_TELA = 48;
    const int larguraDisponivel = std::max(320, areaUtil.w - MARGEM_TELA);
    const int alturaDisponivel = std::max(240, areaUtil.h - MARGEM_TELA);
    const float escala = std::min({
        1.0f,
        static_cast<float>(larguraDisponivel) / static_cast<float>(LARGURA_JANELA),
        static_cast<float>(alturaDisponivel) / static_cast<float>(ALTURA_JANELA)
    });

    return SDL_Point{
        std::max(1, static_cast<int>(std::lround(LARGURA_JANELA * escala))),
        std::max(1, static_cast<int>(std::lround(ALTURA_JANELA * escala)))
    };
}

SDL_Color cor(Uint8 r, Uint8 g, Uint8 b, Uint8 a = 255) {
    return SDL_Color{r, g, b, a};
}

void aplicarCor(SDL_Renderer* renderer, SDL_Color c) {
    SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
}

void preencherRet(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color c) {
    aplicarCor(renderer, c);
    SDL_RenderFillRect(renderer, &rect);
}

void contornoRet(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color c) {
    aplicarCor(renderer, c);
    SDL_RenderDrawRect(renderer, &rect);
}

void gradienteVertical(SDL_Renderer* renderer, const SDL_Rect& rect, SDL_Color topo, SDL_Color base) {
    for (int i = 0; i < rect.h; ++i) {
        const float t = rect.h <= 1 ? 0.0f : static_cast<float>(i) / static_cast<float>(rect.h - 1);
        const SDL_Color c = {
            static_cast<Uint8>(topo.r + (base.r - topo.r) * t),
            static_cast<Uint8>(topo.g + (base.g - topo.g) * t),
            static_cast<Uint8>(topo.b + (base.b - topo.b) * t),
            static_cast<Uint8>(topo.a + (base.a - topo.a) * t)
        };
        aplicarCor(renderer, c);
        SDL_RenderDrawLine(renderer, rect.x, rect.y + i, rect.x + rect.w, rect.y + i);
    }
}

void desenharSombra(SDL_Renderer* renderer, const SDL_Rect& rect, int alcance, SDL_Color corSombra) {
    for (int i = alcance; i >= 1; --i) {
        SDL_Rect sombra{rect.x - i, rect.y - i, rect.w + i * 2, rect.h + i * 2};
        SDL_Color c = corSombra;
        c.a = static_cast<Uint8>(corSombra.a / (i + 1));
        contornoRet(renderer, sombra, c);
    }
}

void circuloPreenchido(SDL_Renderer* renderer, int cx, int cy, int raio, SDL_Color c) {
    aplicarCor(renderer, c);
    for (int y = -raio; y <= raio; ++y) {
        const int dx = static_cast<int>(std::sqrt(raio * raio - y * y));
        SDL_RenderDrawLine(renderer, cx - dx, cy + y, cx + dx, cy + y);
    }
}

bool contemPonto(const SDL_Rect& rect, int x, int y) {
    return x >= rect.x && x < rect.x + rect.w &&
           y >= rect.y && y < rect.y + rect.h;
}

uint32_t codigoPeca(const Peca& peca) {
    if (peca.vazia()) return 0;
    if (peca.cor == Cor::Branco) {
        switch (peca.tipo) {
            case TipoPeca::Rei:    return 0x2654;
            case TipoPeca::Rainha: return 0x2655;
            case TipoPeca::Torre:  return 0x2656;
            case TipoPeca::Bispo:  return 0x2657;
            case TipoPeca::Cavalo: return 0x2658;
            case TipoPeca::Peao:   return 0x2659;
            default:               return 0;
        }
    }

    switch (peca.tipo) {
        case TipoPeca::Rei:    return 0x265A;
        case TipoPeca::Rainha: return 0x265B;
        case TipoPeca::Torre:  return 0x265C;
        case TipoPeca::Bispo:  return 0x265D;
        case TipoPeca::Cavalo: return 0x265E;
        case TipoPeca::Peao:   return 0x265F;
        default:               return 0;
    }
}

std::string textoCor(Cor cor) {
    return cor == Cor::Branco ? "Brancas" : "Pretas";
}

std::string formatarCentipeoes(int score) {
    std::ostringstream out;
    out.setf(std::ios::showpos);
    out.setf(std::ios::fixed);
    out.precision(2);
    out << (static_cast<double>(score) / 100.0);
    return out.str();
}

}  // namespace

size_t FonteLivre::HashGlifo::operator()(const ChaveGlifo& chave) const {
    return (static_cast<size_t>(chave.codigo) << 1) ^ static_cast<size_t>(chave.tamanho * 131);
}

FonteLivre::~FonteLivre() {
    fechar();
}

bool FonteLivre::abrir(SDL_Renderer* renderer, const std::string& caminhoFonte) {
    fechar();

    renderer_ = renderer;
    if (FT_Init_FreeType(&biblioteca_) != 0) {
        biblioteca_ = nullptr;
        return false;
    }
    if (FT_New_Face(biblioteca_, caminhoFonte.c_str(), 0, &face_) != 0) {
        FT_Done_FreeType(biblioteca_);
        biblioteca_ = nullptr;
        face_ = nullptr;
        return false;
    }
    return true;
}

void FonteLivre::fechar() {
    for (auto& item : cache_) {
        if (item.second.textura) SDL_DestroyTexture(item.second.textura);
    }
    cache_.clear();

    if (face_) {
        FT_Done_Face(face_);
        face_ = nullptr;
    }
    if (biblioteca_) {
        FT_Done_FreeType(biblioteca_);
        biblioteca_ = nullptr;
    }
    renderer_ = nullptr;
}

const FonteLivre::Glifo* FonteLivre::carregarGlifo(uint32_t codigo, int tamanho) {
    if (!face_ || !renderer_) return nullptr;

    ChaveGlifo chave{codigo, tamanho};
    auto it = cache_.find(chave);
    if (it != cache_.end()) return &it->second;

    if (FT_Set_Pixel_Sizes(face_, 0, static_cast<FT_UInt>(tamanho)) != 0) return nullptr;
    if (FT_Load_Char(face_, codigo, FT_LOAD_RENDER) != 0) return nullptr;

    const FT_GlyphSlot glyph = face_->glyph;
    Glifo novo;
    novo.largura = static_cast<int>(glyph->bitmap.width);
    novo.altura = static_cast<int>(glyph->bitmap.rows);
    novo.bearingX = glyph->bitmap_left;
    novo.bearingY = glyph->bitmap_top;
    novo.advance = static_cast<int>(glyph->advance.x >> 6);

    if (novo.largura > 0 && novo.altura > 0) {
        SDL_Surface* surface = SDL_CreateRGBSurfaceWithFormat(0, novo.largura, novo.altura, 32, SDL_PIXELFORMAT_RGBA32);
        if (!surface) return nullptr;

        for (int y = 0; y < novo.altura; ++y) {
            auto* dst = reinterpret_cast<uint32_t*>(
                static_cast<uint8_t*>(surface->pixels) + y * surface->pitch);
            for (int x = 0; x < novo.largura; ++x) {
                const uint8_t alpha = glyph->bitmap.buffer[y * glyph->bitmap.pitch + x];
                dst[x] = SDL_MapRGBA(surface->format, 255, 255, 255, alpha);
            }
        }

        novo.textura = SDL_CreateTextureFromSurface(renderer_, surface);
        SDL_FreeSurface(surface);
        if (!novo.textura) return nullptr;
        SDL_SetTextureBlendMode(novo.textura, SDL_BLENDMODE_BLEND);
    }

    auto inserido = cache_.emplace(chave, novo);
    return &inserido.first->second;
}

int FonteLivre::larguraTexto(const std::string& texto, int tamanho) {
    int larguraAtual = 0;
    int larguraMax = 0;
    for (unsigned char ch : texto) {
        if (ch == '\n') {
            larguraMax = std::max(larguraMax, larguraAtual);
            larguraAtual = 0;
            continue;
        }
        const Glifo* glifo = carregarGlifo(ch, tamanho);
        larguraAtual += glifo ? glifo->advance : tamanho / 2;
    }
    return std::max(larguraMax, larguraAtual);
}

int FonteLivre::larguraCodigo(uint32_t codigo, int tamanho) {
    const Glifo* glifo = carregarGlifo(codigo, tamanho);
    return glifo ? std::max(glifo->advance, glifo->largura) : 0;
}

int FonteLivre::alturaLinha(int tamanho) const {
    return tamanho + tamanho / 3;
}

void FonteLivre::desenharTexto(const std::string& texto, int x, int y, int tamanho, SDL_Color corTexto, int espacamento) {
    int cursorX = x;
    int baseline = y + tamanho;

    for (unsigned char ch : texto) {
        if (ch == '\n') {
            cursorX = x;
            baseline += alturaLinha(tamanho);
            continue;
        }

        const Glifo* glifo = carregarGlifo(ch, tamanho);
        if (!glifo) continue;

        if (glifo->textura) {
            SDL_SetTextureColorMod(glifo->textura, corTexto.r, corTexto.g, corTexto.b);
            SDL_SetTextureAlphaMod(glifo->textura, corTexto.a);
            SDL_Rect dst{
                cursorX + glifo->bearingX,
                baseline - glifo->bearingY,
                glifo->largura,
                glifo->altura
            };
            SDL_RenderCopy(renderer_, glifo->textura, nullptr, &dst);
        }

        cursorX += glifo->advance + espacamento;
    }
}

void FonteLivre::desenharCodigo(uint32_t codigo, int x, int y, int tamanho, SDL_Color corTexto) {
    const Glifo* glifo = carregarGlifo(codigo, tamanho);
    if (!glifo || !glifo->textura) return;

    SDL_SetTextureColorMod(glifo->textura, corTexto.r, corTexto.g, corTexto.b);
    SDL_SetTextureAlphaMod(glifo->textura, corTexto.a);
    SDL_Rect dst{
        x + glifo->bearingX,
        y + tamanho - glifo->bearingY,
        glifo->largura,
        glifo->altura
    };
    SDL_RenderCopy(renderer_, glifo->textura, nullptr, &dst);
}

int JogoGrafico::executar() {
    if (!inicializar()) return 1;

    while (rodando_) {
        processarEventos();
        verificarBuscaIA();
        if (!iaPensando_ && !partidaEncerrada() && ladoDaIA(tabuleiro_.turno)) {
            iniciarBuscaIA();
        }
        renderizar();
    }

    finalizar();
    return 0;
}

bool JogoGrafico::inicializar() {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
        std::cerr << "Falha ao inicializar SDL2: " << SDL_GetError() << "\n";
        return false;
    }

    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    const SDL_Point tamanhoJanela = tamanhoJanelaInicial();

    janela_ = SDL_CreateWindow("Xadrez C++",
                               SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
                               tamanhoJanela.x, tamanhoJanela.y,
                               SDL_WINDOW_SHOWN);
    if (!janela_) {
        std::cerr << "Falha ao criar janela: " << SDL_GetError() << "\n";
        return false;
    }

    renderer_ = SDL_CreateRenderer(janela_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer_) {
        renderer_ = SDL_CreateRenderer(janela_, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!renderer_) {
        std::cerr << "Falha ao criar renderer: " << SDL_GetError() << "\n";
        return false;
    }

    SDL_SetRenderDrawBlendMode(renderer_, SDL_BLENDMODE_BLEND);
    if (SDL_RenderSetLogicalSize(renderer_, LARGURA_JANELA, ALTURA_JANELA) != 0) {
        std::cerr << "Falha ao ajustar escala da janela: " << SDL_GetError() << "\n";
        return false;
    }

    if (!fonteUI_.abrir(renderer_, FONTE_UI) &&
        !fonteUI_.abrir(renderer_, FONTE_UI_FALLBACK)) {
        std::cerr << "Nao foi possivel carregar a fonte da interface.\n";
        return false;
    }
    if (!fonteLegenda_.abrir(renderer_, FONTE_LEGENDA) &&
        !fonteLegenda_.abrir(renderer_, FONTE_LEGENDA_FALLBACK) &&
        !fonteLegenda_.abrir(renderer_, FONTE_UI_FALLBACK)) {
        std::cerr << "Nao foi possivel carregar a fonte da legenda.\n";
        return false;
    }
    if (!fontePecas_.abrir(renderer_, FONTE_PECAS)) {
        std::cerr << "Nao foi possivel carregar a fonte das pecas.\n";
        return false;
    }

    configIA_.profundidadeMaxima = 7;
    configIA_.tempoMaximoMs = 5000;

    iniciarNovoJogo();
    return true;
}

void JogoGrafico::finalizar() {
    if (buscaIA_.valid()) {
        buscaIA_.wait();
    }

    fontePecas_.fechar();
    fonteLegenda_.fechar();
    fonteUI_.fechar();

    if (renderer_) {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }
    if (janela_) {
        SDL_DestroyWindow(janela_);
        janela_ = nullptr;
    }

    SDL_Quit();
}

void JogoGrafico::iniciarNovoJogo() {
    ladoHumano_ = Cor::Branco;
    tabuleiro_.inicializar();
    ultimoMovimento_.reset();
    casaSelecionada_.reset();
    movimentosSelecionados_.clear();
    ultimoResultadoIA_ = ResultadoIA{};
    iaPensando_ = false;
    atualizarMovimentosLegais();
}

void JogoGrafico::trocarLadoHumano() {
    if (iaPensando_) return;
    iniciarNovoJogo();
}

void JogoGrafico::atualizarMovimentosLegais() {
    movimentosLegais_ = GeradorMovimentos::gerarMovimentosLegais(tabuleiro_);
    if (casaSelecionada_) {
        movimentosSelecionados_.clear();
        for (const auto& mov : movimentosLegais_) {
            if (mov.origem == *casaSelecionada_) movimentosSelecionados_.push_back(mov);
        }
        if (movimentosSelecionados_.empty()) casaSelecionada_.reset();
    }
}

void JogoGrafico::iniciarBuscaIA() {
    if (iaPensando_ || partidaEncerrada() || !ladoDaIA(tabuleiro_.turno)) return;

    iaPensando_ = true;
    Tabuleiro copia = tabuleiro_;
    IA::Config config = configIA_;

    buscaIA_ = std::async(std::launch::async, [copia, config]() mutable {
        IA ia(config);
        return ia.escolherMelhorMovimento(copia);
    });
}

void JogoGrafico::verificarBuscaIA() {
    if (!iaPensando_ || !buscaIA_.valid()) return;

    if (buscaIA_.wait_for(std::chrono::milliseconds(0)) != std::future_status::ready) return;

    iaPensando_ = false;
    ultimoResultadoIA_ = buscaIA_.get();
    if (ultimoResultadoIA_.melhorMovimento.valido()) {
        aplicarMovimento(ultimoResultadoIA_.melhorMovimento);
    } else {
        atualizarMovimentosLegais();
    }
}

void JogoGrafico::aplicarMovimento(const Movimento& mov) {
    tabuleiro_.historicoNotacao.push_back(tabuleiro_.movimentoParaNotacao(mov));
    tabuleiro_.fazerMovimento(mov);
    ultimoMovimento_ = mov;
    casaSelecionada_.reset();
    movimentosSelecionados_.clear();
    atualizarMovimentosLegais();
}

void JogoGrafico::processarEventos() {
    SDL_Event evento;
    while (SDL_PollEvent(&evento)) {
        if (evento.type == SDL_QUIT) {
            rodando_ = false;
        } else if (evento.type == SDL_MOUSEBUTTONDOWN && evento.button.button == SDL_BUTTON_LEFT) {
            processarClique(evento.button.x, evento.button.y);
        } else if (evento.type == SDL_KEYDOWN) {
            if (evento.key.keysym.sym == SDLK_r && !iaPensando_) {
                iniciarNovoJogo();
            }
        }
    }
}

void JogoGrafico::processarClique(int x, int y) {
    if (contemPonto(botaoNovoJogo_, x, y) && !iaPensando_) {
        iniciarNovoJogo();
        return;
    }
    if (contemPonto(botaoTrocarLado_, x, y) && !iaPensando_) {
        return;
    }

    if (iaPensando_ || partidaEncerrada() || tabuleiro_.turno != ladoHumano_) return;

    auto casaOpt = casaEmPonto(x, y);
    if (!casaOpt) {
        casaSelecionada_.reset();
        movimentosSelecionados_.clear();
        return;
    }

    const int indice = *casaOpt;
    const Peca& peca = tabuleiro_.casa(indice);

    if (casaSelecionada_) {
        std::vector<Movimento> candidatos;
        for (const auto& mov : movimentosSelecionados_) {
            if (mov.destino == indice) candidatos.push_back(mov);
        }

        if (!candidatos.empty()) {
            auto itRainha = std::find_if(candidatos.begin(), candidatos.end(), [](const Movimento& mov) {
                return mov.tipo == TipoMovimento::Promocao && mov.promocao == TipoPeca::Rainha;
            });
            aplicarMovimento(itRainha != candidatos.end() ? *itRainha : candidatos.front());
            return;
        }
    }

    if (!peca.vazia() && peca.cor == ladoHumano_ && peca.cor == tabuleiro_.turno) {
        casaSelecionada_ = indice;
        movimentosSelecionados_.clear();
        for (const auto& mov : movimentosLegais_) {
            if (mov.origem == indice) movimentosSelecionados_.push_back(mov);
        }
    } else {
        casaSelecionada_.reset();
        movimentosSelecionados_.clear();
    }
}

void JogoGrafico::renderizar() {
    SDL_RenderClear(renderer_);
    desenharFundo();
    desenharTabuleiro();
    desenharBarraLateral();
    SDL_RenderPresent(renderer_);
}

void JogoGrafico::desenharFundo() {
    gradienteVertical(renderer_, SDL_Rect{0, 0, LARGURA_JANELA, ALTURA_JANELA},
                      cor(20, 28, 38), cor(9, 14, 24));

    const SDL_Rect brilho{40, 32, 820, 820};
    gradienteVertical(renderer_, brilho, cor(34, 47, 64, 90), cor(14, 21, 31, 10));

    const SDL_Rect painel{846, 48, 474, 804};
    desenharSombra(renderer_, painel, 18, cor(0, 0, 0, 90));
    gradienteVertical(renderer_, painel, cor(25, 35, 46), cor(14, 20, 28));
    contornoRet(renderer_, painel, cor(92, 111, 123, 120));
}

SDL_Rect JogoGrafico::rectCasa(int indice) const {
    int linha = indiceParaLinha(indice);
    int coluna = indiceParaColuna(indice);
    if (ladoHumano_ == Cor::Preto) {
        linha = 7 - linha;
        coluna = 7 - coluna;
    }

    const int tamanhoCasa = rectTabuleiro_.w / 8;
    return SDL_Rect{
        rectTabuleiro_.x + coluna * tamanhoCasa,
        rectTabuleiro_.y + linha * tamanhoCasa,
        tamanhoCasa,
        tamanhoCasa
    };
}

std::optional<int> JogoGrafico::casaEmPonto(int x, int y) const {
    if (!contemPonto(rectTabuleiro_, x, y)) return std::nullopt;

    const int tamanhoCasa = rectTabuleiro_.w / 8;
    int colunaTela = (x - rectTabuleiro_.x) / tamanhoCasa;
    int linhaTela = (y - rectTabuleiro_.y) / tamanhoCasa;

    if (ladoHumano_ == Cor::Preto) {
        colunaTela = 7 - colunaTela;
        linhaTela = 7 - linhaTela;
    }

    return coordParaIndice(linhaTela, colunaTela);
}

void JogoGrafico::desenharTabuleiro() {
    const SDL_Rect moldura{
        rectTabuleiro_.x - 18,
        rectTabuleiro_.y - 18,
        rectTabuleiro_.w + 36,
        rectTabuleiro_.h + 36
    };

    desenharSombra(renderer_, moldura, 14, cor(0, 0, 0, 100));
    gradienteVertical(renderer_, moldura, cor(78, 63, 49), cor(49, 36, 28));
    contornoRet(renderer_, moldura, cor(185, 154, 105, 130));
    preencherRet(renderer_, rectTabuleiro_, cor(28, 33, 37));

    const SDL_Color casaClara = cor(230, 220, 198);
    const SDL_Color casaEscura = cor(110, 132, 101);
    const int tamanhoCasa = rectTabuleiro_.w / 8;

    for (int linha = 0; linha < 8; ++linha) {
        for (int coluna = 0; coluna < 8; ++coluna) {
            const int indice = coordParaIndice(linha, coluna);
            SDL_Rect rect = rectCasa(indice);
            const bool clara = ((linha + coluna) % 2 == 0);
            preencherRet(renderer_, rect, clara ? casaClara : casaEscura);

            SDL_Rect brilho{rect.x, rect.y, rect.w, rect.h / 2};
            preencherRet(renderer_, brilho, cor(255, 255, 255, clara ? 14 : 10));
        }
    }

    if (ultimoMovimento_) {
        preencherRet(renderer_, rectCasa(ultimoMovimento_->origem), cor(246, 200, 87, 90));
        preencherRet(renderer_, rectCasa(ultimoMovimento_->destino), cor(246, 200, 87, 120));
    }
    if (casaSelecionada_) {
        preencherRet(renderer_, rectCasa(*casaSelecionada_), cor(102, 183, 255, 90));
    }

    for (const auto& mov : movimentosSelecionados_) {
        SDL_Rect rect = rectCasa(mov.destino);
        const bool captura = (mov.tipo == TipoMovimento::EnPassant) || !tabuleiro_.casa(mov.destino).vazia();
        if (captura) {
            SDL_Rect aro{rect.x + 10, rect.y + 10, rect.w - 20, rect.h - 20};
            contornoRet(renderer_, aro, cor(217, 73, 73, 200));
            contornoRet(renderer_, SDL_Rect{aro.x + 1, aro.y + 1, aro.w - 2, aro.h - 2}, cor(255, 173, 173, 150));
        } else {
            circuloPreenchido(renderer_, rect.x + rect.w / 2, rect.y + rect.h / 2, rect.w / 8, cor(28, 43, 58, 140));
        }
    }

    for (int i = 0; i < 8; ++i) {
        const char arquivo = static_cast<char>((ladoHumano_ == Cor::Branco ? 'a' : 'h') + (ladoHumano_ == Cor::Branco ? i : -i));
        const char ranking = static_cast<char>((ladoHumano_ == Cor::Branco ? '8' : '1') + (ladoHumano_ == Cor::Branco ? -i : i));

        std::string textoArquivo(1, arquivo);
        std::string textoRank(1, ranking);

        fonteUI_.desenharTexto(textoArquivo,
                               rectTabuleiro_.x + i * tamanhoCasa + tamanhoCasa - 20,
                               rectTabuleiro_.y + rectTabuleiro_.h + 6,
                               16, cor(214, 205, 183));
        fonteUI_.desenharTexto(textoRank,
                               rectTabuleiro_.x - 18,
                               rectTabuleiro_.y + i * tamanhoCasa + 6,
                               16, cor(214, 205, 183));
    }

    for (int i = 0; i < 64; ++i) {
        const Peca& p = tabuleiro_.casa(i);
        if (p.vazia()) continue;

        const uint32_t codigo = codigoPeca(p);
        if (codigo == 0) continue;

        SDL_Rect rect = rectCasa(i);
        const int tamanho = rect.w - 12;
        const int largura = fontePecas_.larguraCodigo(codigo, tamanho);
        const int x = rect.x + (rect.w - largura) / 2;
        const int y = rect.y + 4;

        if (p.cor == Cor::Branco) {
            fontePecas_.desenharCodigo(codigo, x + 3, y + 4, tamanho, cor(18, 23, 30, 155));
            fontePecas_.desenharCodigo(codigo, x, y, tamanho, cor(246, 243, 232));
        } else {
            fontePecas_.desenharCodigo(codigo, x + 2, y + 4, tamanho, cor(230, 223, 207, 130));
            fontePecas_.desenharCodigo(codigo, x, y, tamanho, cor(24, 36, 50));
        }
    }
}

void JogoGrafico::desenharBotao(const SDL_Rect& rect, const std::string& rotulo, bool destaque) {
    gradienteVertical(renderer_, rect,
                      destaque ? cor(128, 164, 121) : cor(68, 83, 96),
                      destaque ? cor(84, 121, 78) : cor(42, 54, 68));
    contornoRet(renderer_, rect, destaque ? cor(207, 229, 180) : cor(118, 137, 150));

    const int largura = fonteUI_.larguraTexto(rotulo, 18);
    fonteUI_.desenharTexto(rotulo,
                           rect.x + (rect.w - largura) / 2,
                           rect.y + (rect.h - fonteUI_.alturaLinha(18)) / 2 + 2,
                           18,
                           cor(243, 241, 235));
}

std::string JogoGrafico::textoStatus() const {
    if (movimentosLegais_.empty()) {
        if (tabuleiro_.emXeque(tabuleiro_.turno)) {
            return "Xeque-mate: " + textoCor(tabuleiro_.turno == Cor::Branco ? Cor::Preto : Cor::Branco) + " vencem";
        }
        return "Afogamento";
    }

    if (iaPensando_) return "IA pensando...";

    std::string texto = "Turno: " + textoCor(tabuleiro_.turno);
    if (tabuleiro_.emXeque(tabuleiro_.turno)) texto += " em xeque";
    return texto;
}

std::string JogoGrafico::textoAvaliacao() const {
    if (ultimoResultadoIA_.profundidadeAtingida == 0) {
        return "IA pronta para jogar";
    }

    const int score = ultimoResultadoIA_.avaliacao;
    if (std::abs(score) > 90000) {
        const int mateEm = std::max(1, (100000 - std::abs(score) + 1) / 2);
        return score > 0 ? "IA ve mate em " + std::to_string(mateEm)
                         : "IA sob ataque de mate em " + std::to_string(mateEm);
    }

    return "Avaliacao IA: " + formatarCentipeoes(score);
}

bool JogoGrafico::partidaEncerrada() const {
    return movimentosLegais_.empty();
}

void JogoGrafico::desenharBarraLateral() {
    const int painelX = 872;
    const int tituloY = 82;

    fonteUI_.desenharTexto("Xadrez com IA", painelX, tituloY, 30, cor(243, 239, 229));
    fonteUI_.desenharTexto("Tabuleiro grafico, selecao por mouse", painelX, tituloY + 42, 16, cor(170, 186, 198));

    SDL_Rect faixaStatus{868, 152, 448, 92};
    gradienteVertical(renderer_, faixaStatus, cor(31, 49, 58), cor(21, 32, 42));
    contornoRet(renderer_, faixaStatus, cor(85, 108, 119));

    fonteUI_.desenharTexto(textoStatus(), 888, 172, 20, cor(247, 243, 235));
    fonteUI_.desenharTexto(textoAvaliacao(), 888, 204, 17, cor(199, 215, 194));

    const std::string infoIA =
        "Profundidade: " + std::to_string(ultimoResultadoIA_.profundidadeAtingida) +
        " | Nos: " + std::to_string(ultimoResultadoIA_.nosVisitados);
    fonteUI_.desenharTexto(infoIA, 888, 274, 16, cor(176, 192, 204));
    fonteUI_.desenharTexto("Tempo IA: " + std::to_string(ultimoResultadoIA_.tempoMs) + " ms", 888, 302, 16, cor(176, 192, 204));

    fonteUI_.desenharTexto("Voce joga com: Brancas", 888, 346, 18, cor(236, 226, 202));
    fonteUI_.desenharTexto("Pretas controladas pela IA forte", 888, 374, 15, cor(146, 164, 178));

    SDL_Rect secaoHistorico{868, 422, 448, 196};
    gradienteVertical(renderer_, secaoHistorico, cor(23, 31, 42), cor(16, 23, 31));
    contornoRet(renderer_, secaoHistorico, cor(78, 98, 112));
    fonteUI_.desenharTexto("Historico", 888, 438, 20, cor(243, 239, 229));

    const int linhasVisiveis = 7;
    int inicio = 0;
    const int totalLinhas = static_cast<int>((tabuleiro_.historicoNotacao.size() + 1) / 2);
    if (totalLinhas > linhasVisiveis) {
        inicio = totalLinhas - linhasVisiveis;
    }

    int y = 474;
    for (int linha = inicio; linha < totalLinhas; ++linha) {
        const size_t idxBranco = static_cast<size_t>(linha) * 2;
        std::string texto = std::to_string(linha + 1) + ". " + tabuleiro_.historicoNotacao[idxBranco];
        if (idxBranco + 1 < tabuleiro_.historicoNotacao.size()) {
            texto += "    " + tabuleiro_.historicoNotacao[idxBranco + 1];
        }
        fonteUI_.desenharTexto(texto, 888, y, 17, cor(209, 219, 226));
        y += 24;
    }

    SDL_Rect secaoAjuda{868, 632, 448, 214};
    gradienteVertical(renderer_, secaoAjuda, cor(24, 31, 38), cor(16, 22, 29));
    contornoRet(renderer_, secaoAjuda, cor(76, 95, 109));

    desenharBotao(botaoNovoJogo_, "Novo jogo", !iaPensando_);
    desenharBotao(botaoTrocarLado_, "Pretas: IA", false);

    fonteUI_.desenharTexto("Como jogar", 888, 712, 20, cor(242, 238, 229));
    fonteUI_.desenharTexto("1. Clique em uma peca sua", 888, 740, 16, cor(196, 209, 219));
    fonteUI_.desenharTexto("2. Clique na casa destacada", 888, 764, 16, cor(196, 209, 219));
    fonteUI_.desenharTexto("3. A IA responde sozinha", 888, 788, 16, cor(196, 209, 219));

    SDL_Rect faixaLegenda{888, 812, 408, 26};
    const std::string autoria = "Luiz Tiago Wilcke";
    const int tamanhoAutoria = 24;
    const int larguraAutoria = fonteLegenda_.larguraTexto(autoria, tamanhoAutoria);
    fonteLegenda_.desenharTexto(autoria,
                                faixaLegenda.x + (faixaLegenda.w - larguraAutoria) / 2,
                                faixaLegenda.y,
                                tamanhoAutoria,
                                cor(214, 194, 145),
                                1);
}
