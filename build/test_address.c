#include <assert.h>
typedef unsigned short W;
#include "../Windows/address.h"
static int valid(const char *s){
    W buf[128];
    int n=0;
    while(*s)buf[n++]=*s++;
    buf[n]=0;
    return validMac(buf);
}
int main(void){
    assert(valid("100.64.0.1"));
    assert(valid("100.127.255.255"));
    assert(!valid("100.63.0.1"));
    assert(!valid("100.128.0.1"));
    assert(!valid("100.064.0.1"));
    assert(!valid("100.64.256.1"));
    assert(!valid("100.64.1"));
    assert(!valid("100.64..1"));
    assert(!valid("100.64.1.1:47831"));
    assert(!valid("127.0.0.1"));
    assert(!valid(""));
}
