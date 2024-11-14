#include<stdio.h>
#include<stdlib.h>
#include"mystring.h"
int main(){
    mystring var1 = {"", 0, 100};
    var1.name = (char*)malloc(sizeof(char)*100);
    push(&var1, 'a');
    push(&var1, 'r');
    push(&var1, 't');

    mystring var2 = {"", 0, 100};
    var2.name = (char*)malloc(sizeof(char)*100);
    push(&var2, 'h');
    push(&var2, 'e');
    push(&var2, 'l');
    push(&var2, 'l');
    push(&var2, 'o');

    mystring var3 = {"", 0, 100};
    var3.name = (char*)malloc(sizeof(char)*100);
    push(&var3, 'c');
    push(&var3, 'a');
    push(&var3, 't');
    push(&var3, 'n');
    push(&var3, 'i');
    push(&var3, 'p');

    mywords WAR = {NULL,0,100};
    pushwords(&WAR, var1);
    pushwords(&WAR, var1);
    pushwords(&WAR, var3);
    printstr(WAR);
    return 0;
}