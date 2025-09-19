#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <winsock2.h>
#define R 3
#define C 3
#define forever for(;;)
/*
Matrice

*   A   B   C

1   -   -   -

2   -   -   -

3   -   -   -
--------------------
Protocollo:
R -> Richiesta di gioco
I -> Inizi tu
N -> Non inizi tu
P_R_C -> Riempi posizione riga R e colonna C
V -> Vittoria
S -> Sconfitta
E -> Pareggio
----------------------
Le celle di questo client saranno riempite con "X" mentre quelle dell'avversairo con "O"
*/


typedef struct t{
    int mat[R][C];
}T;

void azzeraMat(T*);
void stampaMat(T*);
int traduciCol(char);
int inputR(T*);
int inputC(T*);
void input(T*, int, int*, int*);
bool check(T*);
void gioco_SP();
void comunicaRisultato(SOCKET, sockaddr_in*, int*);
void findIp(int, char** , char**, int*);
void InitWinsock();
bool requestToGame(SOCKET, sockaddr_in*, int*);
void playTurn(T*, int*, int*);
void aggServer(SOCKET, sockaddr_in*, int*, char*);
void aggMat(T*, SOCKET, sockaddr_in*, int*, bool*);
void dividi(char*, int *);

int main(int argc, char* argv[]){
    InitWinsock();
    int port = 8080;  // server port
    char *address = "127.0.0.1"; // server address
    struct sockaddr_in serverInfo;
    if(argc > 2){ //numero di parametri passati al main + 1
        findIp(argc, argv, &address, &port);
    }
    int len = sizeof(serverInfo);
    serverInfo.sin_family = AF_INET;
    serverInfo.sin_port = htons(port);
    serverInfo.sin_addr.s_addr = inet_addr(address);
    SOCKET socketC = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
    T m;
    azzeraMat(&m);
    char answer[10];
    ZeroMemory(answer, sizeof(answer));
    bool first = requestToGame(socketC, &serverInfo, &len);
    int countT = 1;
    bool cmp = false;
    printf("\nStampa Matrice: ");
    stampaMat(&m);
    forever{
        int r = -1;
        int c = -1;
        if(first){
            playTurn(&m, &r, &c);
            char msg[8];
            ZeroMemory(msg, 8);
            snprintf(msg, 8, "P_%d_%d", r, c);
            aggServer(socketC, &serverInfo, &len, msg);
             if(check(&m) || cmp){
                comunicaRisultato(socketC, &serverInfo, &len);
                break;
            }
            aggMat(&m, socketC, &serverInfo, &len, &cmp);
            if(check(&m) || cmp){
                comunicaRisultato(socketC, &serverInfo, &len);
                break;
            }
        }
        else{
            if(check(&m) || cmp ){
                comunicaRisultato(socketC, &serverInfo, &len);
                break;
            }
            aggMat(&m, socketC, &serverInfo, &len, &cmp);
            if(check(&m) || cmp ){
                comunicaRisultato(socketC, &serverInfo, &len);
                break;
            }
            playTurn(&m, &r, &c);
            char msg[8];
            ZeroMemory(msg, 8);
            snprintf(msg, 8, "P_%d_%d", r, c);
            aggServer(socketC, &serverInfo, &len, msg);
            if(check(&m) || cmp ){
                comunicaRisultato(socketC, &serverInfo, &len);
                break;
            }
        }
        printf("\nFine turno %d: \n", countT++);
        stampaMat(&m);
        if(check(&m)){
            comunicaRisultato(socketC, &serverInfo, &len);
            break;
        }
    }
    return 0;
}

void dividi(char* str, int * pos){
    int len = strlen(str);
    short count = 0;
    if(str[0] == 'P'){
        for(int i = 1; i < len; ++i){
            if(count == 2)
                break;
            if(str[i] >= '0' && str[i] <= '2' && count < 2 ){
                pos[count] = str[i] - '0';
                count += 1;
            }
        }
    }
}

void aggMat(T* m, SOCKET socketC, sockaddr_in *serverInfo, int* len, bool* cmp){
    char buffer[8];
    printf("\nAspettando mossa dell'avversario...");
    forever{
        recvfrom(socketC, buffer, sizeof(buffer), 0, (sockaddr*)serverInfo, len);
        if((buffer[0] == 'P' && buffer[1] == '_') || (buffer[0] == 'V') || (buffer[0] == 'S'))
            break;
    }
    int pos[2] = {-1, -1};
    dividi(buffer, pos);
    printf("\nL' avversario ha popolato la cella con cordinate R: %d \tC:%d",(pos[0] + 1), (pos[1]+1));
    m->mat[pos[0]] [pos[1]] = 2;
    printf("\nStampa matrice: ");
    stampaMat(m);
    bool cm = check(m);
    if(cm){
        *cmp = true;
    }
}

void aggServer(SOCKET socketC, sockaddr_in *serverInfo, int* len, char* msg){
    int cond;
    do{
       cond = sendto(socketC,
                          msg, strlen(msg),
                          0,    // flags: 0 --> comportamento default
                          (sockaddr*)serverInfo, *len);
   }while(cond == SOCKET_ERROR);
}

void playTurn(T* m, int *r, int *c){
    input(m, 1, r, c);
    printf("\nMossa eseguita!\nStampa matrice:\n");
    stampaMat(m);
}

bool requestToGame(SOCKET socketC, sockaddr_in *serverInfo, int* len){
   int cond;
   char req[] = "R";
   do{
       cond = sendto(socketC,
                          req, sizeof(req),
                          0,    // flags: 0 --> comportamento default
                          (sockaddr*)serverInfo, *len);
   }while(cond == SOCKET_ERROR);
   printf("Sto cercando una partita....");
   char answer[10];
   ZeroMemory(answer, sizeof(answer));
   forever{
       recvfrom(socketC, answer, sizeof(answer), 0, (sockaddr*)serverInfo, len);
       if(!strcmp(answer, "I") || !strcmp(answer, "N")){
           printf("Partita trovata!\nSi gioca!");
           if(!strcmp(answer, "I")){
               printf("\nInizi tu!");
               return true;
           }
           printf("\nInizia il tuo avversario!");
           return false;
       }
   }
}

void findIp(int n, char** v, char** ip, int* porta){
    char* p;
    for(int i = 1; i < n; ++i ){
       if(!strcmp(v[i], "-ip")){
           ip[0] = v[i+1];
       }
       else if(!strcmp(v[i], "-p"))
            p = v[i+1];
    }
    *porta = atoi(p);
}

void InitWinsock()
{
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
}

void comunicaRisultato(SOCKET socketC, sockaddr_in *serverInfo, int* len){
    char answer[10];
    ZeroMemory(answer, sizeof(answer));
    recvfrom(socketC, answer, sizeof(answer), 0, (sockaddr*)serverInfo, len);
    if(!strcmp(answer, "V"))
        printf("\nPartita finita!\nHai vinto!");
    else if(!strcmp(answer, "S"))
        printf("\nPartita finita!\nHai perso!");
    else
        printf("\nPartita finita in pareggio!");
}

bool check(T* m){ //A = ha vinto giocatore 1, B = ha vinto giocatore 2, P = pareggio
    short totcount = 0;
    for(int i = 0; i < R; ++i){
        for(int j = 0; j < C; ++j){
            if(m->mat[i][j]){
                totcount += 1;
            }
        }
    }
    //controllo righe
    for(int i = 0; i < R; ++i){
        if(m->mat[i][0] == m->mat[i][1] && m->mat[i][0] == m->mat[i][2] && m->mat[i][0] == 1)
            //ha vinto il giocatore uno
            return true;
        else if(m->mat[i][0] == m->mat[i][1] && m->mat[i][0] == m->mat[i][2] && m->mat[i][0] == 2)
            //ha vinto giocatore due
            return true;
    }
    //controllo colonne
    for(int i = 0; i < C; ++i){
        if(m->mat[0][i] == m->mat[1][i] && m->mat[0][i] == m->mat[2][i] && m->mat[0][i] == 1)
            //ha vinto il giocatore uno
            return true;
        else if(m->mat[0][i] == m->mat[1][i] && m->mat[0][i] == m->mat[2][i] && m->mat[0][i] == 2)
            //ha vinto giocatore due
            return true;
    }
    if(m->mat[0][0] == m->mat[1][1] && m->mat[0][0] == m->mat[2][2] && m->mat[0][0] == 1)
        //ha vinto il giocatore uno
        return true;
    else if(m->mat[0][0] == m->mat[1][1] && m->mat[0][0] == m->mat[2][2] && m->mat[0][0] == 2)
        //ha vinto giocatore due
        return true;

    if(totcount == 9)
        return true;
    return false;
}

void stampaMat(T* t){
    printf("\nStampa matrice!\n%c\tA\tB\tC\n\n", '*');
     int car = 1;
    for(int i = 0; i < R; ++i){
        printf("%d", car++);
        for(int j = 0; j < C; ++j){
           if(t->mat[i][j] == 1)
                printf("\tX");
            else if (t->mat[i][j] == 0)
                printf("\t-");
            else
                printf("\tO");
        }
        printf("\n\n");
    }
}

void azzeraMat(T* t){
    for(int i = 0; i < R; ++i){
        for(int j = 0; j < C; ++j){
            t->mat[i][j] = 0;
        }
    }
}

int traduciCol(char a){
    switch(a){
        case 'A':
            return 0;
        case 'a':
            return 0;
        case 'B':
            return 1;
        case 'b':
            return 1;
        case 'C':
            return 2;
        case 'c':
            return 2;
        default:
            return -1;
    }
}

int inputR(T* m){
    bool cmp;
    int in = -1;
    do{
        cmp = false;
        printf("\nInserisci la riga della cella che vuoi popolare (le righe vanno da 1 a 3): ");
        fflush(stdin);
        fflush(stdout);
        scanf(" %d", &in);
        if(in < 1 || in > 3){
            cmp = true;
            printf("\nL'input inserito non e' corretto!\nRiprova!");
        }
    }while(cmp);
    in -= 1;
    return in;
}

int inputC(T* m){
    bool cmp;
    int in = -1;
    char tmp;
    do{
        fflush(stdin);
        fflush(stdout);
        cmp = false;
        printf("\nInserisci la colonna della cella che vuoi popolare (Le colonne sono A, B, C): ");
        fflush(stdin);
        fflush(stdout);
        scanf(" %c", &tmp);
        in = traduciCol(tmp);
        if(in < 0){
            cmp = true;
            printf("L'input inseriro non e' corretto!\nRiprova!");
        }
        fflush(stdin);
        fflush(stdout);
    }while(cmp);
    return in;
}

void input(T* m, int n, int* ra, int* ca){
    bool cmp;
    int r = -2;
    int c = -2;
    do{
        fflush(stdin);
        cmp = false;
        r = inputR(m);
        c = inputC(m);
        if(m->mat[r][c]){
            cmp = true;
            fflush(stdin);
            printf("\nLa cella che vuoi popolare e' gia' stata riempita!\nRiprova");
        }
    }while(cmp);
    *ra = r;
    *ca = c;
    m->mat[r][c] = n;
}

