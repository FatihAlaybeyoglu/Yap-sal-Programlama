#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>
#include<stdbool.h>
#define MAXSIZE 20

typedef struct {
    int size;
    char **board; 
    int player1_score;
    int player1_tiles[5];
    int player2_score;
    int player2_tiles[5];
} GameBoard;

typedef struct {
    int x1, y1, x2, y2;// normal hamle structý
    char captured_tile[100];
} Move;
typedef struct {
    int x1, y1, x2, y2;//bilgisayarýn structý
    char takedTile;
} Move2;
typedef struct {
    Move2 moves[100];//bilgisayara birden fazla hamle yaptýrabilmek için
    int move_count;
} MoveSequence;
void placeRandomTiles(GameBoard *game);
void printBoard(GameBoard *game);
void initializeBoard(GameBoard *game, int size);
void updateScores(GameBoard *game, int currentplayer, char tile);// tanýmlamalar
void clearRedoStack(int *redo_stack_index);
void updateMoveHistory(Move *move_history, Move move, int *move_history_index);
void saveGame(GameBoard *game, Move *move_history, int move_history_index, char *filename, int current_player);
int isValidMove(GameBoard *game, int x1, int y1, int x2, int y2);
void makeMove(GameBoard *game, Move *move_history, int *move_history_index, int x1, int y1, int x2, int y2, int *redo_stack_index, char *filename, int *current_player);
void loadGame(GameBoard *game, Move *move_history, int *move_history_index, char *filename, int *current_player);
int hasValidMove(GameBoard *game);
void undoMove(GameBoard *game, Move *move_history, int *move_history_index, Move *redo_stack, int *redo_stack_index);
bool isValidMoveForPc(GameBoard *game, int x1, int y1, int x2, int y2);
void addMove(MoveSequence *sequence, int x1, int y1, int x2, int y2, char takedTile);
void findAllPossibleMoves(GameBoard *game, int x1, int y1, MoveSequence *current_sequence, MoveSequence *all_sequences, int *sequence_count);
void applyMove(GameBoard *game, int x1, int y1, int x2, int y2);
void backMoveForMinimax(GameBoard *game, int x1, int y1, int x2, int y2, char takedTile);
double initializeScores(GameBoard *game, int isMax, MoveSequence *sequence);
double minimax(GameBoard *game, int depth, int isMaximizingPlayer, MoveSequence *bestSequence, int maxDepth);
MoveSequence bestMove(GameBoard *game, int maxDepth);
void makeMoveForComputer(GameBoard *game, int maxDepth);
void copyBoard(GameBoard *src, GameBoard *dest);
void placeRandomTiles(GameBoard *game) {
    int i, j;
    char tiles[] = {'A', 'B', 'C', 'D', 'E'};
    srand(time(NULL));
    for (i = 0; i < game->size; i++) {
        for (j = 0; j < game->size; j++) {
            if (j == game->size / 2 || j == game->size / 2 - 1) {//oyun tahtasý oluþumu(rastgele)
                if (i == game->size / 2 || i == game->size / 2 - 1) {
                    game->board[i][j] = '_';
                } else {
                    game->board[i][j] = tiles[rand() % 5];
                }
            } else {
                game->board[i][j] = tiles[rand() % 5];
            }
        }
    }
}
void copyBoard(GameBoard *src, GameBoard *dest) {
    dest->size = src->size;
    dest->player1_score = src->player1_score;//ihtiyaç olunca tahtayý kopyalamak içim
    dest->player2_score = src->player2_score;
    
    int i, j;
    for (i = 0; i < src->size; i++) {
        for (j = 0; j < src->size; j++) {
            dest->board[i][j] = src->board[i][j];
        }
    }
    
    for (i = 0; i < 5; i++) {
        dest->player1_tiles[i] = src->player1_tiles[i];
        dest->player2_tiles[i] = src->player2_tiles[i];
    }
}
void printBoard(GameBoard *game) {
    int i, j;
    for (i = 0; i < game->size; i++) {
        for (j = 0; j < game->size; j++) {//tahtayý yazdýrýr
            char cell = game->board[i][j];
            printf("%c ", cell);
        }
        printf("\n");
    }
}

void initializeBoard(GameBoard *game, int size) {
    game->size = size;
    int i,j;
    game->board = (char **)malloc(size * sizeof(char *));
    for (i = 0; i < size; i++) {
        game->board[i] = (char *)malloc(size * sizeof(char));
    }

    for (i = 0; i < size; i++) {
        for (j = 0; j < size; j++) {
            game->board[i][j] = '_';
        }
    }

    game->player1_score = 0;
    game->player2_score = 0;
    for (i = 0; i < 5; i++) {
        game->player1_tiles[i] = 0;
        game->player2_tiles[i] = 0;//boþ bir tahta tanýmlar
    }
}
void updateScores(GameBoard *game, int currentplayer, char tile) {
    int i;
    if (tile != 'N') { 
        int tileindex = tile - 'A';
        if (currentplayer == 1) {
            game->player1_tiles[tileindex]++;
        } else {
            game->player2_tiles[tileindex]++;
        }
    }
    int score_player1 = game->player1_tiles[0];
    int score_player2 = game->player2_tiles[0];
    for (i = 1; i < 5; i++) {
        if (game->player1_tiles[i] < score_player1) {
            score_player1 = game->player1_tiles[i];
        }
        if (game->player2_tiles[i] < score_player2) {
            score_player2 = game->player2_tiles[i];
        }
    }
    game->player1_score = score_player1;//score u günceller ve en az bulunan taþ score a eþit olur
    game->player2_score = score_player2;
}

void clearRedoStack(int *redo_stack_index) {
    *redo_stack_index = 0;
}

void updateMoveHistory(Move *move_history, Move move, int *move_history_index) {
    move_history[*move_history_index] = move;
    (*move_history_index)++;
}
void saveGame(GameBoard *game, Move *move_history, int move_history_index, char *filename, int current_player) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        printf("Failed to save game.\n");
        return;
    }
    int i, j;
    fprintf(file, "%d %d %d %d\n", game->size, game->player1_score, game->player2_score, move_history_index);
    current_player = (current_player == 1) ? 2 : 1;
    fprintf(file, "%d\n", current_player);
    fprintf(file, "Player 1 : ");
    for(i = 0; i < 5; i++) {
        fprintf(file, "%c : %d ", 'A' + i, game->player1_tiles[i]);
    }
    fprintf(file, "\n");

    fprintf(file, "Player 2 : ");
    for(i = 0; i < 5; i++) {
        fprintf(file, "%c : %d ", 'A' + i, game->player2_tiles[i]);
    }
    fprintf(file, "\n");
    for (i = 0; i < game->size; i++) {
        for (j = 0; j < game->size; j++) {//dosya kaydý
            fprintf(file, "%c ", game->board[i][j]);
        }
        fprintf(file, "\n");
    }
    
    for (i = 0; i < move_history_index; i++) {
        fprintf(file, "%d %d %d %d %c\n", move_history[i].x1, move_history[i].y1, move_history[i].x2, move_history[i].y2, move_history[i].captured_tile);
    }
    
    fclose(file);
}
int isValidMove(GameBoard *game, int x1, int y1, int x2, int y2) {
    if (x1 < 1 || x1 > game->size || y1 < 1 || y1 > game->size || x2 < 1 || x2 > game->size || y2 < 1 || y2 > game->size) {
       
        return 0;
    }
    x1--; y1--; x2--; y2--;
    if (game->board[y1][x1] == '_') {//2 oyunculu için hamle geçerli mi diye bakýyor oyunun bitip bitmemesinde bunu da kullanýyoruz
        
        return 0;
    }
    if (game->board[y2][x2] != '_') {
       
        return 0;
    }
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    if (!((dx == 2 && dy == 0) || (dx == 0 && dy == 2))) {
        
        return 0;
    }
    if ((dx == 2 && game->board[y1][(x1 + x2) / 2] == '_') || (dy == 2 && game->board[(y1 + y2) / 2][x1] == '_')) {
        
        return 0;
    }
    return 1;
}
void makeMove(GameBoard *game, Move *move_history, int *move_history_index, int x1, int y1, int x2, int y2, int *redo_stack_index, char *filename, int *current_player) {
    int ispossible = 1;
    while (ispossible != 0)//hamle tanýmý 1 den fazla yapabileceðimiz durumlarda birden fazla hamle yapmak için while döngüsüne aldým
    {
        if (x1 < 1 || x1 > game->size || y1 < 1 || y1 > game->size || x2 < 1 || x2 > game->size || y2 < 1 || y2 > game->size) {
            printf("Invalid move. Coordinates out of bounds. Try again.\n");
            return;
        }

        x1--; y1--; x2--; y2--;

        if (game->board[y1][x1] == '_') {
            printf("Invalid move. No tile at the source position. Try again.\n");
            return;
        }

        if (game->board[y2][x2] != '_') {
            printf("Invalid move. Destination position is not empty. Try again.\n");
            return;
        }

        int dx = abs(x2 - x1);
        int dy = abs(y2 - y1);
        if (!((dx == 2 && dy == 0) || (dx == 0 && dy == 2))) {
            printf("Invalid move. Tiles can only jump over. Try again.\n");
            return;
        }

        char tile = 'N';
        if ((dx == 2 || dy == 2) && (dx == 2 && game->board[y1][(x1 + x2) / 2] == '_' || dy == 2 && game->board[(y1 + y2) / 2][x1] == '_')) {
            printf("Invalid move. No tile to jump over. Try again.\n");
            return;
        }

        if (dx == 2) {
            tile = game->board[y1][(x1 + x2) / 2];
            game->board[y1][(x1 + x2) / 2] = '_';
        }
        if (dy == 2) {
            tile = game->board[(y1 + y2) / 2][x1];
            game->board[(y1 + y2) / 2][x1] = '_';
        }

        game->board[y2][x2] = game->board[y1][x1];
        game->board[y1][x1] = '_';

        Move move = {x1 + 1, y1 + 1, x2 + 1, y2 + 1, tile}; 
        move_history[*move_history_index] = move;
        (*move_history_index)++;
        clearRedoStack(redo_stack_index); 

        updateScores(game, *current_player, tile);
        saveGame(game, move_history, *move_history_index, filename, *current_player);
        x1 = x2;
        y1 = y2;
        if (isValidMove(game, x1 + 1, y1 + 1, x1 + 1, y1 + 3) || // 2. hamle hakký kazanmamýz için 1. hamlenin sonundaki koordinatta hala yapýlabilecek bir hamle olmalý o yüzden burada isValidMove fonksiyonunu kullanýyoruz.
            isValidMove(game, x1 + 1, y1 + 1, x1 + 1, y1 - 1) || 
            isValidMove(game, x1 + 1, y1 + 1, x1 + 3, y1 + 1) || 
            isValidMove(game, x1 + 1, y1 + 1, x1 - 1, y1 + 1)) {
                printf("Do you want to make another move with this tile (y/n): ");
                char ismoving;
                scanf(" %c", &ismoving);
                if (ismoving == 'y' || ismoving == 'Y') {
                    printf("Select the coordinate (x, y): ");
                    scanf("%d %d", &x2, &y2); 
                    x1++;
                    y1++;
                } else {
                    ispossible = 0;
                }
        } else {
            ispossible = 0;
        }
    } 
    *current_player = (*current_player == 1) ? 2 : 1;
}

void loadGame(GameBoard *game, Move *move_history, int *move_history_index, char *filename, int *current_player) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("Failed to load game.\n");//oyunu dosyadan çekip yükleme
        return;
    }
    int i,j;
    fscanf(file, "%d %d %d %d\n", &game->size, &game->player1_score, &game->player2_score, move_history_index);
    fscanf(file, "%d\n", current_player);
    fscanf(file, "Player 1 :");
    for (i = 0; i < 5; i++) {
        fscanf(file, " %c : %d", &j, &game->player1_tiles[i]); 
    }
    fscanf(file, "\n");
    fscanf(file, "Player 2 :");
    for (i = 0; i < 5; i++) {
        fscanf(file, " %c : %d", &j, &game->player2_tiles[i]); 
    } 
    game->board = (char **)malloc(game->size * sizeof(char *));
    for (i = 0; i < game->size; i++) {
        game->board[i] = (char *)malloc(game->size * sizeof(char));
    }
    for (i = 0; i < game->size; i++) {
        for (j = 0; j < game->size; j++) {
            fscanf(file, " %c", &game->board[i][j]);
        }
    }

    for (i = 0; i < *move_history_index; i++) {
        fscanf(file, "%d %d %d %d %c\n", &move_history[i].x1, &move_history[i].y1, &move_history[i].x2, &move_history[i].y2, &move_history[i].captured_tile);
    }

    fclose(file);
}

int hasValidMove(GameBoard *game) {
    int i, j;
    for (i = 0; i < game->size; i++) {
        for (j = 0; j < game->size; j++) {
            if (game->board[i][j] != '_') {
                if (isValidMove(game, j + 1, i + 1, j + 3, i + 1) || isValidMove(game, j + 1, i + 1, j - 1, i + 1) ||
                    isValidMove(game, j + 1, i + 1, j + 1, i + 3) || isValidMove(game, j + 1, i + 1, j + 1, i - 1)) {
                    return 1; //oyunda imkanlý bir hamle kaldý mý diye kontrol eder eðer ki imkanlý hamle kalmamýþsa oyunu sonlandýrýr.
                }
            }
        }
    }
    return 0;
}
void undoMove(GameBoard *game, Move *move_history, int *move_history_index, Move *redo_stack, int *redo_stack_index) {
    if (*move_history_index <= 0) {
        printf("No moves to undo.\n");//1 hamleyi geri alýr ancak tam çalýþmýyor 1 den fazla hamle yapýnca sadece 1 ini geri alabildim
        return;
    }
    Move last_move = move_history[*move_history_index - 1];
    (*move_history_index)--;
    int x1 = last_move.x1 - 1;
    int y1 = last_move.y1 - 1;
    int x2 = last_move.x2 - 1;
    int y2 = last_move.y2 - 1;
    game->board[y1][x1] = game->board[y2][x2];
    game->board[y2][x2] = '_';
    if (abs(x2 - x1) == 2) {
        int captured_x = (x1 + x2) / 2;
        game->board[y1][captured_x] = last_move.captured_tile[0];
    } else if (abs(y2 - y1) == 2) {
        int captured_y = (y1 + y2) / 2;
        game->board[captured_y][x1] = last_move.captured_tile[0];
    }
    int prev_player = ((*move_history_index) % 2) + 1;
    if (last_move.captured_tile[0] != 'N') {
        if (prev_player == 1) {
            game->player1_tiles[last_move.captured_tile[0] - 'A']--;
        } else {
            game->player2_tiles[last_move.captured_tile[0] - 'A']--;
        }
    }

    updateScores(game, prev_player, 'N');

    redo_stack[*redo_stack_index] = last_move;
    (*redo_stack_index)++;
}

bool isValidMoveForPc(GameBoard *game, int x1, int y1, int x2, int y2) {
    if (x1 < 0 || x1 >= game->size || y1 < 0 || y1 >= game->size ||//bilgisayar 0 indexli insan 1 indexli baktýðý için yeni bir fonksiyon yazdým
        x2 < 0 || x2 >= game->size || y2 < 0 || y2 >= game->size) {
        return false;
    }

    if (game->board[y2][x2] != '_') {
        return false;
    }

    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    if (!((dx == 2 && dy == 0) || (dx == 0 && dy == 2))) {
        return false;
    }

    if (dx == 2 && game->board[y1][(x1 + x2) / 2] == '_') {
        return false;
    }
    if (dy == 2 && game->board[(y1 + y2) / 2][x1] == '_') {
        return false;
    }

    return true;
}
void addMove(MoveSequence *sequence, int x1, int y1, int x2, int y2, char takedTile) {
    sequence->moves[sequence->move_count].x1 = x1;
    sequence->moves[sequence->move_count].y1 = y1;//hamleleri sequencenin moves kýsmýna ekler
    sequence->moves[sequence->move_count].x2 = x2;
    sequence->moves[sequence->move_count].y2 = y2;
    sequence->moves[sequence->move_count].takedTile = takedTile;
    sequence->move_count++;
}
void findAllPossibleMoves(GameBoard *game, int x1, int y1, MoveSequence *current_sequence, MoveSequence *all_sequences, int *sequence_count) {
    int potential_moves[4][2] = {
        {x1 + 2, y1},
        {x1 - 2, y1},//bir taþ için bütün olasý hamleleri bulur böylece bilgisayar bu hamlelerin scorelarýný kolaylýkla hesaplayýp karþýlaþtýrabilir
        {x1, y1 + 2},
        {x1, y1 - 2}
    };
    int i;
    for (i = 0; i < 4; i++) {
        int x2 = potential_moves[i][0];
        int y2 = potential_moves[i][1];
        if (isValidMoveForPc(game, x1, y1, x2, y2)) {
            char takedTile = game->board[(y1 + y2) / 2][(x1 + x2) / 2]; 
            if(takedTile != '\0')
            {addMove(current_sequence, x1, y1, x2, y2, takedTile);
            char tile = game->board[y1][x1];
            game->board[y1][x1] = '_';
            game->board[(y1 + y2) / 2][(x1 + x2) / 2] = '_';
            game->board[y2][x2] = tile;

            findAllPossibleMoves(game, x2, y2, current_sequence, all_sequences, sequence_count);

            game->board[y1][x1] = tile;
            game->board[y2][x2] = '_';
            game->board[(y1 + y2) / 2][(x1 + x2) / 2] = takedTile;
            current_sequence->move_count--;}
        }
    }

    if (current_sequence->move_count > 0) {
        all_sequences[*sequence_count] = *current_sequence;
        (*sequence_count)++;
    }
}
void applyMove(GameBoard *game, int x1, int y1, int x2, int y2) {
    game->board[y2][x2] = game->board[y1][x1];//hamleleri tek tek yaptýrýp üstteki fonksiyondan gelen all_sequences[i] nin içinde dolaþa dolaþa hesaplayabilmek için
    game->board[y1][x1] = '_';
    game->board[(y1 + y2) / 2][(x1 + x2) / 2] = '_';
}

void backMoveForMinimax(GameBoard *game, int x1, int y1, int x2, int y2, char takedTile) {
    game->board[y1][x1] = game->board[y2][x2];//bu da iþi bittikten sonra geri almasý için
    game->board[y2][x2] = '_';
    game->board[(y1 + y2) / 2][(x1 + x2) / 2] = takedTile;
}
double initializeScores(GameBoard *game, int isMax, MoveSequence *sequence)
{
       double TileA = 0;
       double TileB = 0;//burasý bilgisayarýn beyin kýsmý hamleleri buradaki puan deðerlerine göre yapýyor önceliðim elinde en az olan taþý toplamasý sonra da birden fazla alabileceði þekilde toplamasý
       double TileC = 0;
       double TileD = 0;
       double TileE = 0;
       double TotalTile = 0;
       int i,j;
       for (i = 0; i < game->size ; i++)
       {
           for (j = 0; j < game->size ; j++)
           {
               if(game->board[i][j] != '_')
               {
                                    if(game->board[i][j] == 'A')
                                    {
                                         TileA++;
                                    }
                                    else if(game->board[i][j] == 'B')
                                    {
                                         TileB++;
                                    }
                                    else if(game->board[i][j] == 'C')
                                    {
                                         TileC++;
                                    }
                                    else if(game->board[i][j] == 'D')
                                    {
                                         TileD++;
                                    }
                                    else if(game->board[i][j] == 'E')
                                    {
                                         TileE++;
                                    }
                                    TotalTile++;
               }
           }
       }
       double score = 0;
                for(i = 0 ; i < sequence -> move_count ; i++)
                {
                      char takenTile = sequence->moves[i].takedTile;
                      if(takenTile == 'A')
                      {
                                            score+= (double)(TotalTile / TileA) * (1 / (game->player2_tiles[0] - game->player2_score + 1)) * (1 / (game->player2_tiles[0] - game->player2_score + 1));
                                            if(game->player2_tiles[0] - game->player2_score == 0)
                                            {
                                                                      score*=10;
                                            }
                      }
                      else if(takenTile == 'B')
                      {
                                            score+= (double)(TotalTile / TileB) * (1 / (game->player2_tiles[1] - game->player2_score + 1)) * (1 / (game->player2_tiles[1] - game->player2_score + 1)) ;
                                            if(game->player2_tiles[1] - game->player2_score == 0)
                                            {
                                                                      score*=10;
                                            }
                      }
                      else if(takenTile == 'C')
                      {
                                            score+= (double)(TotalTile / TileC) * (1 / (game->player2_tiles[2] - game->player2_score + 1)) * (1 / (game->player2_tiles[2] - game->player2_score + 1)) ;
                                            if(game->player2_tiles[2]- game->player2_score == 0)
                                            {
                                                                      score*=10;
                                            }
                      }
                      else if(takenTile == 'D')
                      {
                                            score+= (double)(TotalTile / TileD) * (1 / (game->player2_tiles[3] - game->player2_score + 1)) * (1 / (game->player2_tiles[3] - game->player2_score + 1));
                                            if(game->player2_tiles[3] - game->player2_score == 0)
                                            {
                                                                      score*=10;
                                            }
                      }
                      else if(takenTile == 'E')
                      {
                                            score+= (double)(TotalTile / TileE) * (1 / (game->player2_tiles[4] - game->player2_score + 1)) * (1 / (game->player2_tiles[4] - game->player2_score + 1));
                                            if(game->player2_tiles[4] - game->player2_score == 0)
                                            {
                                                                      score*=10;
                                            }
                      }
                }
       return score * (isMax ? 1 : -1);
}
double minimax(GameBoard *game, int depth, int isMaximizingPlayer, MoveSequence *bestSequence, int maxDepth) {
    if (depth == maxDepth) {
        return initializeScores(game, isMaximizingPlayer, bestSequence);//kendine max rakibe min veriyor ve buna göre kendisi için en iyi olasýlýðý hesaplýyor
    }

    MoveSequence sequences[100];
    int sequence_count = 0;
    MoveSequence current_sequence = {{0}, 0};

    int i, j;
    for (i = 0; i < game->size; i++) {
        for (j = 0; j < game->size; j++) {
            if (game->board[i][j] != '_') {
                findAllPossibleMoves(game, j, i, &current_sequence, sequences, &sequence_count);
            }
        }
    }

    double bestScore = isMaximizingPlayer ? -1000000 : 1000000;
    for (i = 0; i < sequence_count; i++) {
        MoveSequence sequence = sequences[i];
        int k;
        for (k = 0; k < sequence.move_count; k++) {
            applyMove(game, sequence.moves[k].x1, sequence.moves[k].y1, sequence.moves[k].x2, sequence.moves[k].y2);
        }

        double score = minimax(game, depth + 1, !isMaximizingPlayer, bestSequence, maxDepth);

        for (k = sequence.move_count - 1; k >= 0; k--) {
            backMoveForMinimax(game, sequence.moves[k].x1, sequence.moves[k].y1, sequence.moves[k].x2, sequence.moves[k].y2, sequence.moves[k].takedTile);
        }

        if (isMaximizingPlayer) {
            if (score > bestScore) {
                bestScore = score;
                if (depth == 0) {
                    *bestSequence = sequence;// en iyi hamle dizinini seçiyor
                }
            }
        } else {
            if (score < bestScore) {
                bestScore = score;
                if (depth == 0) {
                    *bestSequence = sequence;
                }
            }
        }
    }

    return bestScore;
}

MoveSequence bestMove(GameBoard *game, int maxDepth) {
    MoveSequence bestSequence = {{0}, 0};
    minimax(game, 0, 1, &bestSequence, maxDepth);
    return bestSequence;
}

void makeMoveForComputer(GameBoard *game, int maxDepth) {
    system("PAUSE");
    MoveSequence best_sequence = bestMove(game, maxDepth);
    int i;
    for (i = 0; i < best_sequence.move_count; i++) {
        Move2 move = best_sequence.moves[i];// bilgisayar hamle yapýyor
        applyMove(game, move.x1, move.y1, move.x2, move.y2);
        updateScores(game,2,move.takedTile);
        
    }
}
int main() {
 printf(" ## ##   ##  ###    ####   ### ##   ### ##     ####   #### ##  ##  ##\n");   
printf("##   ##  ##  ##      ##     ##  ##   ##  ##     ##    # ## ##  ##  ##\n");   
printf("####     ## ##       ##     ##  ##   ##  ##     ##      ##     ##  ##\n");   
 printf(" #####   ## ##       ##     ##  ##   ##  ##     ##      ##      ## ##\n");   
    printf("    ###  ## ###      ##     ## ##    ## ##      ##      ##       ##\n");     
printf("##   ##  ##  ##      ##     ##       ##         ##      ##       ##\n");     
 printf(" ## ##   ##  ###    ####   ####     ####       ####    ####      ##\n"); 
    int size;
    Move move_history[MAXSIZE * MAXSIZE];
    int move_history_index = 0;
    Move redo_stack[MAXSIZE * MAXSIZE];
    int redo_stack_index = 0;//tanýmlamalar
    char filename[] = "skippity.txt";
    int choices;
    int current_player;
    printf("Enter board size (max 20): ");
    scanf("%d", &size);
    if (size > MAXSIZE || size <= 4 || size % 2 == 1) {
        printf("Invalid board size. Exiting.\n");
        return 1;
    }
    GameBoard game;
    initializeBoard(&game, size);
    placeRandomTiles(&game);
    printf("Starting board:\n");
    printBoard(&game);
    printf("Do you want to continue with the saved game? (y/n): ");
    char choice[2];
    scanf("%s", choice);
    if (strcmp(choice, "y") != 0 && strcmp(choice, "Y") != 0) {
        remove(filename);
        current_player = 1; 
    } else {
        loadGame(&game, move_history, &move_history_index, filename, &current_player);}
    printf(" \n 1 VS 1\n");
    printf(" vs Computer\n");
    printf("What is your choice?");
    getchar();
    scanf(" %d",&choices);
    if (choices == 1)
    {
    while (1) {
        if(hasValidMove(&game) == 0)
        {
                               system("CLS");
printf(" ## ##     ##     ##   ##  ### ###            ## ##   ### ###  ### ###  ### ##\n");   
printf("##   ##     ##     ## ##    ##  ##           ##   ##   ##  ##   ##  ##   ##  ##\n");  
printf("##        ## ##   # ### #   ##               ##   ##   ##  ##   ##       ##  ##\n");  
printf("##  ###   ##  ##  ## # ##   ## ##            ##   ##   ##  ##   ## ##    ## ##\n");   
printf("##   ##   ## ###  ##   ##   ##               ##   ##   ### ##   ##       ## ##\n");   
printf("##   ##   ##  ##  ##   ##   ##  ##           ##   ##    ###     ##  ##   ##  ##\n");  
printf(" ## ##   ###  ##  ##   ##  ### ###            ## ##      ##    ### ###  #### ##\n");
if(game.player1_score > game.player2_score)
{
                       printf("\n\n\n Player 1 won");
}
else if(game.player1_score > game.player2_score)
{
                       printf("\n\n\n Player 2 won");
}
else
{
    printf("\n\n\n Draw");
}
                               system("PAUSE");
                               exit(1);
        }
        system("CLS");
        printf("Player 1 score: %d\n", game.player1_score);
        printf("Player 2 score: %d\n", game.player2_score);
        int i;
        printf("Player 1 :       ");
        for(i = 0; i < 5;i++)
        {
              printf(" %c : %d", 'A'+i, game.player1_tiles[i]);
        }
        printf("\nPlayer 2 :       ");
        for(i = 0; i < 5;i++)
        {
              printf(" %c : %d", 'A'+i, game.player2_tiles[i]);
        }
        printf("\nCurrent board:\n");
        printBoard(&game);
        printf("Player %d's turn:\n", current_player);
        int x1, y1, x2, y2;
        printf("Select the tile (x, y): ");
        scanf("%d %d", &x1, &y1);
        printf("Select the coordinate (x, y): ");
        scanf("%d %d", &x2, &y2);
        getchar();
        char undochoice,tile;
        makeMove(&game, move_history, &move_history_index, x1, y1, x2, y2, &redo_stack_index, filename, &current_player);
        printf("Do you want to undo(y/n)?");
        scanf(" %c",&undochoice);
        if(undochoice == 'y')
        {
                      undoMove(&game, move_history, &move_history_index, redo_stack, &redo_stack_index);
                      current_player = current_player == 1 ? 2 : 1;
        }
        getchar();
    }
    }
    else if(choices == 2)
    {
         while (1) {
         if(hasValidMove(&game) == 0)
        {
                               system("CLS");
printf(" ## ##     ##     ##   ##  ### ###            ## ##   ### ###  ### ###  ### ##\n");   
printf("##   ##     ##     ## ##    ##  ##           ##   ##   ##  ##   ##  ##   ##  ##\n");  
printf("##        ## ##   # ### #   ##               ##   ##   ##  ##   ##       ##  ##\n");  
printf("##  ###   ##  ##  ## # ##   ## ##            ##   ##   ##  ##   ## ##    ## ##\n");   
printf("##   ##   ## ###  ##   ##   ##               ##   ##   ### ##   ##       ## ##\n");   
printf("##   ##   ##  ##  ##   ##   ##  ##           ##   ##    ###     ##  ##   ##  ##\n");  
printf(" ## ##   ###  ##  ##   ##  ### ###            ## ##      ##    ### ###  #### ##\n");
if(game.player1_score > game.player2_score)
{
                       printf("\n\n\n Player 1 won");
}
else if(game.player1_score > game.player2_score)
{
                       printf("\n\n\n Computer won");
}
else
{
    printf("\n\n\n Draw\n");
}
system("PAUSE");
                               exit(1);
        }
        system("CLS");
        printf("Player 1 score: %d\n", game.player1_score);
        printf("Player 2 score: %d\n", game.player2_score);
        int i;
        printf("Player 1 :       ");
        for(i = 0; i < 5;i++)
        {
              printf(" %c : %d", 'A'+i, game.player1_tiles[i]);
        }
        printf("\nPlayer 2 :       ");
        for(i = 0; i < 5;i++)
        {
              printf(" %c : %d", 'A'+i, game.player2_tiles[i]);
        }
        printf("\nCurrent board:\n");
        printBoard(&game);
        if(current_player == 1)
        {
                          printf("Player %d's turn:\n", current_player);
        int x1, y1, x2, y2;
        printf("Select the tile (x, y): ");
        scanf("%d %d", &x1, &y1);
        printf("Select the coordinate (x, y): ");
        scanf("%d %d", &x2, &y2);
        getchar();
        char undochoice,tile;
        makeMove(&game, move_history, &move_history_index, x1, y1, x2, y2, &redo_stack_index, filename, &current_player);
        printf("Do you want to undo(y/n)?");
        scanf(" %c",&undochoice);
        if(undochoice == 'y')
        {
                      undoMove(&game, move_history, &move_history_index, redo_stack, &redo_stack_index);
                      current_player = current_player == 1 ? 2 : 1;
        }
        getchar();
        }
        else if(current_player == 2)
        {
             printf("Computer is thinking");
             makeMoveForComputer(&game,3);
             current_player = current_player == 1 ? 2 : 1;
        }
        }
    }
    return 0;//https://youtu.be/YfNLINVPqYw
}

