//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    experiment,
    foodChance,
    festival
*/
typedef enum smmNode {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL,
    SMMNODE_TYPE_MAX
} smmNode_e;


/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum smmGrade {
    GRADE_A_PLUS = 0,
    GRADE_A_ZERO,
    GRADE_A_MINUS,
    GRADE_B_PLUS,
    GRADE_B_ZERO,
    GRADE_B_MINUS,
    GRADE_C_PLUS,
    GRADE_C_ZERO,
    GRADE_C_MINUS,
    GRADE_MAX
} smmGrade_e;


/* object type : what this object is used for */
typedef enum smmObjType {
    SMMOBJ_TYPE_BOARD = 0,      //board node
    SMMOBJ_TYPE_FOOD,           //food card
    SMMOBJ_TYPE_FEST,           //festival card
    SMMOBJ_TYPE_GRADE           //grade record of a player
} smmObjType_e;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
smmObjType_e smmObj_getObjectObjType(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getTypeName(int type);
char* smmObj_getGradeName(smmGrade_e grade);
float smmObj_getGradePoint(smmGrade_e grade);


#endif /* smm_object_h */
