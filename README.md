<p align="center">
  <img src="docs/pacman-mapa.svg" width="640">
</p>

# Navegação autônoma no cenário Pacman — Edubot

Robô que explora sozinho o labirinto Pacman do simulador Edubot, sem mapa prévio e sem caminho programado, passando por todas as células alcançáveis. Trabalho de **Introdução à Engenharia de Computação (ECP99002)** — Engenharia de Computação, UFRGS.

**Grupo:** Arthur Schneid Eich · Felipe Worst Milan · Gabriel Machado Pozza · Lucas Pitana Rocha · Mateus Garcia Dornelles

## Estratégia

O mapa é dividido em células de 40 cm, a largura dos corredores do Pacman. Cada célula visitada conta como um ponto coletado. O robô começa sem conhecer o mapa e monta a própria memória durante o percurso, lendo as paredes com os sonares.

| Modo | Quando | O que faz |
|---|---|---|
| A — busca em profundidade (DFS) | existe vizinha livre e não visitada | avança para ela, na ordem frente > esquerda > direita |
| B — busca em largura (BFS) | beco: nenhuma vizinha nova | procura no mapa montado a célula não visitada mais próxima e dá o primeiro passo até ela |

A execução termina quando a BFS não encontra mais nenhuma célula alcançável sem visita.

## Controle de movimento

- A cada célula, o robô mira no centro exato (x, y) da célula seguinte, o que corrige o desvio lateral.
- Depois de cada giro, o ângulo é conferido e ajustado ao valor exato da direção.
- O movimento para ao chegar, ao passar do alvo, com parede colada à frente, com bumper acionado ou após 5 s.
- Se um giro trava por contato com a parede, o robô recua ou avança um pouco e tenta de novo.

## Parâmetros

| Constante | Valor | Significado |
|---|---|---|
| `CELULA` | 0,4 m | tamanho da célula |
| `LIMITE` | 0,25 m | sonar abaixo disso: parede colada |
| `VELOCIDADE` | 0,2 | 20% da velocidade máxima |
| `SONAR_ESQ` / `SONAR_FRENTE` / `SONAR_DIR` | 0 / 3 / 6 | no simulador, o sonar 0 é o da esquerda e o 6 o da direita |

## Resultado

O robô percorre o labirinto central e a área aberta da esquerda. A área aberta da direita é inalcançável a partir do ponto inicial: a parede em x = 650 fecha todas as passagens daquele lado. Na grade extraída do `Pacman.map`, o algoritmo cobre as 188 células alcançáveis.

## No simulador

A linha cinza é o caminho percorrido pelo robô.

| Início | Meio da exploração | Saindo pelo túnel |
|:---:|:---:|:---:|
| <img src="docs/simulador-1.png" width="280"> | <img src="docs/simulador-2.png" width="280"> | <img src="docs/simulador-3.png" width="280"> |

## Como executar

1. Baixe a [Edubot IDE](https://github.com/Edubot2020/ide) e abra com `java -jar EdubotIDE-1.0-complete.jar`.
2. Em **Edubot → Simulator**, carregue a pasta `Maps`, escolha o mapa **Pacman** e clique em **Start simulation**.
3. Em **File → New Project**, crie um projeto e substitua o `Main.cpp` pelo deste repositório. A pasta `libs/` com a `EdubotLib` é criada pela própria IDE.
4. Clique em **Build** e depois em **Run**.

## Arquivos

- `Main.cpp` — código do robô
- `docs/relatorio.pdf` — estratégia, fluxograma e capturas do simulador
- `docs/fluxograma.drawio` — fluxograma editável ([diagrams.net](https://app.diagrams.net))
- `docs/pacman-mapa.svg` — células alcançáveis do mapa Pacman
- `docs/simulador-1.png` a `docs/simulador-3.png` — capturas do robô no simulador
