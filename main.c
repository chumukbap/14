#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"
#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"


typedef struct {
    char name[MAX_CHARNAME];
    int position, energy, credit, graduated, experimenting, target;
} smmPlayer_t;
static smmPlayer_t *players;
static int playerCount;

static int addObject(int list, const char *name, int kind, int type, int credit, int energy, int grade)
{
    void *obj = smmObj_genObject(name, kind, type, credit, energy, grade);
    if (!obj) return -1;
    if (smmdb_addTail(list, obj) != 0) { free(obj); return -1; }
    return 0;
}
static void cleanup(void)
{
    for (int l=0; l<LISTNO_OFFSET_GRADE+MAX_PLAYER; l++)
        while (smmdb_len(l)>0) {
            /* Original database caches the last accessed node. Keep it at head
               while deleting tails; never access an emptied list again. */
            (void)smmdb_getData(l, 0);
            smmdb_deleteData(l, smmdb_len(l)-1);
        }
    free(players);
    players=NULL;
}
static int loadConfig(void)
{
    FILE *fp;
    char name[MAX_CHARNAME], row[1024], extra;
    int type, credit, energy;
    fp=fopen(BOARDFILEPATH,"r");
    if (!fp) { perror(BOARDFILEPATH); return -1; }
    while (fgets(row,sizeof row,fp)) {
        if (strspn(row," \t\r\n")==strlen(row)) continue;
        if (sscanf(row,"%199s %d %d %d %c",name,&type,&credit,&energy,&extra)!=4) { fclose(fp); return -1; }
        if (type<0 || type>6 || addObject(LISTNO_NODE,name,SMMOBJ_BOARD,type,credit,energy,-1)) { fclose(fp); return -1; }
    }
    if(ferror(fp)) { fclose(fp); return -1; }
    fclose(fp);
    fp=fopen(FOODFILEPATH,"r");
    if (!fp) { perror(FOODFILEPATH); return -1; }
    while (fgets(row,sizeof row,fp)) {
        if (strspn(row," \t\r\n")==strlen(row)) continue;
        if (sscanf(row,"%199s %d %c",name,&energy,&extra)!=2) { fclose(fp); return -1; }
        if (addObject(LISTNO_FOODCARD,name,SMMOBJ_FOOD,0,0,energy,-1)) { fclose(fp); return -1; }
    }
    if(ferror(fp)) { fclose(fp); return -1; }
    fclose(fp);
    fp=fopen("marbleFestConfig.txt","r");
    if (!fp) fp=fopen(FESTFILEPATH,"r");
    if (!fp) { perror(FESTFILEPATH); return -1; }
    while (fgets(row,sizeof row,fp)) {
        if (strspn(row," \t\r\n")==strlen(row)) continue;
        if (sscanf(row,"%199s %c",name,&extra)!=1) { fclose(fp); return -1; }
        if (addObject(LISTNO_FESTCARD,name,SMMOBJ_FESTIVAL,0,0,0,-1)) { fclose(fp); return -1; }
    }
    if(ferror(fp)) { fclose(fp); return -1; }
    fclose(fp);
    for (int l=0;l<3;l++) if (!smmdb_len(l)) return -1;
    if (smmObj_getObjType(smmdb_getData(LISTNO_NODE,0)) != SMMNODE_TYPE_HOME) {
        puts("First board node must be home."); return -1;
    }
    int lab=0, experiment=0;
    for(int i=0;i<smmdb_len(LISTNO_NODE);i++) {
        int t=smmObj_getObjType(smmdb_getData(LISTNO_NODE,i));
        if(t==SMMNODE_TYPE_LABORATORY) lab=1;
        if(t==SMMNODE_TYPE_GOTOLAB) experiment=1;
    }
    if(experiment && !lab) { puts("Experiment requires a laboratory."); return -1; }
    return 0;
}
static void printConfig(void)
{
    printf("Total number of board nodes : %d\n",smmdb_len(LISTNO_NODE));
    for(int i=0;i<smmdb_len(LISTNO_NODE);i++) {
        void *o=smmdb_getData(LISTNO_NODE,i);
        printf("%2d: %s | %s | credit=%d | energy=%d\n",i,smmObj_getObjectName(o),smmObj_getTypeName(smmObj_getObjType(o)),smmObj_getObjCredit(o),smmObj_getObjEnergy(o));
    }
    printf("Total number of food cards : %d\n",smmdb_len(LISTNO_FOODCARD));
    for(int i=0;i<smmdb_len(LISTNO_FOODCARD);i++) {
        void *o=smmdb_getData(LISTNO_FOODCARD,i);
        printf("Food %d: %s (%+d)\n",i,smmObj_getObjectName(o),smmObj_getObjEnergy(o));
    }
    printf("Total number of festival cards : %d\n",smmdb_len(LISTNO_FESTCARD));
    for(int i=0;i<smmdb_len(LISTNO_FESTCARD);i++) printf("Festival %d: %s\n",i,smmObj_getObjectName(smmdb_getData(LISTNO_FESTCARD,i)));
}
static int readLine(char *line, size_t size)
{
    if(!fgets(line,size,stdin)) return 0;
    if(!strchr(line,'\n') && !feof(stdin)) {
        int ch; while((ch=getchar())!='\n' && ch!=EOF) {}
        line[0]=0;
    }
    line[strcspn(line,"\r\n")]=0;
    return 1;
}
static int generate_player(int n, int initEnergy)
{
    players=malloc((size_t)n*sizeof *players);
    if (!players) return -1;
    playerCount=n;
    for(int i=0;i<n;i++) {
        do {
            printf("Player %d name: ",i+1); fflush(stdout);
            if(!readLine(players[i].name,sizeof players[i].name)) return -1;
        } while(!players[i].name[0] || strspn(players[i].name," \t")==strlen(players[i].name));
        players[i].experimenting=0; players[i].target=0;
        players[i].position=0; players[i].energy=initEnergy; players[i].credit=0; players[i].graduated=0;
    }
    return 0;
}
static void printPlayerStatus(void)
{
    puts("\n--- Player status ---");
    for(int i=0;i<playerCount;i++) {
        smmPlayer_t *p=&players[i];
        void *o=smmdb_getData(LISTNO_NODE,p->position);
        printf("%s | position=%d (%s) | energy=%d | credit=%d | experimenting=%s | graduated=%s\n",p->name,p->position,smmObj_getObjectName(o),p->energy,p->credit,p->experimenting?"yes":"no",p->graduated?"yes":"no");
    }
}
static int searchGrade(int i,const char *name)
{
    int list=LISTNO_OFFSET_GRADE+i;
    for(int j=0;j<smmdb_len(list);j++)
        if (!strcmp(name,smmObj_getObjectName(smmdb_getData(list,j)))) return j;
    return -1;
}
static void printGrades(int i)
{
    int list=LISTNO_OFFSET_GRADE+i;
    printf("\n--- %s grade history ---\n",players[i].name);
    if (!smmdb_len(list)) puts("No lectures completed yet.");
    for(int j=0;j<smmdb_len(list);j++) {
        void *o=smmdb_getData(list,j);
        printf("%s | grade=%s | credit=%d\n",smmObj_getObjectName(o),smmObj_getGradeName(smmObj_getObjGrade(o)),smmObj_getObjCredit(o));
    }
    printf("Total credit: %d\n",players[i].credit);
}
static void stepForward(int i,int steps)
{
    smmPlayer_t *p=&players[i];
    printf("Path: %s",smmObj_getObjectName(smmdb_getData(LISTNO_NODE,p->position)));
    for(int j=0;j<steps;j++) {
        p->position=(p->position+1)%smmdb_len(LISTNO_NODE);
        void *o=smmdb_getData(LISTNO_NODE,p->position);
        printf(" -> %s",smmObj_getObjectName(o));
        if(p->position==0) {
            p->energy+=smmObj_getObjEnergy(o);
            printf(" (home: energy +%d)",smmObj_getObjEnergy(o));
            if(p->credit>=GRADUATE_CREDIT) { p->graduated=1; break; }
        }
    }
    puts("");
}
static int actionNode(int i)
{
    smmPlayer_t *p=&players[i];
    void *o=smmdb_getData(LISTNO_NODE,p->position);
    int e=smmObj_getObjEnergy(o), c=smmObj_getObjCredit(o);
    char *name=smmObj_getObjectName(o), line[256];
    switch(smmObj_getObjType(o)) {
    case SMMNODE_TYPE_LECTURE:
        if(searchGrade(i,name)>=0) puts("Already completed. Lecture skipped.");
        else if(p->energy<e) puts("Not enough energy. Lecture skipped.");
        else {
            for(;;) {
                printf("Take lecture (y) or drop (n)? "); fflush(stdout);
                if(!readLine(line,sizeof line)) return 1;
                if(!strcmp(line,"y")||!strcmp(line,"Y")) break;
                if(!strcmp(line,"n")||!strcmp(line,"N")) { puts("Lecture dropped."); return 0; }
                if(!strcmp(line,"q")) return 1;
            }
            int grade=rand()%(SMMGRADE_CMINUS+1);
            if(addObject(LISTNO_OFFSET_GRADE+i,name,SMMOBJ_GRADE,SMMNODE_TYPE_LECTURE,c,0,grade)) return -1;
            p->energy-=e; p->credit+=c;
            printf("Lecture: grade %s, credit +%d, energy -%d\n",smmObj_getGradeName(grade),c,e);
            if(p->credit>=GRADUATE_CREDIT) puts("Graduation credit reached. Return home to graduate!");
        }
        break;
    case SMMNODE_TYPE_RESTAURANT:
        p->energy+=e; printf("Restaurant: energy +%d\n",e); break;
    case SMMNODE_TYPE_HOME: break;
    case SMMNODE_TYPE_LABORATORY: puts("Laboratory visit (not experimenting)."); break;
    case SMMNODE_TYPE_GOTOLAB:
        /* Direct transfer to first laboratory; no intervening board steps. */
        for(int j=0;j<smmdb_len(LISTNO_NODE);j++) {
            void *lab=smmdb_getData(LISTNO_NODE,j);
            if(smmObj_getObjType(lab)==SMMNODE_TYPE_LABORATORY) {
                p->position=j; p->experimenting=1; p->target=rand()%MAX_DIE+1;
                printf("Transfer: %s -> %s. Experiment target: %d\n",name,smmObj_getObjectName(lab),p->target);
                break;
            }
        }
        break;
    case SMMNODE_TYPE_FOODCHANCE:
        o=smmdb_getData(LISTNO_FOODCARD,rand()%smmdb_len(LISTNO_FOODCARD));
        e=smmObj_getObjEnergy(o); p->energy+=e;
        printf("Food card: %s, energy %+d\n",smmObj_getObjectName(o),e); break;
    case SMMNODE_TYPE_FESTIVAL:
        o=smmdb_getData(LISTNO_FESTCARD,rand()%smmdb_len(LISTNO_FESTCARD));
        printf("Festival mission: %s\nPerform the mission, then press Enter: ",smmObj_getObjectName(o)); fflush(stdout);
        if(!readLine(line,sizeof line) || !strcmp(line,"q")) return 1;
        break;
    }
    return 0;
}
static void experimentTurn(int i,int die)
{
    smmPlayer_t *p=&players[i];
    int e=smmObj_getObjEnergy(smmdb_getData(LISTNO_NODE,p->position));
    p->energy-=e;
    printf("Experiment: die=%d, target=%d, energy -%d\n",die,p->target,e);
    if(die>=p->target) { p->experimenting=0; puts("Experiment succeeded. Move next turn."); }
    else puts("Experiment failed. Stay in laboratory.");
}
static int rolldie(int i)
{
    char line[128];
    for(;;) {
        printf("%s: Enter to roll, g for grades, q to quit: ",players[i].name); fflush(stdout);
        if(!readLine(line,sizeof line)) return 0;
        if(line[0]=='q'||line[0]=='Q') return 0;
        if(line[0]=='g'||line[0]=='G') { printGrades(i); continue; }
        if(!line[0]) return rand()%MAX_DIE+1;
        puts("Invalid command.");
    }
}
int main(void)
{
    int n=0, winner=-1, status=0;
    char line[128], extra;
    srand((unsigned)time(NULL));
    if(loadConfig()) { puts("Configuration load failed."); cleanup(); return 1; }
    printConfig();
    for(;;) {
        printf("Number of players (1-%d): ",MAX_PLAYER); fflush(stdout);
        if(!readLine(line,sizeof line)) { cleanup(); return 0; }
        if(sscanf(line,"%d %c",&n,&extra)==1 && n>=1 && n<=MAX_PLAYER) break;
        puts("Invalid number. Try again.");
    }
    if(generate_player(n,smmObj_getObjEnergy(smmdb_getData(LISTNO_NODE,0)))) { cleanup(); return 1; }
    int i=0;
    while(1) {
        printPlayerStatus();
        int die=rolldie(i);
        if(!die) break;
        if(players[i].experimenting) { experimentTurn(i,die); i=(i+1)%n; continue; }
        printf("Dice: %d\n",die);
        stepForward(i,die);
        if(players[i].graduated) { winner=i; break; }
        void *o=smmdb_getData(LISTNO_NODE,players[i].position);
        printf("Dice: %d, destination: %s (%s)\n",die,smmObj_getObjectName(o),smmObj_getTypeName(smmObj_getObjType(o)));
        int action=actionNode(i);
        if(action) { if(action<0) { puts("Memory allocation failed."); status=1; } break; }
        if(players[i].graduated) { winner=i; break; }
        i=(i+1)%n;
    }
    printPlayerStatus();
    if(winner>=0) { printf("Winner: %s\n",players[winner].name); printGrades(winner); }
    puts("Game ended."); cleanup(); return status;
}