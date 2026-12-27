#pragma once
#include <unistd.h>
#include <pthread/qos.h>
#include <algorithm>
#include <array>
#include <cassert>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>
using namespace std;
using Clock=chrono::steady_clock;
struct Band{
 int u,q,l,r;
 bool ok(int x)const{int t=1LL*x*u%q;return l<=t&&t<=r;}
};
using Plan=vector<Band>;
bool stop(){return !access("STOP",F_OK);}
void init(){if(pthread_set_qos_class_self_np(QOS_CLASS_BACKGROUND,0))exit(3);}
void save(const string &s,string tag){
 string dest=(s.size()==1779?string(getenv("OUT"))+"/":"")+tag+".ans";
 assert(!ifstream(dest).good());
 ofstream f(dest);f<<s<<endl;assert(f.good());f.close();
 if(s.size()==1779){
   ofstream("STOP")<<dest<<endl;
   string cmd="python3 -B check.py "+tag;
   if(system(cmd.c_str()))abort();
 }
}
int dom(const Plan&b,int x){
 int m=0;
 for(int i=0;i<int(b.size());i++)if(b[i].ok(x))m|=1<<i;
 return m;
}
int pc(int x){return __builtin_popcount(x);}
