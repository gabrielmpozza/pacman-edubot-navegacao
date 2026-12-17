/*
 * edubot - navegacao autonoma no cenario pacman
 *
 * estrategia hibrida (dfs + bfs):
 *  - o mapa e dividido em celulas de 40 cm, a largura dos corredores do pacman
 *  - cada celula visitada vale 1 ponto coletado
 *  - o robo monta o proprio mapa durante o percurso, lendo as paredes com os sonares
 *  - modo a (dfs): vai para uma vizinha livre e nao visitada (frente > esquerda > direita)
 *  - modo b (bfs): sem vizinha nova, procura no mapa a celula nao visitada mais proxima
 *    e da o primeiro passo em direcao a ela
 *  - termina quando nao sobra nenhuma celula alcancavel sem visita
 */

#include <cmath>
#include "libs/EdubotLib.hpp"

// ---------------------------------------------------------------------------
// configuracoes
// ---------------------------------------------------------------------------
#define SONAR_ESQ    0       // no simulador o sonar 0 aponta para a esquerda
#define SONAR_FRENTE 3
#define SONAR_DIR    6       // no simulador o sonar 6 aponta para a direita

#define TAM    30            // a memoria e uma matriz de 30 x 30 celulas
#define OFFSET 15            // a celula inicial (0,0) fica guardada em [15][15], evitando indice negativo

#define CELULA     0.4       // tamanho da celula em metros
#define LIMITE     0.25      // sonar abaixo disso: parede colada naquele lado
#define VELOCIDADE 0.2       // 20% da velocidade maxima: corredor apertado pede devagar
#define PI         3.14159265358979

// ---------------------------------------------------------------------------
// estado do robo
// ---------------------------------------------------------------------------
EdubotLib *edubotLib = new EdubotLib();
int direcao = 1;             // 0=norte, 1=leste, 2=sul, 3=oeste. o robo nasce virado para o leste

bool visitado[TAM][TAM] = {false};      // true: celula ja visitada (ponto coletado)
bool aberto[TAM][TAM][4] = {false};     // aberto[linha][coluna][direcao] = true: da para passar por essa porta

// quanto a coluna e a linha mudam ao andar uma celula em cada direcao
//                n   l   s   o
int dCol[4] = {  0,  1,  0, -1 };
int dLin[4] = {  1,  0, -1,  0 };

// ---------------------------------------------------------------------------
// movimento
// ---------------------------------------------------------------------------

// devolve true se algum dos 4 bumpers estiver encostando em algo
bool encostou(){
    for (int i = 0; i < 4; i++) {
        if (edubotLib->getBumper(i)) {
            return true;
        }
    }
    return false;
}

// gira ate o theta chegar no angulo alvo (em graus).
// se o giro travar porque o robo esta encostado, da um passinho e tenta de novo
void girarAte(double alvo){
    for (int tentativa = 0; tentativa < 6; tentativa++) {
        double erro = alvo - edubotLib->getTheta();

        // leva o erro para o intervalo de -180 a 180: sempre gira pelo caminho mais curto
        while (erro > 180)  erro -= 360;
        while (erro < -180) erro += 360;

        if (fabs(erro) <= 1) {
            return;                                // erro de ate 1 grau: alinhado
        }

        if (tentativa > 0) {
            // o giro anterior nao completou: o robo esta encostado.
            // tentativas impares recuam e pares avancam um pouco para desencalhar
            double v = (tentativa % 2 == 1) ? -0.15 : 0.15;
            edubotLib->move(v);
            edubotLib->sleepMilliseconds(250);
            edubotLib->stop();
            edubotLib->sleepMilliseconds(300);
        }

        edubotLib->rotate(-erro);                  // no simulador, rotate(-x) aumenta o theta em x
        edubotLib->sleepMilliseconds(1500);        // o rotate nao espera o giro terminar
    }
}

// alinha o robo no angulo exato da direcao atual, para o erro dos giros nao acumular
void corrigirAngulo(){
    girarAte((450 - direcao * 90) % 360);          // norte=90, leste=0, sul=270, oeste=180
}

// anda ate o centro da proxima celula na direcao atual.
// mira no ponto exato (x e y), corrigindo tambem o desvio lateral a cada celula
void andarUmaCelula(){
    double x = edubotLib->getX();
    double y = edubotLib->getY();

    // centro da celula onde o robo esta
    double cx = round(x / CELULA) * CELULA;
    double cy = round(y / CELULA) * CELULA;

    // centro da proxima celula, um passo na direcao atual
    double tx = cx + dCol[direcao] * CELULA;
    double ty = cy + dLin[direcao] * CELULA;

    // aponta direto para o alvo: um ajuste de poucos graus que desfaz o desvio lateral
    double angulo = atan2(ty - y, tx - x) * 180.0 / PI;   // leste=0, norte=90
    if (angulo < 0) angulo += 360;
    girarAte(angulo);

    edubotLib->move(VELOCIDADE);                   // o move nao para sozinho: precisa do stop

    double melhor = 1e9;                           // menor distancia ate o alvo ja vista
    int    tempo  = 0;
    while (true) {
        double dx = tx - edubotLib->getX();
        double dy = ty - edubotLib->getY();
        double falta = sqrt(dx*dx + dy*dy);        // distancia que falta (pitagoras)

        if (falta < 0.02) break;                   // freia 2 cm antes: a inercia completa o resto
        if (falta > melhor + 0.01) break;          // a distancia voltou a crescer: passou do alvo
        if (edubotLib->getSonar(SONAR_FRENTE) < 0.03) break;   // parede colada na frente
        if (encostou()) break;                     // bumper acionado
        if (tempo > 5000) break;                   // limite de 5 s: nunca fica preso para sempre

        if (falta < melhor) melhor = falta;
        edubotLib->sleepMilliseconds(10);          // checa a cada 10 ms
        tempo += 10;
    }

    edubotLib->stop();
    edubotLib->sleepMilliseconds(500);             // espera parar de fato antes de ler os sonares

    // se encostou, recua um pouco para ter espaco de girar (a folga e de so 2 cm)
    if (encostou()) {
        edubotLib->move(-0.15);
        edubotLib->sleepMilliseconds(200);
        edubotLib->stop();
        edubotLib->sleepMilliseconds(300);
    }

    corrigirAngulo();                              // volta para o angulo exato da direcao
}

void virarEsquerda(){
    edubotLib->rotate(-90);                        // negativo: esquerda
    edubotLib->sleepMilliseconds(2000);
    direcao = (direcao + 3) % 4;                   // na roda n-l-s-o, esquerda = voltar uma casa
    corrigirAngulo();                              // confere se o giro completou e desencalha se travou
}

void virarDireita(){
    edubotLib->rotate(90);                         // positivo: direita
    edubotLib->sleepMilliseconds(2000);
    direcao = (direcao + 1) % 4;                   // na roda n-l-s-o, direita = avancar uma casa
    corrigirAngulo();
}

// gira ate ficar virado para a direcao alvo do mapa, com o menor numero de giros
void virarPara(int alvo){
    int diferenca = (alvo - direcao + 4) % 4;      // quantas casas de distancia na roda, sentido horario
    if (diferenca == 1) {
        virarDireita();
    } else if (diferenca == 3) {
        virarEsquerda();
    } else if (diferenca == 2) {
        virarDireita();                            // meia-volta: duas direitas
        virarDireita();
    }
    // diferenca 0: ja esta virado para o alvo
}

// ---------------------------------------------------------------------------
// sensores e posicao
// ---------------------------------------------------------------------------

// true se tem parede colada no lado para onde esse sonar aponta
bool temParede(int sonar){
    return edubotLib->getSonar(sonar) < LIMITE;
}

// converte a posicao em metros para o indice na matriz (arredonda para a celula mais proxima)
int colunaAtual(){
    return round(edubotLib->getX() / CELULA) + OFFSET;
}

int linhaAtual(){
    return round(edubotLib->getY() / CELULA) + OFFSET;
}

// true se a celula (l,c) esta dentro da matriz
bool dentro(int l, int c){
    return l >= 0 && l < TAM && c >= 0 && c < TAM;
}

// ---------------------------------------------------------------------------
// mapa (memoria do robo)
// ---------------------------------------------------------------------------

// vale a pena ir para esse lado? so se nao tem parede e a vizinha ainda nao foi visitada.
// recebe a direcao do mapa (n, l, s, o) e o sonar do robo que olha para la
bool podeIr(int dirAbs, int sonar){
    if (temParede(sonar)) {
        return false;
    }
    int c = colunaAtual() + dCol[dirAbs];          // celula vizinha nessa direcao
    int l = linhaAtual()  + dLin[dirAbs];
    if (!dentro(l, c)) {
        return false;
    }
    return !visitado[l][c];
}

// marca ou desmarca a passagem entre a celula atual e a vizinha.
// anota nos dois lados: o leste de uma celula e o oeste da vizinha
void marcarPorta(int dirAbs, bool valor){
    int l  = linhaAtual();
    int c  = colunaAtual();
    int lv = l + dLin[dirAbs];
    int cv = c + dCol[dirAbs];
    if (!dentro(lv, cv)) {
        return;
    }
    aberto[l][c][dirAbs] = valor;                  // porta vista da celula atual
    aberto[lv][cv][(dirAbs + 2) % 4] = valor;      // a mesma porta vista da vizinha (direcao oposta)
}

// se o sonar ve passagem livre, anota a porta como aberta no mapa
void anotarPorta(int dirAbs, int sonar){
    if (!temParede(sonar)) {
        marcarPorta(dirAbs, true);
    }
}

// ---------------------------------------------------------------------------
// modo b: busca em largura (bfs)
// espalha uma "onda" a partir do robo, passando so por portas ja anotadas como abertas.
// como a onda cresce de 1 em 1, a primeira celula nao visitada que ela encontra e a mais proxima.
// devolve a direcao do primeiro passo ate ela, ou -1 se nao sobrou nenhuma
// ---------------------------------------------------------------------------
int bfsPrimeiroPasso(){
    int  primeiroPasso[TAM][TAM];        // primeiro passo do robo para chegar em cada celula
    bool alcancada[TAM][TAM] = {false};  // true: a onda ja passou por aqui

    // fila: quem entra primeiro sai primeiro, o que mantem a onda em ordem de distancia
    int filaL[TAM * TAM];
    int filaC[TAM * TAM];
    int inicio = 0;                      // posicao de quem sai
    int fim    = 0;                      // posicao onde entra o proximo

    // a onda comeca na celula do robo
    int l0 = linhaAtual();
    int c0 = colunaAtual();
    alcancada[l0][c0] = true;
    filaL[fim] = l0;
    filaC[fim] = c0;
    fim++;

    while (inicio < fim) {
        int l = filaL[inicio];
        int c = filaC[inicio];
        inicio++;

        if (!visitado[l][c]) {
            return primeiroPasso[l][c];  // primeira celula nova encontrada: a mais proxima
        }

        // espalha a onda pelas 4 portas da celula
        for (int d = 0; d < 4; d++) {
            if (!aberto[l][c][d]) {
                continue;                // porta fechada ou desconhecida
            }
            int nl = l + dLin[d];
            int nc = c + dCol[d];
            if (!dentro(nl, nc) || alcancada[nl][nc]) {
                continue;                // fora da matriz ou a onda ja passou
            }

            alcancada[nl][nc] = true;

            // vizinhas do robo: o primeiro passo e a propria direcao d.
            // demais celulas: herdam o primeiro passo de quem as alcancou
            if (l == l0 && c == c0) {
                primeiroPasso[nl][nc] = d;
            } else {
                primeiroPasso[nl][nc] = primeiroPasso[l][c];
            }

            filaL[fim] = nl;
            filaC[fim] = nc;
            fim++;
        }
    }

    return -1;                           // a onda acabou sem achar celula nova: exploracao completa
}

// ---------------------------------------------------------------------------
// programa principal
// ---------------------------------------------------------------------------
int main(){

    if (edubotLib->connect()) {

        edubotLib->sleepMilliseconds(500);         // sem essa espera os sonares comecam valendo 0

        while (true) {
            int l = linhaAtual();
            int c = colunaAtual();

            // 1. coleta o ponto da celula atual
            visitado[l][c] = true;

            // 2. traduz frente, esquerda e direita do robo para direcoes do mapa
            int frente = direcao;
            int esq    = (direcao + 3) % 4;
            int dir    = (direcao + 1) % 4;

            // 3. anota no mapa as passagens que os sonares estao vendo
            anotarPorta(frente, SONAR_FRENTE);
            anotarPorta(esq,    SONAR_ESQ);
            anotarPorta(dir,    SONAR_DIR);

            // 4. modo a (dfs): frente > esquerda > direita, so para celulas novas.
            //    frente primeiro porque cada giro gasta tempo e acumula erro
            if (podeIr(frente, SONAR_FRENTE)) {
                andarUmaCelula();
            } else if (podeIr(esq, SONAR_ESQ)) {
                virarEsquerda();
                andarUmaCelula();
            } else if (podeIr(dir, SONAR_DIR)) {
                virarDireita();
                andarUmaCelula();
            } else {
                // 5. modo b (bfs): sem vizinha nova, da um passo em direcao a celula nova mais proxima
                int d = bfsPrimeiroPasso();
                if (d == -1) {
                    break;                         // nada mais para explorar: fim
                }
                virarPara(d);

                // o sonar confirma a passagem antes de andar.
                // se o mapa estava errado, corrige a anotacao e replaneja na proxima volta
                if (temParede(SONAR_FRENTE)) {
                    marcarPorta(d, false);
                    continue;
                }
                andarUmaCelula();
            }
        }

        edubotLib->disconnect();                   // sempre desconectar no final
    }

    return 0;
}