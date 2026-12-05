/* clang -std=c11 -fsanitize=address,undefined test_math.c -o /tmp/test_math */
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
typedef unsigned short W;
#include "../Windows/math.h"
static int runs,rules;
static Box glyph(const W *s,int n,int p,int it,int draw,int x,int y){
    (void)it;(void)x;(void)y;
    assert(s&&n>0&&p>0);
    if(draw)runs++;
    return (Box){n*p/2,p*3/4,p/4};
}
static void line(int x,int y,int xx,int yy){
    (void)x;(void)y;(void)xx;(void)yy;rules++;
}
static Box render(const char *str){
    W buf[10000];int n=(int)strlen(str);
    assert(n<10000);
    for(int i=0;i<n;i++)buf[i]=(unsigned char)str[i];
    runs=rules=0;
    Box a=formula(buf,n,20,1,0,0,0);assert(!runs&&!rules);
    Box b=formula(buf,n,20,1,1,1,1);
    assert(a.w==b.w&&a.up==b.up&&a.down==b.down);
    return b;
}
int main(void){
    Box f=render("V_{out}=\\frac{1}{\\sqrt{1+(2\\pi fRC)^2}}");
    assert(!merr&&runs>8&&rules==5&&f.down>15);
    Box s=render("\\sum_{i=0}^{N-1}x_i+\\int_{-\\infty}^{\\infty}f(t)\\,dt");
    assert(!merr&&s.up>25&&s.down>12);
    render("\\left(\\frac{\\Delta V}{\\mathrm{LSB}}\\right)^2");assert(!merr&&rules==1);
    render("\\text{gain}+\\sqrt[3]{x}+\\overline{a}+\\hat{b}");assert(!merr&&rules==7);
    render("\\unknown{cmd}");assert(merr&&runs==1&&!rules);
    render("\\frac{x}{y");assert(merr&&runs==1&&!rules);
    render("{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{{x");assert(merr&&runs==1);
    char input[9000];memset(input,'x',8999);input[8999]=0;render(input);assert(runs==1);
    input[7000]=0;render(input);assert(merr&&runs==1);
    const char *chars="{}[]^_abc 123+-()\\&$";
    for(int i=0;i<25000;i++){
        int len=rand()%96;
        for(int j=0;j<len;j++)input[j]=chars[rand()%strlen(chars)];
        input[len]=0;render(input);
    }
    puts("Math layout tests passed.");
}
