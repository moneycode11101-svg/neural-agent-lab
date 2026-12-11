#include <iostream>
#include <cstdlib>
extern "C" const char* studio_exp15(int,int,unsigned,int);
int main(int c,char**v){if(c!=5)return 1;std::cout<<studio_exp15(atoi(v[1]),atoi(v[2]),strtoul(v[3],0,10),atoi(v[4]));}
