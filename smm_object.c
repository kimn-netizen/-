//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static const char smmNodeName[SMMNODE_TYPE_MAX][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static const char smmGradeName[SMMNODE_GRADE_MAX][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

//object structure : 노드, 음식카드, 축제카드, 수강이력을 모두 이 한 형태로 표현
//(구조체 정의는 이 파일 안에서만 사용 가능)
typedef struct {
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int grade;
} smmObj_object_t;


//object generation
void* smmObj_genObject(const char* name, int type, int credit, int energy, int grade)
{
    smmObj_object_t* ptr = (smmObj_object_t*)malloc(sizeof(smmObj_object_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return ptr;
}


//member retrieving
const char* smmObj_getObjectName(void* ptr)
{
    return ((smmObj_object_t*)ptr)->name;
}

int smmObj_getObjectType(void* ptr)
{
    return ((smmObj_object_t*)ptr)->type;
}

int smmObj_getObjectCredit(void* ptr)
{
    return ((smmObj_object_t*)ptr)->credit;
}

int smmObj_getObjectEnergy(void* ptr)
{
    return ((smmObj_object_t*)ptr)->energy;
}

int smmObj_getObjectGrade(void* ptr)
{
    return ((smmObj_object_t*)ptr)->grade;
}


//element to string
const char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= SMMNODE_TYPE_MAX)
        return "unknown";
    return smmNodeName[type];
}

const char* smmObj_getGradeName(int grade)
{
    if (grade < 0 || grade >= SMMNODE_GRADE_MAX)
        return "unknown";
    return smmGradeName[grade];
}
