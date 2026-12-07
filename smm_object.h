#ifndef smm_object_h
#define smm_object_h
#define SMMNODE_TYPE_LECTURE 0
#define SMMNODE_TYPE_RESTAURANT 1
#define SMMNODE_TYPE_LABORATORY 2
#define SMMNODE_TYPE_HOME 3
#define SMMNODE_TYPE_GOTOLAB 4
#define SMMNODE_TYPE_FOODCHANCE 5
#define SMMNODE_TYPE_FESTIVAL 6
typedef int smmNode_e;
typedef int smmGrade_e;
#define SMMGRADE_APLUS 0
#define SMMGRADE_AZERO 1
#define SMMGRADE_AMINUS 2
#define SMMGRADE_BPLUS 3
#define SMMGRADE_BZERO 4
#define SMMGRADE_BMINUS 5
#define SMMGRADE_CPLUS 6
#define SMMGRADE_CZERO 7
#define SMMGRADE_CMINUS 8
#define SMMGRADE_DPLUS 9
#define SMMGRADE_DZERO 10
#define SMMGRADE_DMINUS 11
#define SMMGRADE_F 12
#define MAX_GRADE 13
#define SMMOBJ_BOARD 0
#define SMMOBJ_GRADE 1
#define SMMOBJ_FOOD 2
#define SMMOBJ_FESTIVAL 3
void *smmObj_genObject(const char *name, int kind, int type, int credit, int energy, int grade);
char *smmObj_getObjectName(void *obj);
int smmObj_getObjKind(void *obj);
int smmObj_getObjType(void *obj);
int smmObj_getObjCredit(void *obj);
int smmObj_getObjEnergy(void *obj);
int smmObj_getObjGrade(void *obj);
char *smmObj_getTypeName(smmNode_e type);
char *smmObj_getNodeName(smmNode_e type);
char *smmObj_getGradeName(smmGrade_e grade);
#endif
