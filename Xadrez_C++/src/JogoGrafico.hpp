#pragma once

#include <future>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>
#include <SDL2/SDL.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include "IA.hpp"

class FonteLivre {
public:
    FonteLivre() = default;
    ~FonteLivre();

    bool abrir(SDL_Renderer* renderer, const std::string& caminhoFonte);
    void fechar();

    int larguraTexto(const std::string& texto, int tamanho);
    int larguraCodigo(uint32_t codigo, int tamanho);
    int alturaLinha(int tamanho) const;
    void desenharTexto(const std::string& texto, int x, int y, int tamanho, SDL_Color cor, int espacamento = 0);
    void desenharCodigo(uint32_t codigo, int x, int y, int tamanho, SDL_Color cor);

private:
    struct ChaveGlifo {
        uint32_t codigo = 0;
        int tamanho = 0;

        bool operator==(const ChaveGlifo& outra) const {
            return codigo == outra.codigo && tamanho == outra.tamanho;
        }
    };

    struct HashGlifo {
        size_t operator()(const ChaveGlifo& chave) const;
    };

    struct Glifo {
        SDL_Texture* textura = nullptr;
        int largura = 0;
        int altura = 0;
        int bearingX = 0;
        int bearingY = 0;
        int advance = 0;
    };

    const Glifo* carregarGlifo(uint32_t codigo, int tamanho);

    SDL_Renderer* renderer_ = nullptr;
    FT_Library biblioteca_ = nullptr;
    FT_Face face_ = nullptr;
    std::unordered_map<ChaveGlifo, Glifo, HashGlifo> cache_;
};

class JogoGrafico {
public:
    int executar();

private:
    bool inicializar();
    void finalizar();
    void iniciarNovoJogo();
    void trocarLadoHumano();
    void atualizarMovimentosLegais();
    void iniciarBuscaIA();
    void verificarBuscaIA();
    void aplicarMovimento(const Movimento& mov);
    void processarEventos();
    void processarClique(int x, int y);
    void renderizar();
    void desenharFundo();
    void desenharTabuleiro();
    void desenharBarraLateral();
    void desenharBotao(const SDL_Rect& rect, const std::string& rotulo, bool destaque = false);
    SDL_Rect rectCasa(int indice) const;
    std::optional<int> casaEmPonto(int x, int y) const;
    std::string textoStatus() const;
    std::string textoAvaliacao() const;
    bool partidaEncerrada() const;
    bool ladoDaIA(Cor cor) const { return cor == Cor::Preto; }

    SDL_Window* janela_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    FonteLivre fonteUI_;
    FonteLivre fonteLegenda_;
    FonteLivre fontePecas_;

    Tabuleiro tabuleiro_;
    IA::Config configIA_;
    std::future<ResultadoIA> buscaIA_;
    bool iaPensando_ = false;
    bool rodando_ = true;
    ResultadoIA ultimoResultadoIA_{};
    Cor ladoHumano_ = Cor::Branco;
    std::vector<Movimento> movimentosLegais_;
    std::vector<Movimento> movimentosSelecionados_;
    std::optional<int> casaSelecionada_;
    std::optional<Movimento> ultimoMovimento_;

    SDL_Rect rectTabuleiro_{56, 66, 768, 768};
    SDL_Rect botaoNovoJogo_{872, 650, 220, 54};
    SDL_Rect botaoTrocarLado_{1108, 650, 220, 54};
};
