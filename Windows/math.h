/* A bounded TeX math subset. Build a display list once per layout, then
   position its runs and rules. Invalid input is displayed literally. */
#ifndef QUICKNOTES_MATH_H
#define QUICKNOTES_MATH_H
typedef struct {int w,up,down;} Box;
static Box glyph(const W *,int,int,int,int,int,int);
static void line(int,int,int,int);
typedef struct {const W *s; int n,px,x,y; W c; unsigned char italic;} MRun;
static MRun mr[4096];
static W mchars[16384];
static int mn,mc,mi,me,merr,mdisplay;
static const W *ms;
static int mmax(int a,int b){return a>b?a:b;}
static int mspace(int c){return c==' '||c=='\n'||c=='\r'||c=='\t';}
static int malpha(int c){return (c>='a'&&c<='z')||(c>='A'&&c<='Z');}
static int mpeek(void){return mi<me?ms[mi]:0;}
static void mskip(void){while(mspace(mpeek()))mi++;}
static int meq(int pos,int n,const char *s){
    int i=0;
    while(i<n&&s[i]&&ms[pos+i]==(unsigned char)s[i])i++;
    return i==n&&!s[i];
}
static void mmove(int a,int b,int dx,int dy){
    for(;a<b;a++){mr[a].x+=dx;mr[a].y+=dy;}
}
static void mrule(int x,int y,int xx,int yy){
    if(mn>=4096){merr=1;return;}
    /* px == 0 identifies a rule. n and c are not used for its endpoint. */
    mr[mn++]=(MRun){0,xx-x,0,x,y,(W)(yy-y),0};
}
static Box mrun(const W *s,int n,int p,int it){
    if(!n)return (Box){0,0,0};
    if(mn>=4096){merr=1;return (Box){0,0,0};}
    mr[mn++]=(MRun){s,n,p,0,0,0,(unsigned char)it};
    return glyph(s,n,p,it,0,0,0);
}
static Box mchar(W c,int p,int it){
    if(mc>=16384){merr=1;return (Box){0,0,0};}
    mchars[mc++]=c;return mrun(mchars+mc-1,1,p,it);
}
static Box mpad(Box b,int start,int d){mmove(start,mn,d,0);b.w+=2*d;return b;}
static const struct {const char *name;W c;int kind;} msymbols[]={
 {"alpha",945,1},{"beta",946,1},{"gamma",947,1},{"delta",948,1},{"epsilon",1013,1},{"varepsilon",949,1},
 {"zeta",950,1},{"eta",951,1},{"theta",952,1},{"vartheta",977,1},{"iota",953,1},{"kappa",954,1},
 {"lambda",955,1},{"mu",956,1},{"nu",957,1},{"xi",958,1},{"omicron",959,1},{"pi",960,1},{"varpi",982,1},
 {"rho",961,1},{"varrho",1009,1},{"sigma",963,1},{"varsigma",962,1},{"tau",964,1},{"upsilon",965,1},
 {"phi",981,1},{"varphi",966,1},{"chi",967,1},{"psi",968,1},{"omega",969,1},
 {"Gamma",915,0},{"Delta",916,0},{"Theta",920,0},{"Lambda",923,0},{"Xi",926,0},{"Pi",928,0},
 {"Sigma",931,0},{"Upsilon",933,0},{"Phi",934,0},{"Psi",936,0},{"Omega",937,0},
 {"partial",8706,0},{"nabla",8711,0},{"infty",8734,0},{"ell",8467,0},{"hbar",8463,0},
 {"pm",177,2},{"mp",8723,2},{"times",215,2},{"cdot",8901,2},{"div",247,2},{"ast",8727,2},
 {"le",8804,2},{"leq",8804,2},{"ge",8805,2},{"geq",8805,2},{"ne",8800,2},{"neq",8800,2},
 {"ll",8810,2},{"gg",8811,2},{"approx",8776,2},{"sim",8764,2},{"simeq",8771,2},{"equiv",8801,2},
 {"cong",8773,2},{"propto",8733,2},{"parallel",8741,2},{"perp",8869,2},{"angle",8736,0},
 {"circ",8728,0},{"degree",176,0},{"bullet",8226,0},{"ldots",8230,0},{"dots",8230,0},{"cdots",8943,0},
 {"to",8594,2},{"rightarrow",8594,2},{"leftarrow",8592,2},{"leftrightarrow",8596,2},
 {"Rightarrow",8658,2},{"Leftarrow",8656,2},{"Leftrightarrow",8660,2},{"implies",8658,2},{"iff",8660,2},
 {"mapsto",8614,2},{"uparrow",8593,0},{"downarrow",8595,0},{"in",8712,2},{"notin",8713,2},
 {"subset",8834,2},{"subseteq",8838,2},{"cup",8746,2},{"cap",8745,2},{"forall",8704,0},{"exists",8707,0},
 {"emptyset",8709,0},{"oplus",8853,2},{"otimes",8855,2},{"Re",8476,0},{"Im",8465,0},
 {"langle",10216,0},{"rangle",10217,0},{"lceil",8968,0},{"rceil",8969,0},{"lfloor",8970,0},{"rfloor",8971,0},
 {"vert",'|',0},{"lvert",'|',0},{"rvert",'|',0},{"Vert",8214,0},{"lVert",8214,0},{"rVert",8214,0},
 {"int",8747,3},{"iint",8748,3},{"iiint",8749,3},{"oint",8750,3},{"sum",8721,4},{"prod",8719,4},
 {"bigcup",8899,4},{"bigcap",8898,4},{0,0,0}
};
static const char *const mops[]={"sin","cos","tan","cot","sec","csc","arcsin","arccos","arctan","sinh","cosh","tanh","log","ln","lg","exp","lim","min","max","sup","inf","arg","det","mod","gcd",0};
static Box mseq(int p,int depth,int end);
static Box matom(int p,int depth,int *large);
static Box marg(int p,int depth){
    int dummy=0;mskip();return matom(p,depth+1,&dummy);
}
static int msmaller(int p){return mmax(6,(p*72+50)/100);}
static Box matom(int p,int depth,int *large){
    Box z={0,0,0};int start=mn,c=mpeek();
    if(depth>32||merr||!c||c=='}'||c=='^'||c=='_'){merr=1;return z;}
    mi++;
    if(c=='{')return mseq(p,depth+1,'}');
    if(c!='\\'){
        if(c=='&'||c=='$'){merr=1;return z;}
        if(c>=0xd800&&c<=0xdbff&&mpeek()>=0xdc00&&mpeek()<=0xdfff){mi++;return mrun(ms+mi-2,2,p,0);}
        Box b=mchar(c=='-'?8722:c,p,malpha(c));
        return (c=='='||c=='+'||c=='-'||c=='<'||c=='>')?mpad(b,start,p/7):b;
    }
    int a=mi;while(malpha(mpeek()))mi++;
    int n=mi-a;
    if(!n){
        c=mpeek();if(!c){merr=1;return z;}mi++;
        if(c==','||c==':'||c==';'||c==' '||c=='!')return (Box){c=='!'?0:p/(c==','?6:4),0,0};
        if(c=='\\'){merr=1;return z;}
        return mchar(c=='|'?8214:c,p,0);
    }
#define MC(name) meq(a,n,name)
    if(MC("quad")||MC("qquad"))return (Box){p*(n==4?1:2),0,0};
    if(MC("left")||MC("right")||MC("big")||MC("Big")||MC("bigl")||MC("bigr")||MC("Bigl")||MC("Bigr")){
        mskip();if(mpeek()=='.'){mi++;return z;}return marg(p*11/10,depth);
    }
    if(MC("frac")||MC("dfrac")||MC("tfrac")){
        int q=MC("tfrac")?msmaller(p):mmax(7,p*9/10),gap=mmax(2,p/9),bar=-p/4;
        Box top=marg(q,depth);int middle=mn;Box bot=marg(q,depth);
        int w=mmax(top.w,bot.w)+gap*2;
        int y1=bar-gap-top.down,y2=bar+gap+bot.up;
        mmove(start,middle,(w-top.w)/2,y1);mmove(middle,mn,(w-bot.w)/2,y2);
        mrule(1,bar,w-1,bar);return (Box){w,top.up-y1,y2+bot.down};
    }
    if(MC("sqrt")){
        mskip();Box index=z;
        if(mpeek()=='['){mi++;index=mseq(msmaller(msmaller(p)),depth+1,']');}
        int middle=mn;Box b=marg(p,depth);
        int gap=mmax(2,p/10),t=-b.up-gap,d=b.down,r=mmax(5,p/2),x=mmax(0,index.w-r/3);
        int iy=(t+d)/2-index.down-gap;
        mmove(start,middle,0,iy);mmove(middle,mn,x+r+gap,0);
        mrule(x,(t+d)/2,x+r/4,(t+d)/2-gap);mrule(x+r/4,(t+d)/2-gap,x+r/2,d);
        mrule(x+r/2,d,x+r,t);mrule(x+r,t,x+r+b.w+gap*2,t);
        return (Box){x+r+b.w+gap*2,mmax(-t,index.up-iy),d+1};
    }
    if(MC("overline")||MC("bar")||MC("underline")||MC("hat")||MC("widehat")||MC("vec")||MC("dot")||MC("ddot")||MC("tilde")){
        Box b=marg(p,depth);int y=-b.up-2,x=b.w/2;
        if(MC("underline")){mrule(0,b.down+1,b.w,b.down+1);b.down+=3;return b;}
        if(MC("hat")||MC("widehat")){mrule(0,y,x,y-3);mrule(x,y-3,b.w,y);}
        else if(MC("dot")||MC("ddot")){int e=MC("dot")?0:3;mrule(x-e-1,y,x-e+1,y);mrule(x+e-1,y,x+e+1,y);}
        else if(MC("tilde")){mrule(0,y,x/2,y-2);mrule(x/2,y-2,x+x/2,y);mrule(x+x/2,y,b.w,y-2);}
        else {mrule(0,y,b.w,y);if(MC("vec")){mrule(b.w-4,y-3,b.w,y);mrule(b.w-4,y+3,b.w,y);}}
        b.up+=6;return b;
    }
    if(MC("text")||MC("textrm")||MC("mathrm")||MC("operatorname")||MC("mathsf")||MC("mathbf")||MC("mathit")){
        mskip();if(mpeek()!='{'){merr=1;return z;}mi++;int from=mi;
        while(mi<me&&mpeek()!='}'&&mpeek()!='{'&&mpeek()!='\\'&&mpeek()!='^'&&mpeek()!='_')mi++;
        if(mpeek()=='}'){mi++;return mrun(ms+from,mi-from-1,p,MC("mathit"));}
        mi=from;return mseq(p,depth+1,'}');
    }
    if(MC("mathcal")||MC("mathbb")){
        mskip();int grouped=mpeek()=='{';if(grouped)mi++;
        c=mpeek();if(c)mi++;if(grouped&&mpeek()=='}')mi++;else if(grouped)merr=1;
        int u=MC("mathcal")?(c=='L'?8466:c=='F'?8497:c=='H'?8459:c=='E'?8496:c=='R'?8475:0):
          (c=='R'?8477:c=='C'?8450:c=='N'?8469:c=='Z'?8484:c=='Q'?8474:0);
        if(!u)merr=1;return mchar(u,p,0);
    }
    for(int i=0;msymbols[i].name;i++)if(MC(msymbols[i].name)){
        int kind=msymbols[i].kind;*large=kind>=3?kind:0;
        Box b=mchar(msymbols[i].c,kind>=3?(mdisplay?p*3/2:p*5/4):p,kind==1);
        return kind==2?mpad(b,start,p/7):b;
    }
    for(int i=0;mops[i];i++)if(MC(mops[i])){
        if(MC("lim")||MC("sup")||MC("inf")||MC("max")||MC("min"))*large=4;
        Box b=mrun(ms+a,n,p,0);b.w+=p/12;return b;
    }
#undef MC
    merr=1;return z;
}
static Box mseq(int p,int depth,int end){
    Box total={0,0,0};if(depth>32)merr=1;
    while(!merr){
        mskip();int c=mpeek();if(c==end){if(end)mi++;return total;}
        if(!c){merr=1;break;}
        int start=mn,large=0;
        Box b=matom(p,depth+1,&large),sub={0,0,0},sup={0,0,0};
        int baseEnd=mn,lo=-1,hi=-1,loEnd=0,hiEnd=0,limits=large==4&&mdisplay;
        mskip();
        if(large&&mi+7<=me&&meq(mi,7,"\\limits")&&(mi+7==me||!malpha(ms[mi+7]))){limits=1;mi+=7;mskip();}
        if(large&&mi+9<=me&&meq(mi,9,"\\nolimits")&&(mi+9==me||!malpha(ms[mi+9]))){limits=0;mi+=9;mskip();}
        while(!merr&&(mpeek()=='_'||mpeek()=='^')){
            int below=ms[mi++]=='_';
            if((below?lo:hi)>=0){merr=1;break;}
            if(below){lo=mn;sub=marg(msmaller(p),depth);loEnd=mn;}
            else{hi=mn;sup=marg(msmaller(p),depth);hiEnd=mn;}
            mskip();
        }
        if(lo>=0||hi>=0){
            int w=limits?mmax(b.w,mmax(sub.w,sup.w)):b.w+1+mmax(sub.w,sup.w);
            int sy=limits?b.down+sub.up+1:mmax(p/3,b.down+sub.up/2);
            int ty=limits?-b.up-sup.down-1:-mmax(p/2,b.up-sup.up/2);
            if(lo>=0&&hi>=0)sy=mmax(sy,ty+sup.down+sub.up+1);
            if(limits)mmove(start,baseEnd,(w-b.w)/2,0);
            if(lo>=0){mmove(lo,loEnd,limits?(w-sub.w)/2:b.w+1,sy);b.down=mmax(b.down,sy+sub.down);}
            if(hi>=0){mmove(hi,hiEnd,limits?(w-sup.w)/2:b.w+1,ty);b.up=mmax(b.up,sup.up-ty);}
            b.w=w+1;
        }
        mmove(start,mn,total.w,0);total.w+=b.w;
        total.up=mmax(total.up,b.up);total.down=mmax(total.down,b.down);
    }
    return total;
}
static Box formula(const W *s,int len,int px,int display,int draw,int x,int baseline){
    if(len<=0)return (Box){0,0,0};
    if(len>8192)return glyph(s,len,px,0,draw,x,baseline);
    mn=mc=mi=merr=0;ms=s;me=len;mdisplay=display;
    Box b=mseq(px,0,0);
    if(merr||mi!=me)return glyph(s,len,px,0,draw,x,baseline);
    if(draw)for(int i=0;i<mn;i++){
        MRun r=mr[i];
        if(r.px)glyph(r.s,r.n,r.px,r.italic,1,x+r.x,baseline+r.y);
        else line(x+r.x,baseline+r.y,x+r.x+r.n,baseline+r.y+(short)r.c);
    }
    return b;
}
#endif
