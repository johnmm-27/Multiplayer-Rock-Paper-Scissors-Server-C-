# CS214_P4
Ryan Colling, rjc383
John Macalintal, jm2570


This project is an implementation of a multiplayer Rock-Paper-Scissors server that connects several players to a server and matches them up and allows them to play Rock=Paper-Scissors.

Our server is able to handle multiple matches simultaneously using forking while also controlling player connections, disconnections, rematches, etc.


## Program Structure

1. rpsd.c : main server logic: Handle client connections, matches players, gameplay and messaging 


2. network.c/network.h : Helper functions that help create client/server TCP sockets and header file for networking functions




## How to Compile 


To compile/build shell: 

    'make' and 'make rpsd'

To run:

    ./rpsd <portnumber>

To connect another terminal to server:

    ./rc localhost <portnumber>

To connect a player:

    P|NAME||

To play a move:

    M|MOVE||

To remove temp files:

    make clean 



## Server Features 

- Server can accept multiple clients and put them into games and can detect duplicate players
- Once conneected the server sends a wait message and also begins the match with oponenents name
- Also handles rematches if both players were to continue (C), and also handles disconnects and forfeits. 

Moves between players and outcomes as result:
- Win : R|W|move||
- Loss : R|L|move||
- Draw : R|D|move||



## Example Session/Game

1. Player 1 connects to server and sends P|John|| and server will respond with W|1||
2. Player 2 connects to server and sends P|Ryan|| and server will respond with W|1||
3. Server matches player 1 and player 2 together, sending B|Ryan|| to John and B|Ryan|| to John
4. Players will either play M|ROCK|| or M|PAPER|| or M|SCISSORS||
5. Server will output results R|W|move|| or R|L|move|| or R|D|move||
6. A player can either (C)ontinue or (Q)uit 

## Our Test Plans

- Once built we tested our server by having 4 concurrent games at once, with 8 players putting in different moves at random intervals
- We tested our server disconecting and forefit logic by having players disconnect mid-round
- We tested our rematch logic by having 10+ rematches between two players to ensure that our logic was sound and repeatable


