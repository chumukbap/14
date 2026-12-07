#include "smm_common.h"
#include "smm_object.h"
#include <string.h>
#define MAX_NODETYPE 7
/* Private object: board, grade, or card. */
typedef struct {
    char name[MAX_CHARNAME];
    int kind, type, credit, energy, grade;
} smmObject_t;
static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture", "restaurant", "laboratory", "home", "gotoLab", "foodChance", "festival"
};
static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+", "A0", "A-", "B+", "B0", "B-", "C+", "C0", "C-", "D+", "D0", "D-", "F"
};
void *smmObj_genObject(const char *name, int kind, int type, int credit, int energy, int grade)
{
    smmObject_t *p = malloc(sizeof *p);
    if (!p) return NULL;
    strncpy(p->name, name, sizeof p->name - 1);
    p->name[sizeof p->name - 1] = 0;
    p->kind=kind; p->type=type; p->credit=credit; p->energy=energy; p->grade=grade;
    return p;
}
char *smmObj_getObjectName(void *obj) { return ((smmObject_t *)obj)->name; }
int smmObj_getObjKind(void *obj) { return ((smmObject_t *)obj)->kind; }
int smmObj_getObjType(void *obj) { return ((smmObject_t *)obj)->type; }
int smmObj_getObjCredit(void *obj) { return ((smmObject_t *)obj)->credit; }
int smmObj_getObjEnergy(void *obj) { return ((smmObject_t *)obj)->energy; }
int smmObj_getObjGrade(void *obj) { return ((smmObject_t *)obj)->grade; }
char *smmObj_getNodeName(smmNode_e t) { return t >= 0 && t < MAX_NODETYPE ? smmNodeName[t] : "unknown"; }
char *smmObj_getGradeName(smmGrade_e g) { return g >= 0 && g < MAX_GRADE ? smmGradeName[g] : "unknown"; }

char *smmObj_getTypeName(smmNode_e t) { return smmObj_getNodeName(t); }
