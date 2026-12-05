#ifndef ENGINE_H
#define ENGINE_H
#include <stdbool.h>
#include <stdio.h>
#define N 10
#define E 16
#define B 1000
#define H 2053
#define INF 1e20
#define LOG 80
 typedef struct {int id; double key;} Item;
 typedef struct {Item a[B+1]; int pos[B],size;} Heap;
 void heap_init(Heap*); void heap_init_n(Heap*,int); void heap_set(Heap*,int,double); Item heap_pop(Heap*);
 typedef enum {WAIT,TRANSIT,DONE,HOLD} State;
 typedef struct {int from,to,next,time,cap,load,head,tail,reserved,due,remaining; bool up; unsigned gen;} Edge;
 typedef struct {char id[32]; int flight,node,edge,next,arrival,deadline,finish,plan[N],len,pos,reroutes; bool cleared,pass; State state;} Bag;
 typedef struct {int time,edge; unsigned gen; unsigned long seq;} Event;
 typedef struct {Event *a; int size,cap; unsigned long seq;} Events;
 typedef struct {int time; char text[128];} Log;
 typedef struct {int now,n,policy,head[N],deadline[3],hash[H]; Edge edges[E]; Bag bags[B]; Events events; Log logs[LOG]; int log_next,log_count,routes,reroutes,failures,rejected,peak;} Sim;
 extern const char *nodes[N],*policies[4],*states[4];
 void init(Sim*,int); void destroy(Sim*); int lookup(const Sim*,const char*); bool add(Sim*,const char*,int,bool); bool failure(Sim*,int,bool); bool reserve(Sim*,int,int); bool deadline(Sim*,int,int); void dispatch(Sim*); bool step(Sim*); void advance(Sim*,int); void run(Sim*); double route(Sim*,int,int,bool,int*,int*,bool); void json(const Sim*,FILE*,bool,const char*); void demo(Sim*); void benchmark(FILE*,unsigned,int);
#endif
