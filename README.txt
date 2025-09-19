Progetto Client-Server gioco Tic-Tac-Toe
Alunno: Palano Alessandro

N.B.
Avviare prima il server e poi il client!!

*-------Client--------*
Nome eseguibile: Client_Tic_Tac_Toe.exe
Il Client cerca in automatico una partita su indirizzo IP 127.0.0.1 e su porta 8080.
Se si vuole modificare questi dati, si possono passare all'eseguibile i seguenti parametri:

-ip --> Ip dove andare a cercare la partita (ip del server)
-p --> Porta dove andare a cercare la partita (porta di ascolto del server)

Esempio:  Client_Tic_Tac_Toe.exe -ip 192.168.1.10 -p 1450
Se non si forniscono i parametri, il programma utilizzerà quelli di default (IP 127.0.0.1, Porta: 8080).

*-------Server--------*
Nome eseguibile: Server_Tic_Tac_Toe.exe
Il server rimane in ascolto, per default, sulla porta 8080. Se si vuole modificare la porta di ascolto
si può passare all'eseguibile il seguente parametro:
-p --> Porta di ascolto 
Esempio:  Server_Tic_Tac_Toe.exe -p 1450
Se non si forniscono i parametri, il programma utilizzerà quelli di default (IP 127.0.0.1, Porta: 8080).