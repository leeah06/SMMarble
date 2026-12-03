//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include <assert.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

//debugging log : set 1 to print debugging log (fprintf to stderr), 0 to turn off
#define DEBUG_LOG 0


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;


//player information (structure)
typedef struct player {
    char name[MAX_CHARNAME];
    int position;           //index of the board node where the player is
    int credit;             //accumulated credit
    int energy;             //current energy
    int flag_graduate;      //1 if the player graduated
    int flag_exp;           //1 if the player is doing an experiment in the lab
    int exp_threshold;      //die value needed to exit the lab
} player_t;

static player_t* cur_player;    //array of players (allocated dynamically)
static int player_nr;

static int home_index;          //board index of home
static int home_energy;         //energy charged at home (= initial energy)
static int lab_index;           //board index of laboratory


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void freeAllObjects(void); //free every object stored in the database
void actionNode(int player);
int rolldie(int player);



//read one line from keyboard and remove the rest of the input buffer
static void readLine(char* buf, int size)
{
    int len;

    if (fgets(buf, size, stdin) == NULL)
    {
        printf("\n[ERROR] input stream ended. bye!\n");
        exit(0);
    }

    len = strlen(buf);
    if (len > 0 && buf[len-1] == '\n')
        buf[len-1] = '\0';
    else
    {
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
}

static void waitKey(void)
{
    char buf[MAX_CHARNAME];
    readLine(buf, MAX_CHARNAME);
}



int isGraduated(void)
{
    int i;
    for (i=0;i<player_nr;i++)
    {
        if (cur_player[i].flag_graduate == 1)
            return 1;
    }
    return 0;
}


void generatePlayers(int n, int initEnergy)
{
    int i;

    cur_player = (player_t*)malloc(n * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate players!\n");
        exit(-1);
    }

    for (i=0;i<n;i++)
    {
        printf("Input player %i name : ", i);
        readLine(cur_player[i].name, MAX_CHARNAME);

        cur_player[i].position = home_index;
        cur_player[i].credit = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].flag_graduate = 0;
        cur_player[i].flag_exp = 0;
        cur_player[i].exp_threshold = 0;
    }
}


float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float sum = 0.0;

    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradePtr);

        sum += smmObj_getGradePoint(smmObj_getObjectGrade(gradePtr)) * credit;
        totalCredit += credit;
    }

    if (totalCredit == 0)
        return 0.0;

    return sum / totalCredit;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n--> Printing player %s's grade (average %f) ::::\n", cur_player[player].name, calcAverageGrade(player));
    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("   => %s (credit:%i) : %s\n", smmObj_getObjectName(gradePtr),
                                              smmObj_getObjectCredit(gradePtr),
                                              smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("\n");
}


void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradePtr), lectureName) == 0)
            return gradePtr;
    }

    return NULL;
}


smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand()%GRADE_MAX);
    void* gradePtr = smmObj_genObject(lectureName, SMMOBJ_TYPE_GRADE, 0, credit, 0, grade);
    if (gradePtr == NULL)
    {
        printf("[ERROR] takeLecture() : failed to create a grade object!\n");
        exit(-1);
    }

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr);

    return grade;
}


void printPlayerStatus(void)
{
    int i;

    printf("\n\n========================== PLAYER STATUS ==========================\n");
    for (i=0;i<player_nr;i++)
    {
        void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].position);
        if (boardPtr == NULL)
        {
            printf("[ERROR] printPlayerStatus() : board node %i is NULL!\n", cur_player[i].position);
            exit(-1);
        }

        if (cur_player[i].flag_exp == 1)
            printf("%s at %i.%s(exp.), credit: %i, energy: %i\n", cur_player[i].name, cur_player[i].position,
                   smmObj_getObjectName(boardPtr), cur_player[i].credit, cur_player[i].energy);
        else
            printf("%s at %i.%s, credit: %i, energy: %i\n", cur_player[i].name, cur_player[i].position,
                   smmObj_getObjectName(boardPtr), cur_player[i].credit, cur_player[i].energy);
    }
    printf("========================== PLAYER STATUS ==========================\n\n");
}


void goForward(int player, int step)
{
    int i;
    void* boardPtr;

    if (DEBUG_LOG)
        fprintf(stderr, "[DEBUG] goForward() : player %i, position %i, step %i\n", player, cur_player[player].position, step);

    for (i=0;i<step;i++)
    {
        cur_player[player].position = (cur_player[player].position + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        if (boardPtr == NULL)
        {
            printf("[ERROR] goForward() : board node %i is NULL!\n", cur_player[player].position);
            exit(-1);
        }
        printf("  => Jump to %s\n", smmObj_getObjectName(boardPtr));

        //passing (or arriving at) home : charge energy
        if (cur_player[player].position == home_index)
        {
            cur_player[player].energy += home_energy;
            printf("   -> returned to HOME! energy charged by %i (total : %i)\n", home_energy, cur_player[player].energy);

            //graduation check : enough credit + came back home
            if (cur_player[player].credit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                return;     //stop at home
            }
        }
    }
}


int rolldie(int player)
{
    char buf[MAX_CHARNAME];

    printf(" Press any key to roll a die (press g to see grade): ");
    readLine(buf, MAX_CHARNAME);

    if (buf[0] == 'g')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}


//free every object allocated by smmObj_genObject() (board, food, festival, grades)
void freeAllObjects(void)
{
    int list_nr, i;
    int last_list = LISTNO_OFFSET_GRADE + player_nr;

    for (list_nr=0;list_nr<last_list;list_nr++)
    {
        int len = smmdb_len(list_nr);
        for (i=0;i<len;i++)
            free(smmdb_getData(list_nr, i));
    }
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr;
    int type;
    char* name;
    int credit;
    int energy;
    char answer[MAX_CHARNAME];

    //monitoring : player index and position must be in the valid range
    assert(0 <= player && player < player_nr);
    assert(0 <= cur_player[player].position && cur_player[player].position < board_nr);

    //check the pointer before using it
    boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    if (boardPtr == NULL)
    {
        printf("[ERROR] actionNode() : board node %i is NULL!\n", cur_player[player].position);
        exit(-1);
    }

    type = smmObj_getObjectType(boardPtr);
    name = smmObj_getObjectName(boardPtr);
    credit = smmObj_getObjectCredit(boardPtr);
    energy = smmObj_getObjectEnergy(boardPtr);

    if (DEBUG_LOG)
        fprintf(stderr, "[DEBUG] actionNode() : player %i at node %i (%s, type %i)\n",
                player, cur_player[player].position, name, type);

    switch(type)
    {
        case SMMNODE_TYPE_LECTURE:
            //already taken
            if (findGrade(player, name) != NULL)
            {
                printf("   -> %s has already taken the lecture %s!!\n", cur_player[player].name, name);
                break;
            }
            //not enough energy
            if (cur_player[player].energy < energy)
            {
                printf("   -> %s is too hungry to take the lecture %s (remained:%i, required:%i)\n",
                       cur_player[player].name, name, cur_player[player].energy, energy);
                break;
            }
            //join or drop
            while (1)
            {
                printf("   -> Lecture %s (credit:%i, energy:%i) starts! are you going to join? or drop? :", name, credit, energy);
                readLine(answer, MAX_CHARNAME);

                if (strcmp(answer, "join") == 0)
                {
                    smmGrade_e grade = takeLecture(player, name, credit);
                    cur_player[player].credit += credit;
                    cur_player[player].energy -= energy;
                    printf("   -> %s successfully takes the lecture %s with grade %s (average : %f), remained energy : %i)\n",
                           cur_player[player].name, name, smmObj_getGradeName(grade),
                           calcAverageGrade(player), cur_player[player].energy);
                    break;
                }
                else if (strcmp(answer, "drop") == 0)
                {
                    printf("   -> Player %s drops the lecture %s!\n", cur_player[player].name, name);
                    break;
                }
                else
                    printf("   -> invalid input! input \"drop\" or \"join\"!\n");
            }
            break;

        case SMMNODE_TYPE_RESTAURANT:
            cur_player[player].energy += energy;
            printf("   -> Let's eat in %s and charge %i energies (remained energy : %i)\n",
                   name, energy, cur_player[player].energy);
            break;

        case SMMNODE_TYPE_LABORATORY:
            if (cur_player[player].flag_exp == 1)
            {
                int result;

                printf("   -> Experiment time! Let's see if you can satisfy professor (threshold: %i)\n", cur_player[player].exp_threshold);
                result = rolldie(player);
                cur_player[player].energy -= energy;    //each experiment consumes energy
                printf("   -> Experiment result : %i, ", result);

                if (result >= cur_player[player].exp_threshold)
                {
                    printf("success! %s can exit this lab!\n", cur_player[player].name);
                    cur_player[player].flag_exp = 0;
                }
                else
                    printf("fail T_T. %s needs more experiment......\n", cur_player[player].name);
            }
            else
                printf("   -> This is not experiment time. You can go through this lab.\n");
            break;

        case SMMNODE_TYPE_HOME:
            //energy is already charged in goForward()
            break;

        case SMMNODE_TYPE_GOTOLAB:
            printf("   -> OMG! This is experiment time!! Player %s goes to the lab.\n", cur_player[player].name);
            cur_player[player].position = lab_index;
            cur_player[player].flag_exp = 1;
            cur_player[player].exp_threshold = rand()%MAX_DIE + 1;
            break;

        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;
            int charge;

            printf("   -> %s gets a food chance! press any key to pick a food card: ", cur_player[player].name);
            waitKey();

            assert(food_nr > 0);
            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand()%food_nr);
            if (foodPtr == NULL)
            {
                printf("[ERROR] actionNode() : food card is NULL!\n");
                exit(-1);
            }
            charge = smmObj_getObjectEnergy(foodPtr);
            cur_player[player].energy += charge;
            printf("   -> %s picks %s and charges %i (remained energy : %i)\n",
                   cur_player[player].name, smmObj_getObjectName(foodPtr), charge, cur_player[player].energy);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            void* festPtr;

            printf("   -> %s participates to Snow Festival! press any key to pick a festival card: ", cur_player[player].name);
            waitKey();

            assert(festival_nr > 0);
            festPtr = smmdb_getData(LISTNO_FESTCARD, rand()%festival_nr);
            if (festPtr == NULL)
            {
                printf("[ERROR] actionNode() : festival card is NULL!\n");
                exit(-1);
            }
            printf("   -> MISSION : %s !!\n", smmObj_getObjectName(festPtr));
            printf("   (Press any key when mission is ended.)");
            waitKey();
            break;
        }

        default:
            break;
    }
}



int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn = 0;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;
    home_index = -1;
    lab_index = -1;

    srand(time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%s %i %i %i", name, &type, &credit, &energy) == 4) //read a node parameter set
    {
        //store the parameter set
        void* boardObj = smmObj_genObject(name, SMMOBJ_TYPE_BOARD, type, credit, energy, 0);
        if (boardObj == NULL)
        {
            printf("[ERROR] failed to create a board node object!\n");
            fclose(fp);
            return -1;
        }
        smmdb_addTail(LISTNO_NODE, boardObj);

        if (type == SMMNODE_TYPE_HOME && home_index < 0)
        {
            home_index = board_nr;
            home_energy = energy;
        }
        if (type == SMMNODE_TYPE_LABORATORY && lab_index < 0)
            lab_index = board_nr;

        board_nr++;
    }
    fclose(fp);

    for (i=0;i<board_nr;i++)
    {
        void* boardObj = smmdb_getData(LISTNO_NODE, i);
        printf("  => %i. %s (%s), credit:%i, energy:%i\n", i, smmObj_getObjectName(boardObj),
               smmObj_getTypeName(smmObj_getObjectType(boardObj)),
               smmObj_getObjectCredit(boardObj), smmObj_getObjectEnergy(boardObj));
    }
    printf("Total number of board nodes : %i\n", board_nr);

    if (home_index < 0 || lab_index < 0)
    {
        printf("[ERROR] board must have a home node and a laboratory node!\n");
        return -1;
    }


    //2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%s %i", name, &energy) == 2) //read a food parameter set
    {
        //store the parameter set
        void* foodObj = smmObj_genObject(name, SMMOBJ_TYPE_FOOD, 0, 0, energy, 0);
        if (foodObj == NULL)
        {
            printf("[ERROR] failed to create a food card object!\n");
            fclose(fp);
            return -1;
        }
        smmdb_addTail(LISTNO_FOODCARD, foodObj);
        printf("  => %i. %s, charge:%i\n", food_nr, name, energy);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);

    if (food_nr == 0)
    {
        printf("[ERROR] there is no food card in %s!\n", FOODFILEPATH);
        return -1;
    }



    //3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%s", name) == 1) //read a festival card string
    {
        //store the parameter set
        void* festObj = smmObj_genObject(name, SMMOBJ_TYPE_FEST, 0, 0, 0, 0);
        if (festObj == NULL)
        {
            printf("[ERROR] failed to create a festival card object!\n");
            fclose(fp);
            return -1;
        }
        smmdb_addTail(LISTNO_FESTCARD, festObj);
        printf("  => %i. %s\n", festival_nr, name);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    if (festival_nr == 0)
    {
        printf("[ERROR] there is no festival card in %s!\n", FESTFILEPATH);
        return -1;
    }



    //2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n=======================================================================\n");
    printf("-----------------------------------------------------------------------\n");
    printf("        Sookmyung Marble !! Let's Graduate (total credit : %i)!!\n", GRADUATE_CREDIT);
    printf("-----------------------------------------------------------------------\n");
    printf("=======================================================================\n\n");

    do
    {
        //input player number to player_nr
        char buf[MAX_CHARNAME];
        printf("Input No. of players (1 ~ %i) : ", MAX_PLAYER);
        readLine(buf, MAX_CHARNAME);
        player_nr = atoi(buf);
    }
    while (player_nr < 1 || player_nr > MAX_PLAYER);

    generatePlayers(player_nr, home_energy);


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    while (isGraduated() == 0) //is anybody graduated?
    {
        int die_result;

        //4-1. initial printing
        if (DEBUG_LOG)
            fprintf(stderr, "[DEBUG] main() : turn of player %i\n", turn);
        printPlayerStatus();
        printf("This is %s's turn ::::\n", cur_player[turn].name);

        if (cur_player[turn].flag_exp == 1)
        {
            //in experiment : stay in the lab and try the experiment again
            actionNode(turn);
        }
        else
        {
            //4-2. die rolling (if not in experiment)
            die_result = rolldie(turn);
            printf("--> result : %i\n", die_result);

            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            if (cur_player[turn].flag_graduate == 0)
                actionNode(turn);
        }

        //4-5. next turn
        if (cur_player[turn].flag_graduate == 0)
            turn = (turn + 1) % player_nr;
    }


    //5. game end : print the graduated player
    printf("\n\nCongraturation!!!! %s graduates with credits %i (grade:%f)!\n",
           cur_player[turn].name, cur_player[turn].credit, calcAverageGrade(turn));
    printGrades(turn);

    freeAllObjects();   //objects in the linked lists
    free(cur_player);   //player array

    return 0;
}
