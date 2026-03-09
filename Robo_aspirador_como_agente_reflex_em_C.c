#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

// limpa o buffer após usar o scanf()
void flush_stdin()
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF)
        ;
}

// Nessa atividades farei um robo aspirador (agente flex)

// Um agente flex é um robô que decide ações baseadas no que percebe no momento atual(Percepção->Regra->Ação).

/*
Em regras regimos seu comportamento hierárquico.

1- limpa se estiver sujo(aqui temos a percepção da célula atual)

2- move para uma célula vizinha(N,S,L,O) suja , caso essa esteja limpa

3- se não houver sujeira vísivel segue em zig-zag

4- caso tudo falhe(else) tentar movimento alternativo

*/

// S é convertido para "." internamente; o robô aparece como R apenas na visualização.

// Esse struct será usado para guardar a posição do robo
//  r(linha) e c(coluna).
typedef struct
{
    int r, c;
} Ponto;

// O enum cria as ações do agente e dá a cada uma um número(nesse caso indo de 0 a 5).
// Basicamente uma coleção de elementos(torna o programa mais legível).
// criar "typedef enum" para renomear as Acao, possibilitando escrever menos e referenciar de forma mais fácil
typedef enum
{
    LIMPAR,
    MOVER_N,
    MOVER_S,
    MOVER_L,
    MOVER_O,
    FICAR
} Acao;

// criando uma estrutura de buffer circular para armazenar ações.
typedef struct
{
    Acao *v;
    int cap, ini, sz;

} Log;

// Temos o mapa onde N(são linhas), M(colunas),T(Limite de passos),char **g,Ponto S; int sujeira_total}
typedef struct
{
    int N, M, T;
    char **g;
    Ponto S;
    int sujeira_total;
} Mapa;

// leitura de N,M,T:
Mapa ler_NMT()
{
    Mapa mapa;

    int loop = 1;
    while (loop)
    {
        // instruções para N,M e T.
        printf("\nDigite N(quantas linhas), M(quantas colunas) e T(limite de passos), respectivamente:\n");

        // conferir se houve 3 entradas
        if (scanf("%d %d %d", &mapa.N, &mapa.M, &mapa.T) == 3)
        {
            if (mapa.N > 0 && mapa.M > 0 && mapa.T >= 0)
            {
                loop = 0;
            }
        }
        else
        {
            printf("\nN , M ou T não foi preenchido\n\n");
        }
        flush_stdin();
    }

    return mapa;
}

// Alocação dinâmica
Mapa alocar_memoria(Mapa mapa)
{
    // alocando a matriz dinamicamente , o vetor de ponteiros(N linhas)

    mapa.g = (char **)malloc(mapa.N * sizeof(char *));

    // confirmar que o espaço foi alocado corretamente
    if (mapa.g == NULL)
    {
        printf("Erro ao alocar memoria para as linhas!\n\n");
        exit(1);
    }

    // alocando o espaço para cada caractere + 2 (já que vou usar fgets preciso de 1 espaço a mais para o \n e outro para \0)
    for (int i = 0; i < mapa.N; i++)
    {
        mapa.g[i] = (char *)malloc((mapa.M + 2) * sizeof(char));
        if (mapa.g[i] == NULL)
        {
            printf("Erro ao alocar memoria para a colunas na linha %d\n\n", i);
        }
    }

    printf("Memoria alocada com sucesso\n\n");

    return mapa;
}

// função contendo desalocação da memoria após o uso
void desalocar_memoria_mapa(Mapa mapa)
{

    // confirmar se o mapa.g não está nulo antes de qualquer coisa
    if (mapa.g != NULL)
    {
        // desalocar a memoria de linha por linha com um for loop
        for (int i = 0; i < mapa.N; i++)
        {
            free(mapa.g[i]);
        }
        free(mapa.g);
        printf("Memoria desalocada com sucesso\n\n");
    }
}

// validar tamanho da linha e se o que contem nela é válido
int linha_valida(char *linha, int M)
{
    // variavel contendo o tamanho da linha
    int tamanho_linha = strlen(linha);

    if (tamanho_linha > 0 && linha[tamanho_linha - 1] == '\n')
    {

        // aqui trocamos o \n por \0 dentro da vetor linha,diminuindo o fim da string uma casa antes
        linha[tamanho_linha - 1] = '\0';

        // tamanho linha reduz em 1 para poder trazer a lógica de confirmação de caracteres
        tamanho_linha--;
    }

    // validar se o tamanho da linha é igual ao número de colunas
    if (tamanho_linha != M)
    {
        return 0;
    }

    // validar se linha contém apenas os carácteres permitidos
    for (int i = 0; i < M; i++)
    {
        // criando uma variavel para segurar o valor de cada caractere em cada iteração
        char c = linha[i];

        if (c != '.' && c != '*' && c != '#' && c != 'S')
        {
            return 0;
        }
    }

    return 1;
}

// essa função deve ler as instruções do usuário e preencher cada linha
Mapa leitura_mapa(Mapa mapa)
{
    int S_definido = 0;
    mapa.sujeira_total = 0;

    printf("\nAgora preencha cada linha do mapa (%d linhas x %d colunas).\n", mapa.N, mapa.M);
    printf("Use: . (limpo), * (sujo), # (obstaculo) e S (inicio).\n");

    // loop for para preencher e validar o mapa
    for (int i = 0; i < mapa.N; i++)
    {
        int valida = 0;

        while (!valida)
        {
            // imprime em qual linha estamos
            printf("linha[%d] : ", i + 1);

            // vamos usar o fgets para pegar input de string
            if (fgets(mapa.g[i], mapa.M + 2, stdin) != NULL)
            {
                if (linha_valida(mapa.g[i], mapa.M))
                {
                    valida = 1;
                }
                else
                {
                    printf("A linha deve ter %d caracteres,exatamente, e usar apenas os simbolos permitidos.\n", mapa.M);
                }
            }
        }

        // agora que já validamos a linha vamos cuidar das posição do robo e do contador de sujeira
        for (int j = 0; j < mapa.M; j++)
        {

            // confere se na posição atual foi inserido uma sujeira e incrementa a váriavel sujeira total
            if (mapa.g[i][j] == '*')
            {
                mapa.sujeira_total++;
            }
            // confere se foi dado um S como ponto inicial para o robo e se for o troca por um .
            else if (mapa.g[i][j] == 'S')
            {
                // passo a posiçao da linha como i(linha atual) e posição da coluna para j(coluna atual)
                mapa.S.r = i;
                mapa.S.c = j;
                // trocamos o S por .
                mapa.g[i][j] = '.';
                // agora trocamos o S_definido para verdadeiro
                S_definido = 1;
            }
        }
    }

    // agora vamos cuidar do caso onde o usuário não definiu o S
    if (!S_definido)
    {
        printf("O 'S' não foi definido!");
        int primeiro_ponto_encontrado;

        // agora precisamos de um loop para checar casa por casa até encontrar o ponto ou chegar na posição (0,0)
        for (int i = 0; i < mapa.N && !primeiro_ponto_encontrado; i++)
        {

            for (int j = 0; j < mapa.M && !primeiro_ponto_encontrado; j++)
            {
                // agora podemos definir a posição atual do robo no primeiro lugar que encontrarmos
                if (mapa.g[i][j] == '.')
                {
                    mapa.S.r = i;
                    mapa.S.c = j;
                    // depois de definir a posição do robo trocamos a variavel primeiro ponto encontrado para verdadeiro
                    primeiro_ponto_encontrado = 1;
                }
            }
        }

        // agora caso todos ou outros pontos estiverem sujos , ocupados ou sem alcance temos que forçar um fallback , fazendo o ponto (0,0) ser o inicial
        if (!primeiro_ponto_encontrado)
        {
            mapa.S.r = 0;
            mapa.S.c = 0;
            mapa.g[0][0] = '.';
        }
        // imprimir na tela quais posições foram usadas
        printf("Posição inicial -> (%d,%d)", mapa.S.r, mapa.S.c);
    }
    return mapa;
}

// agora que a construção do mapa funciona podemos começar as funções utilitárias do código

int dentro(Mapa mapa, Ponto ponto)
{
    // vamos conferir se o robo está dentro dos limites da grade e retornar 1 ou 0
    // return vai retornar 1 caso todas as expreções estiverem corretas ao mesmo tempo
    // c trata comparações como inteiros então essa comparação inteira retorna 1 se for verdadeira e 0 se for falsa
    return (ponto.r >= 0 && ponto.r < mapa.N && ponto.c >= 0 && ponto.c < mapa.M);
}

int eh_sujo(Mapa mapa, Ponto ponto)
{

    // confere se a posição está dentro do mapa
    if (dentro(mapa, ponto))
    {
        // se estiver dentro do mapa e ela for '*' então retorna 1
        return (mapa.g[ponto.r][ponto.c] == '*');
    }
    // se não estiver dentro do mapa nem adianta ver se é ou não suja
    return 0;
}

int eh_bloqueio(Mapa mapa, Ponto ponto)
{

    // confere se a posição está fora do mapa , se estiver ou se for bloqueio retorna 1
    if (!dentro(mapa, ponto))
    {
        return (1);
    }
    // não preciso fazer um return 0 ou uma outra condição para pegar outro caso
    // esse return é uma condição
    return (mapa.g[ponto.r][ponto.c] == '#');
}

Acao decide_reflex(Mapa mapa, Ponto ponto, char *motivo)
{

    // aqui temos a movimentação do robo onde mudamos a grade com base que o ponto inicial (0,0) começa no canto superior esquerdo
    // a grade parece com pygames
    Ponto norte = {ponto.r - 1, ponto.c};
    Ponto sul = {ponto.r + 1, ponto.c};
    Ponto leste = {ponto.r, ponto.c + 1};
    Ponto oeste = {ponto.r, ponto.c - 1};

    // Regra 1
    // aplicando regra 1 -> se tiver sujo limpe
    if (eh_sujo(mapa, ponto))
    {
        // uso do sprintf para armazenar no buffer
        sprintf(motivo, "Regra 1: local atual (%d,%d) suja.", ponto.r, ponto.c);
        // e retornamos limpar(que é um enum na posição 0)
        return LIMPAR;
    }

    // Regra 2
    // agora vamos aplicar a regra 2: conferir se algum vizinho está sujo(ordem:norte,sul,leste,oeste)
    // escolhido usar usar if() sucessivos ao invés de ifelse aninhados por maior facilidade de leiura

    // o uso de !eh_bloqueio() é redundante
    if (eh_sujo(mapa, norte))
    {
        sprintf(motivo, "Regra 2: local ao Norte esta sujo.");
        return MOVER_N;
    }

    if (eh_sujo(mapa, sul))
    {
        sprintf(motivo, "Regra 2: local ao Sul esta sujo.");
        return MOVER_S;
    }

    if (eh_sujo(mapa, leste))
    {
        sprintf(motivo, "Regra 2: local ao Leste esta sujo.");
        return MOVER_L;
    }

    if (eh_sujo(mapa, oeste))
    {
        sprintf(motivo, "Regra 2: local ao Oeste esta sujo.");
        return MOVER_O;
    }

    // Regra 3
    // Varredura zig-zag

    // devemos conferir se a coluna é par ou impar e mover conforme isso
    // se for par
    if (ponto.c % 2 == 0)
    {
        // essa ! no começo significa um "se nao" e é igual sintaxicamente a um if(eh_bloqueio == 0)
        // se for par vai leste, se estiver bloqueada vai sul e se bloquear mais uma vez vai oeste
        if (!eh_bloqueio(mapa, leste))
        {
            sprintf(motivo, "Regra 3(zig-zag):  Movendo em direcao ao Leste em uma coluna par.");
            return MOVER_L;
        }
        if (!eh_bloqueio(mapa, sul))
        {
            sprintf(motivo, "Regra 3(zig-zag):  v em direcao ao Sul em uma coluna par.");
            return MOVER_S;
        }
        if (!eh_bloqueio(mapa, oeste))
        {
            sprintf(motivo, "Regra 3(zig-zag):  Movendo em direcao ao Oeste em uma coluna par.");
            return MOVER_O;
        }
    }
    else // se for impar
    {
        if (!eh_bloqueio(mapa, oeste))
        {
            sprintf(motivo, "Regra 3(zig-zag):  Movendo em direcao ao Oeste em uma coluna impar.");
            return MOVER_O;
        }
        if (!eh_bloqueio(mapa, sul))
        {
            sprintf(motivo, "Regra 3(zig-zag):  Movendo em direcao ao Sul em uma coluna impar.");
            return MOVER_S;
        }
        if (!eh_bloqueio(mapa, leste))
        {
            sprintf(motivo, "Regra 3(zig-zag):  Movendo em direcao ao Leste em coluna impar.");
            return MOVER_L;
        }
    }

    // Agora para o caso de FALLBACK
    // caso tudo de errado
    // tenta mover em direção ao norte
    if (!eh_bloqueio(mapa, norte))
    {
        sprintf(motivo, "Fallback: Limpo e zig-zag falhou, tentando mover em direção ao Norte.");
        return MOVER_N;
    }
    if (!eh_bloqueio(mapa, sul))
    {
        sprintf(motivo, "Fallback: Limpo e zig-zag falhou, tentando mover em direção ao Sul.");
        return MOVER_S;
    }

    // agora caso tudo de errado a única opção do robo é ficar
    sprintf(motivo, "Fallback: robô sem opcoes seguras(tudo falhou) ");
    return FICAR;
}

// essa funçao retorna 1 se a ação for bem sucedida
// e 0 se tiver sido bloquead
// logo verdadeiro se conseguiu agir e falso se teve bloqueio
int aplicar_acao(Mapa *mapa, Ponto *ponto, Acao acao, int *limpezas, int *bloqueios)
{
    // aqui armazenamos a intençao de movimento
    Ponto destino = *ponto;

    // vamos acessar o que já temos na memoria para que assim possamos nos mover e alterar a grade do robo
    // se o que tivermos de motivo e acao for limpar devemos trocar * por, reduzir sujeira_total, somar em limpezas e retornar verdadeiro para acao
    if (acao == LIMPAR)
    {
        if (mapa->g[ponto->r][ponto->c] == '*')
        {
            mapa->g[ponto->r][ponto->c] = '.';
            mapa->sujeira_total--;
            (*limpezas)++;
            return 1;
        }
    }
    // se a acao nao for limpar devemos confirmar se ela é ficar e retornar 1
    else if (acao == FICAR)
    {
        return 1;
    }
    // o else cuida das movimentacoes Norte,Sul,Leste,Oeste e calcula a nova posicao no mapa
    else
    {
        if (acao == MOVER_N)
        {
            destino.r--;
        }
        else if (acao == MOVER_S)
        {
            destino.r++;
        }
        else if (acao == MOVER_L)
        {
            destino.c++;
        }
        else if (acao == MOVER_O)
        {
            destino.c--;
        }

        // agora precisamos testar a condiçao do movimento ser ou não fora da grade
        if (eh_bloqueio(*mapa, destino))
        {
            // incrementa ao numero de bloqueios totais tentados pelo agente
            (*bloqueios)++;
            return 0;
        }
        else
        {
            // atualiza a posicao atual do robo com base no destino(variavel que guardou o movimento do robo)
            *ponto = destino;
            return 1;
        }
    }
    // cai aqui caso haja erro de acoes
    return 0;
}

// essa funcao serve para imprimir o mapa atualizado, necessario para o modo passo a passo
void imprimir_mapa(Mapa mapa, Ponto ponto)
{
    printf("\n");
    for (int i = 0; i < mapa.N; i++)
    {
        for (int j = 0; j < mapa.M; j++)
        {

            // só precisamos imprimir o mapa mudando a posicao atual (mapa.S.r,mapa.S.c) para R.
            if (i == ponto.r && j == ponto.c)
            {
                printf("R");
            }
            else
            {
                printf("%c", mapa.g[i][j]);
            }
        }
        // uma quebra de linha no final de cada coluna
        printf("\n");
    }
}

// uma funcao para trocar os numeros do struct Acao para o nome de cada uma usando o switch case
// me aconselharam a definir essa funçao como constante para que assim não seja possivel alterar os nomes das ações
// usamos o char *... pois em c não temos strings, apenas vetores de ponteiros, então * é usado para nos entregar o endereço onde o primeiro char da string está
const char *nome_acao_string(Acao acao)
{

    switch (acao)
    {
    case LIMPAR:
        return "LIMPAR";
    case MOVER_N:
        return "MOVER NORTE";
    case MOVER_S:
        return "MOVER SUL";
    case MOVER_L:
        return "MOVER LESTE";
    case MOVER_O:
        return "MOVER OESTE";
    case FICAR:
        return "FICAR";
    default:
        return "NENHUMA DAS ACOES DEFINIDAS";
    }
}

// funcao bem simples que espera a tecla enter do usuario antes de ir para o proximo passo no passo a passo
void esperar_enter()
{
    printf("Pressione a tecla ENTER para continuar...");
    while (getchar() != '\n')
        ;
}

int main()
{
    // não podemos usar os tipos de dados definidos em structs temos que criar váriaveis dos tipos criados.
    Mapa mapa;
    Log log;
    Acao acao;
    Ponto ponto;
    int passo_a_passo;
    int limpezas = 0, bloqueios = 0, passos_dados;

    // usando a biblioteca time.h para medir o tempo da CPU
    clock_t tempo_iniciado = clock();

    // aqui temos um buffer(como uma caixa que armazena memória temporária(geralmente RAM))
    // a variavel motivo armazena a justificativa da regra de uso da ação escolhida pelo bot , necessário para o modo passo a passo
    char motivo[100];

    // chamar função NMT
    mapa = ler_NMT();

    // alocação dinamica da matriz mapa.g para comportar o que é necessário
    mapa = alocar_memoria(mapa);

    // funções para leitura e validação do mapa
    mapa = leitura_mapa(mapa);

    int sujeira_inicial = mapa.sujeira_total;

    // guarda a posicao atual do robo
    Ponto posicao_atual = mapa.S;

    // modo passo a passo
    printf("\nDeseja o modo passo a passo (1 para sim , 0 para nao): \n");
    scanf("%d", &passo_a_passo);
    // limpa o buffer
    flush_stdin();

    printf("\n\n----Iniciando Robo Reflex----\n\n");

    // agora que já temos todas as informações do ambiente configuradas podemos entrar no loop principal
    // aqui temos a quantidade de acoes usadas pelo bot e quantas ele pode dar no total
    for (passos_dados = 0; passos_dados < mapa.T; passos_dados++)
    {

        // se o mapa não tiver mais nenhuma sujeira ele dá um break na função e nos da o relatório
        if (mapa.sujeira_total == 0)
        {
            printf("\nConseguimos!!!! Sujeira eliminada com sucesso\n");
            break;
        }

        // agora vamos usar a funcao decide_reflex para que o robo escolha o que fazer de acordo com as condicoes atuais
        Acao acao_escolhida = decide_reflex(mapa, posicao_atual, motivo);

        // agora aplicamos a acao e atualizamos a grade
        // usamos "&mapa" e etc para passar essas variaveis por referencia e alterar suas informações na memoria e nao seu valor em um caso aparte
        int sucesso = aplicar_acao(&mapa, &posicao_atual, acao_escolhida, &limpezas, &bloqueios);

        // por ultimo precisamos cuidar do modo passo a passo

        if (passo_a_passo == 1)
        {
            imprimir_mapa(mapa, posicao_atual);
            // aqui vemos o %s para imprimir strings inteiras e o operador ternário na variavel sucesso que retorna "ok" caso tenha sido um sucesso aplicar uma acao e "bloqueado" no caso contrario
            printf("PASSO : %d | ACAO %s | STATUS : %s\n", passos_dados + 1, nome_acao_string(acao_escolhida), sucesso ? "OK" : "BLOQUEADO");

            // um print explicando a justificativa
            // motivo é um buffer contento o motivo da acao
            printf("Justificativa: %s\n", motivo);

            // agora com sujeira restante e etc
            printf("SUJEIRA RESTANTE: %d | LIMPEZAS : %d | BLOQUEIOS : %d\n", mapa.sujeira_total, limpezas, bloqueios);

            // aguardar enter antes da proxima acao
            esperar_enter();
        }
    }

    clock_t tempo_final = clock();
    double tempo_cpu = (double)(tempo_final - tempo_iniciado) / CLOCKS_PER_SEC;

    // finalmente o relatório final
    printf("\n---- RESULTADO RELATORIO ----\n");
    printf("Passos executados: %d de %d\n", passos_dados, mapa.T);
    printf("Limpezas realizadas: %d\n", limpezas);
    printf("Tentativas  bloqueadas: %d\n", bloqueios);
    printf("Sujeira inicial: %d | Restante %d\n", sujeira_inicial, mapa.sujeira_total);

    // damos a porcentagem da grade que foi limpa em pontos flutuantes com 2 casas decimais
    printf("Porcentagem limpa %.2f%%\n", (float)(sujeira_inicial - mapa.sujeira_total) / sujeira_inicial * 100);
    // tempo de cpu
    printf("Tempo de CPU: %.4f segundos\n", tempo_cpu);

    // função para desalocar a memória pós uso
    desalocar_memoria_mapa(mapa);

    return 0;
}