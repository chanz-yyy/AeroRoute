#include "engine.h"
#include <assert.h>
static bool less(Item a,Item b){return a.key<b.key||(a.key==b.key&&a.id<b.id);}
static void swap(Heap*h,int i,int j){Item t=h->a[i];h->a[i]=h->a[j];h->a[j]=t;h->pos[h->a[i].id]=i;h->pos[h->a[j].id]=j;}
void heap_init_n(Heap*h,int n){assert(n>=0&&n<=B);h->size=0;for(int i=0;i<n;i++)h->pos[i]=0;}
void heap_init(Heap*h){heap_init_n(h,B);}
void heap_set(Heap*h,int id,double key){assert(id>=0&&id<B);int i=h->pos[id];if(!i){i=++h->size;h->pos[id]=i;}h->a[i]=(Item){id,key};while(i>1&&less(h->a[i],h->a[i/2])){swap(h,i,i/2);i/=2;}while(2*i<=h->size){int j=2*i;if(j<h->size&&less(h->a[j+1],h->a[j]))j++;if(!less(h->a[j],h->a[i]))break;swap(h,i,j);i=j;}}
Item heap_pop(Heap*h){assert(h->size);Item r=h->a[1];swap(h,1,h->size);h->size--;h->pos[r.id]=0;int i=1;while(2*i<=h->size){int j=2*i;if(j<h->size&&less(h->a[j+1],h->a[j]))j++;if(!less(h->a[j],h->a[i]))break;swap(h,i,j);i=j;}return r;}
