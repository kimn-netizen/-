//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player information (구조체는 smm_object.c에서만 정의 가능하므로 배열로 관리)
static int player_nr;
static char player_name[MAX_PLAYER][MAX_CHARNAME];
static int player_energy[MAX_PLAYER];
static int player_credit[MAX_PLAYER];
static int player_position[MAX_PLAYER];
static int player_isExperiment[MAX_PLAYER];   //실험중 상태 (0:아님, 1:실험중)
static int player_expThreshold[MAX_PLAYER];   //실험 성공 기준값 (주사위 눈 1~MAX_DIE)
static int player_isGraduated[MAX_PLAYER];    //졸업 여부 (0:아님, 1:졸업)


//function prototypes
#if 0
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history
void printGrades(int player); //print all the grade history of the player
#endif


//입력 버퍼에 남은 문자를 줄 끝까지 비움 (fflush(stdin)은 표준 C에서 동작이 정의되지 않음)
static void clearInputBuffer(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF);
}

//generate n players : 이름 입력, 에너지는 집 노드의 보충 에너지로 초기화
void generatePlayers(int n, int initEnergy)
{
    int i;

    for (i=0;i<n;i++)
    {
        printf("Input player %i's name: ", i+1);
        if (scanf("%199s", player_name[i]) != 1)
            strcpy(player_name[i], "unknown");
        clearInputBuffer();

        player_energy[i] = initEnergy;
        player_credit[i] = 0;
        player_position[i] = 0; //집(0번 노드)에서 시작
        player_isExperiment[i] = 0;
        player_expThreshold[i] = 0;
        player_isGraduated[i] = 0;
    }
}

//check if any player is graduated (졸업한 플레이어 번호, 없으면 -1)
int isGraduated(void)
{
    int i;

    for (i=0;i<player_nr;i++)
    {
        if (player_isGraduated[i])
            return i;
    }
    return -1;
}

//print all the grade history of the player : 수강한 강의 이름, 학점, 성적
void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n------------- %s's grade history -------------\n", player_name[player]);
    if (len == 0)
        printf("  (no lecture taken)\n");

    for (i=0;i<len;i++)
    {
        void* gradePtr = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        printf("  %-16s credit %2i, grade %s\n",
               smmObj_getObjectName(gradePtr),
               smmObj_getObjectCredit(gradePtr),
               smmObj_getGradeName(smmObj_getObjectGrade(gradePtr)));
    }
    printf("  total credit : %i\n", player_credit[player]);
    printf("----------------------------------------------\n");
}

//print all player status at the beginning of each turn
void printPlayerStatus(void)
{
    int i;

    printf("\n========================== PLAYER STATUS ==========================\n");
    for (i=0;i<player_nr;i++)
    {
        printf("%-12s : position %2i (%-16s), %-14s, credit %3i, energy %3i\n",
               player_name[i],
               player_position[i],
               smmObj_getObjectName(smmdb_getData(LISTNO_NODE, player_position[i])),
               player_isExperiment[i] ? "in experiment" : "-",
               player_credit[i],
               player_energy[i]);
    }
    printf("===================================================================\n");
}

//roll a die (return -1 if input is closed)
int rolldie(int player)
{
    int c;

    printf("%s's turn. Press Enter to roll a die (press g to see grade): ", player_name[player]);
    c = getchar();
    if (c == EOF)
        return -1;
    if (c != '\n')
        clearInputBuffer();

    if (c == 'g' || c == 'G')
        printGrades(player);

    return (rand()%MAX_DIE + 1);
}

//make player go "step" steps on the board : 거치는 노드 이름을 모두 출력, 집을 지나면 에너지 보충
//(check if player is graduated : 졸업 학점 이상으로 집에 도착하거나 지나가면 그 자리에서 졸업)
void goForward(int player, int step)
{
    int i;
    void* homePtr = smmdb_getData(LISTNO_NODE, 0);

    printf("%s moves : %s", player_name[player],
           smmObj_getObjectName(smmdb_getData(LISTNO_NODE, player_position[player])));

    for (i=0;i<step;i++)
    {
        player_position[player] = (player_position[player] + 1) % board_nr;
        printf(" -> %s", smmObj_getObjectName(smmdb_getData(LISTNO_NODE, player_position[player])));

        //집(0번 노드)에 들어서는 순간 보충 에너지를 더함
        if (player_position[player] == 0)
        {
            if (player_credit[player] >= GRADUATE_CREDIT)
            {
                //졸업 : 이동을 멈추고 집에서 게임 종료
                player_isGraduated[player] = 1;
                printf("\n");
                return;
            }

            player_energy[player] += smmObj_getObjectEnergy(homePtr);
            printf("(energy +%i)", smmObj_getObjectEnergy(homePtr));
        }
    }
    printf("\n");
}

//find the grade from the player's grade history (없으면 NULL)
void* findGrade(int player, const char* lectureName)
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

//take the lecture : 성적을 랜덤으로 정하고, 수강 이력(grade list)에 추가
int takeLecture(int player, void* lecturePtr)
{
    int grade = rand() % SMMNODE_GRADE_MAX;
    void* gradePtr = smmObj_genObject(smmObj_getObjectName(lecturePtr),
                                      smmObj_getObjectType(lecturePtr),
                                      smmObj_getObjectCredit(lecturePtr),
                                      smmObj_getObjectEnergy(lecturePtr),
                                      grade);

    if (smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradePtr) != 0)
        return -1;

    player_credit[player] += smmObj_getObjectCredit(lecturePtr);
    player_energy[player] -= smmObj_getObjectEnergy(lecturePtr);

    return grade;
}

//ask the player whether to take(1) or drop(0) the lecture
static int askTakeLecture(int player)
{
    int c;

    while (1)
    {
        printf("%s, take the lecture? (t: take / d: drop) : ", player_name[player]);
        c = getchar();
        if (c == EOF)
            return 0;
        if (c != '\n')
            clearInputBuffer();

        if (c == 't' || c == 'T')
            return 1;
        if (c == 'd' || c == 'D')
            return 0;
        printf("[ERROR] please input t or d\n");
    }
}

//find the laboratory node index (없으면 -1)
static int findLabNode(void)
{
    int i;

    for (i=0;i<board_nr;i++)
    {
        if (smmObj_getObjectType(smmdb_getData(LISTNO_NODE, i)) == SMMNODE_TYPE_LABORATORY)
            return i;
    }
    return -1;
}

//try an experiment : 시도마다 실험실의 소요 에너지를 쓰고, 주사위가 기준값 이상이면 실험 종료
void doExperiment(int player, int die)
{
    void* labPtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int cost = smmObj_getObjectEnergy(labPtr);

    player_energy[player] -= cost;
    printf("-> experiment at %s : die %i (threshold %i), energy -%i (energy %i)\n",
           smmObj_getObjectName(labPtr), die, player_expThreshold[player], cost, player_energy[player]);

    if (die >= player_expThreshold[player])
    {
        player_isExperiment[player] = 0;
        printf("-> experiment succeeded! %s can move from the next turn.\n", player_name[player]);
    }
    else
    {
        printf("-> experiment failed... %s stays in the laboratory.\n", player_name[player]);
    }
}

//action code when a player stays at a node
void actionNode(int player)
{
    void* nodePtr = smmdb_getData(LISTNO_NODE, player_position[player]);
    int type = smmObj_getObjectType(nodePtr);
    int energy = smmObj_getObjectEnergy(nodePtr);

    switch(type)
    {
        //강의 : 에너지가 충분하고 이전에 듣지 않은 강의면 수강/드랍 선택
        case SMMNODE_TYPE_LECTURE:
        {
            int grade;

            printf("-> lecture %s (credit %i, energy %i)\n", smmObj_getObjectName(nodePtr),
                   smmObj_getObjectCredit(nodePtr), energy);

            if (findGrade(player, smmObj_getObjectName(nodePtr)) != NULL)
            {
                printf("-> %s already took this lecture.\n", player_name[player]);
                break;
            }
            if (player_energy[player] < energy)
            {
                printf("-> %s doesn't have enough energy (%i < %i).\n",
                       player_name[player], player_energy[player], energy);
                break;
            }
            if (askTakeLecture(player) == 0)
            {
                printf("-> %s dropped the lecture.\n", player_name[player]);
                break;
            }

            grade = takeLecture(player, nodePtr);
            if (grade >= 0)
                printf("-> %s took the lecture! grade : %s (credit %i, energy %i)\n",
                       player_name[player], smmObj_getGradeName(grade),
                       player_credit[player], player_energy[player]);
            break;
        }

        //식당 : 보충 에너지만큼 더함
        case SMMNODE_TYPE_RESTAURANT:
            player_energy[player] += energy;
            printf("-> %s ate at %s. energy +%i (energy %i)\n", player_name[player],
                   smmObj_getObjectName(nodePtr), energy, player_energy[player]);
            break;

        //보충 찬스 : 음식카드를 랜덤으로 한 장 골라 에너지를 더함
        case SMMNODE_TYPE_FOODCHANCE:
        {
            void* foodPtr;

            if (food_nr == 0)
                break;
            foodPtr = smmdb_getData(LISTNO_FOODCARD, rand() % food_nr);
            player_energy[player] += smmObj_getObjectEnergy(foodPtr);
            printf("-> %s picked a food card : %s! energy %+i (energy %i)\n", player_name[player],
                   smmObj_getObjectName(foodPtr), smmObj_getObjectEnergy(foodPtr), player_energy[player]);
            break;
        }

        //축제 : 축제카드를 랜덤으로 한 장 골라 미션 수행
        case SMMNODE_TYPE_FESTIVAL:
        {
            int c;

            if (festival_nr == 0)
                break;
            printf("-> %s picked a festival card. MISSION : %s\n", player_name[player],
                   smmObj_getObjectName(smmdb_getData(LISTNO_FESTCARD, rand() % festival_nr)));
            printf("   Press Enter when the mission is done: ");
            c = getchar();
            if (c != '\n' && c != EOF)
                clearInputBuffer();
            break;
        }

        //실험 : 실험중 상태로 전환, 성공 기준값을 랜덤으로 정하고 실험실로 이동
        case SMMNODE_TYPE_GOTOLAB:
        {
            int lab = findLabNode();

            if (lab < 0)
            {
                printf("-> there is no laboratory on the board.\n");
                break;
            }

            player_isExperiment[player] = 1;
            player_expThreshold[player] = rand() % MAX_DIE + 1;
            player_position[player] = lab;
            printf("-> %s goes to %s for an experiment! (success threshold : %i)\n", player_name[player],
                   smmObj_getObjectName(smmdb_getData(LISTNO_NODE, lab)), player_expThreshold[player]);
            break;
        }

        //실험실 : 단순히 머무르는 것만으로는 아무 일도 없음 (실험 시도는 doExperiment()에서 처리)
        //집 : 에너지 보충은 goForward()에서 처리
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
    int i;
    int turn;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (4 == fscanf(fp, "%199s %i %i %i", name, &type, &credit, &energy)) //read a node parameter set
    {
        void* nodePtr;

        if (type < 0 || type >= SMMNODE_TYPE_MAX)
        {
            printf("[ERROR] invalid node type %i (%s)\n", type, name);
            fclose(fp);
            return -1;
        }

        //store the parameter set
        nodePtr = smmObj_genObject(name, type, credit, energy, 0);
        if (smmdb_addTail(LISTNO_NODE, nodePtr) != 0)
        {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);

    board_nr = smmdb_len(LISTNO_NODE);
    printf("Total number of board nodes : %i\n", board_nr);

    //첫번째 노드는 반드시 집이어야 함
    if (board_nr == 0 || smmObj_getObjectType(smmdb_getData(LISTNO_NODE, 0)) != SMMNODE_TYPE_HOME)
    {
        printf("[ERROR] the first node of the board must be home!\n");
        return -1;
    }

    for (i=0;i<board_nr;i++)
    {
        void* nodePtr = smmdb_getData(LISTNO_NODE, i);
        printf("=> %2i. %-16s (%-10s), credit:%2i, energy:%2i\n", i,
               smmObj_getObjectName(nodePtr),
               smmObj_getTypeName(smmObj_getObjectType(nodePtr)),
               smmObj_getObjectCredit(nodePtr),
               smmObj_getObjectEnergy(nodePtr));
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (2 == fscanf(fp, "%199s %i", name, &energy)) //read a food parameter set
    {
        //store the parameter set (음식카드 : 이름 + 보충 에너지)
        if (smmdb_addTail(LISTNO_FOODCARD, smmObj_genObject(name, 0, 0, energy, 0)) != 0)
        {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);

    food_nr = smmdb_len(LISTNO_FOODCARD);
    printf("Total number of food cards : %i\n", food_nr);

    for (i=0;i<food_nr;i++)
    {
        void* foodPtr = smmdb_getData(LISTNO_FOODCARD, i);
        printf("=> %2i. %-16s energy:%2i\n", i,
               smmObj_getObjectName(foodPtr),
               smmObj_getObjectEnergy(foodPtr));
    }


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH,"r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (1 == fscanf(fp, "%199s", name)) //read a festival card string (띄어쓰기 없는 문자열)
    {
        //store the parameter set (축제카드 : 미션 내용)
        if (smmdb_addTail(LISTNO_FESTCARD, smmObj_genObject(name, 0, 0, 0, 0)) != 0)
        {
            fclose(fp);
            return -1;
        }
    }
    fclose(fp);

    festival_nr = smmdb_len(LISTNO_FESTCARD);
    printf("Total number of festival cards : %i\n", festival_nr);

    for (i=0;i<festival_nr;i++)
    {
        printf("=> %2i. %s\n", i, smmObj_getObjectName(smmdb_getData(LISTNO_FESTCARD, i)));
    }


    //2. Player configuration ---------------------------------------------------------------------------------
    printf("\n\n");
    do
    {
        int result;

        //input player number to player_nr
        printf("Input player number (1~%i): ", MAX_PLAYER);
        result = scanf("%d", &player_nr);
        if (result == EOF)
            return -1;
        if (result != 1)
            player_nr = 0; //숫자가 아닌 입력
        clearInputBuffer();

        if (player_nr <= 0 || player_nr > MAX_PLAYER)
            printf("[ERROR] player number should be 1~%i\n", MAX_PLAYER);
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    //시작 에너지 = 집 노드(0번)의 보충 에너지
    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));

    printf("\n%i players are generated.\n", player_nr);


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (isGraduated() < 0) //is anybody graduated?
    {
        int die_result;
        void* nodePtr;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling
        die_result = rolldie(turn);
        if (die_result < 0)
        {
            printf("\n[INFO] input is closed. game is stopped.\n");
            break;
        }
        printf("die result : %i\n", die_result);

        if (player_isExperiment[turn])
        {
            //실험중이면 이동하지 않고 실험 시도
            doExperiment(turn, die_result);
        }
        else
        {
            //4-3. go forward
            goForward(turn, die_result);
            if (player_isGraduated[turn])
                break; //졸업 → 게임 즉시 종료

            //4-4. take action at the destination node of the board
            nodePtr = smmdb_getData(LISTNO_NODE, player_position[turn]);
            printf("%s arrived at %s (%s)\n", player_name[turn],
                   smmObj_getObjectName(nodePtr),
                   smmObj_getTypeName(smmObj_getObjectType(nodePtr)));
            actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //5. game end : 졸업한 플레이어의 수강 이력 출력 ------------------------------------------------------------
    if ((i = isGraduated()) >= 0)
    {
        printf("\n******************************************************\n");
        printf("  GAME OVER! %s graduated with %i credits!\n", player_name[i], player_credit[i]);
        printf("******************************************************\n");
        printGrades(i);
    }

    return 0;
}
