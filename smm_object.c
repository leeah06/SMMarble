//
//  smm_node.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

#define MAX_NODETYPE    7
#define MAX_GRADE       9


//names for printing
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "experiment",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-",
    "B+", "B0", "B-",
    "C+", "C0", "C-"
};

static float smmGradePoint[MAX_GRADE] = {
    4.3, 4.0, 3.7,
    3.3, 3.0, 2.7,
    2.3, 2.0, 1.7
};


//structure definition of one object (board node, food card, festival card, grade)
typedef struct smmObject {
    char name[MAX_CHARNAME];
    smmObjType_e objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;



//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr;

    ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;        //allocation failed : main.c checks NULL and prints the error

    strncpy(ptr->name, name, MAX_CHARNAME-1);
    ptr->name[MAX_CHARNAME-1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}



//member retrieving
char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->name;
}

smmObjType_e smmObj_getObjectObjType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->objType;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    return ptr->grade;
}



//element to string
char* smmObj_getTypeName(int type)
{
    if (type < 0 || type >= MAX_NODETYPE)
        return "unknown";
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if ((int)grade < 0 || (int)grade >= MAX_GRADE)     //array index must be in the range
        return "unknown";
    return smmGradeName[grade];
}

float smmObj_getGradePoint(smmGrade_e grade)
{
    if ((int)grade < 0 || (int)grade >= MAX_GRADE)     //array index must be in the range
        return 0.0;
    return smmGradePoint[grade];
}
