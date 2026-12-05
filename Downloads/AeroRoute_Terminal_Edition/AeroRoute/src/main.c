#include "engine.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
static bool number(const char*s,int*out){if(!s)return false;char*end;errno=0;long v=strtol(s,&end,10);if(errno||*end||end==s||v<0||v>1000000)return false;*out=(int)v;return true;}
static int flight(const char*s){return s&&strlen(s)==1&&*s>='A'&&*s<='C'?*s-'A':-1;}
int main(int argc,char**argv){if(argc>1&&!strcmp(argv[1],"--benchmark")){int seed=42,n=120;if(argc>4||(argc>2&&!number(argv[2],&seed))||(argc>3&&(!number(argv[3],&n)||n<1||n>B))){fputs("Usage: aeroroute --benchmark [seed] [1-1000 bags]\n",stderr);return 1;}benchmark(stdout,(unsigned)seed,n);return 0;}Sim s;init(&s,3);if(argc>1&&!strcmp(argv[1],"--demo")){demo(&s);advance(&s,4);failure(&s,1,true);advance(&s,20);failure(&s,1,false);run(&s);json(&s,stdout,true,"Demo completed");destroy(&s);return 0;}if(argc>1&&strcmp(argv[1],"--json")){fputs("Usage: aeroroute [--json|--demo|--benchmark]\n",stderr);destroy(&s);return 1;}char line[256];while(fgets(line,sizeof line,stdin)){if(!strchr(line,'\n')&&!feof(stdin)){int c;while((c=getchar())!='\n'&&c!=EOF){}json(&s,stdout,false,"Command too long");continue;}char*cmd=strtok(line," \t\r\n"),*a=strtok(NULL," \t\r\n"),*b=strtok(NULL," \t\r\n"),*c=strtok(NULL," \t\r\n"),*extra=strtok(NULL," \t\r\n");int x,y;bool ok=false;const char*msg="Invalid command or argument";if(!cmd)continue;if(extra){json(&s,stdout,false,msg);continue;}if(!strcmp(cmd,"quit")&&!a)break;
if(!strcmp(cmd,"status")&&!a){ok=true;msg="Current state";}
else if(!strcmp(cmd,"reset")&&number(a,&x)&&x<4&&!b){destroy(&s);init(&s,x);ok=true;msg="Reset";}
else if(!strcmp(cmd,"demo")&&!a){int p=s.policy;destroy(&s);init(&s,p);demo(&s);ok=true;msg="Demo loaded; step, fail or repair a conveyor";}
else if(!strcmp(cmd,"add")&&a&&b&&(!c||!strcmp(c,"pass")||!strcmp(c,"hold"))){ok=add(&s,a,flight(b),!c||!strcmp(c,"pass"));msg=ok?"Baggage registered":"Registration rejected (duplicate, invalid ID/flight or registry full)";}
else if((!strcmp(cmd,"fail")||!strcmp(cmd,"repair"))&&number(a,&x)&&!b){ok=failure(&s,x,!strcmp(cmd,"fail"));msg=ok?"Conveyor updated":"Unknown conveyor";}
else if(!strcmp(cmd,"reserve")&&number(a,&x)&&flight(b)>=0&&!c){ok=reserve(&s,x,flight(b));msg=ok?"Reservation updated (new admissions only)":"Unknown conveyor";}
else if(!strcmp(cmd,"release")&&number(a,&x)&&!b){ok=reserve(&s,x,-1);msg=ok?"Reservation released":"Unknown conveyor";}
else if(!strcmp(cmd,"deadline")&&flight(a)>=0&&number(b,&y)&&!c){ok=deadline(&s,flight(a),y);msg=ok?"Deadline updated":"Deadline must be at or after current time";}
else if(!strcmp(cmd,"step")&&!a){ok=true;msg=step(&s)?"Advanced to next event":"No pending movement; repair or release blocked conveyors if needed";}
else if(!strcmp(cmd,"advance")&&number(a,&x)&&x>=s.now&&!b){advance(&s,x);ok=true;msg="Clock advanced";}
else if(!strcmp(cmd,"run")&&!a){run(&s);ok=true;msg="Processed all runnable events; blocked bags may remain";}
json(&s,stdout,ok,msg);}destroy(&s);return 0;}
