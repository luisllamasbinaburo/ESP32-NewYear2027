// SPDX-License-Identifier: Apache-2.0
#include "Scene.h"
#include <algorithm>
#include <cmath>
#include <new>

namespace demo {
namespace {
constexpr float tau=6.283185307f;
int sat(int n) { return std::max(0,std::min(255,n)); }
uint16_t rgb(int r,int g,int b) {
    return uint16_t((sat(r)>>3)<<11 | (sat(g)>>2)<<5 | (sat(b)>>3));
}
uint16_t blend(uint16_t a,uint16_t b,int t) {
    t=sat(t);
    int s=256-t;
    return uint16_t((((a&0xf800)*s+(b&0xf800)*t)>>8 & 0xf800) |
                    (((a&31)*s+(b&31)*t)>>8 & 31) |
                    (((a&0x07e0)*s+(b&0x07e0)*t)>>8 & 0x07e0));
}
const uint16_t ink=rgb(12,7,26),gold=rgb(255,188,55);
const uint16_t red=rgb(227,35,69),wine=rgb(147,19,58),ice=rgb(166,213,248),white=0xffff;
}
bool Scene::begin(int w,int h) {
    if (w<160 || w>480 || h<90 || h>270) return false;
    pixels_.reset(new(std::nothrow) uint16_t[W*H]);
    if (!pixels_) return false;
    w_=w; h_=h; carry_=tick_=0; gx_=gy_=0; paused_=false; theme_=burst_=0;
    draw();
    return true;
}
void Scene::tilt(float x,float y) {
    if (paused_) return;
    gx_=std::max(-1.f,std::min(1.f,x*config::TiltGain));
    gy_=std::max(-1.f,std::min(1.f,y*config::TiltGain));
}
void Scene::action() { if (!paused_) burst_=112; }
void Scene::update(uint32_t dt) {
    if (!paused_) {
        // A full cycle clears any manual burst.
        if (dt>=8000) burst_=0;
        carry_+=dt%8000;
        while (carry_>=25) {
            carry_-=25;
            tick_=(tick_+1)%320;
            if (burst_) --burst_;
        }
    }
    if (pixels_) draw();
}
void Scene::composeRows(int y,int count,uint16_t* out,bool swap) const {
    if (!out || !pixels_ || y<0 || y>=h_ || count<1 || count>h_-y) return;
    for (int j=y;j<y+count;j++) {
        const auto* row=pixels_.get()+(j*H/h_)*W;
        for (int i=0;i<w_;i++) {
            uint16_t c=row[i*W/w_];
            *out++=swap?uint16_t((c<<8)|(c>>8)):c;
        }
    }
}
void Scene::dot(int x,int y,uint16_t c) {
    if (unsigned(x)<W && unsigned(y)<H) pixels_[y*W+x]=c;
}
void Scene::box(int x,int y,int w,int h,uint16_t c) {
    int a=std::max(0,x),b=std::min(W+0,x+w);
    if (a>=b) return;
    for (int j=std::max(0,y);j<std::min(H+0,y+h);j++)
        std::fill(pixels_.get()+j*W+a,pixels_.get()+j*W+b,c);
}
void Scene::line(int x,int y,int u,int v,uint16_t c,int width) {
    int n=std::max(1,std::max(std::abs(x-u),std::abs(y-v)));
    for (int i=0;i<=n;i++) box(x+(u-x)*i/n-width/2,y+(v-y)*i/n-width/2,width,width,c);
}
void Scene::oval(int x,int y,int rx,int ry,uint16_t c) {
    for (int j=-ry;j<=ry;j++) {
        int r=int(rx*std::sqrt(1.f-float(j*j)/(ry*ry))+.4f);
        box(x-r,y+j,2*r+1,1,c);
    }
}

// Seven-row marquee numerals with a bevel and a drop shadow.
void Scene::digit(int x,int y,int digit,int size) {
    static const int masks[][7]={
        {14,17,17,17,17,17,14},{4,12,4,4,4,4,14},{14,17,1,6,8,16,31},
        {30,1,1,14,1,1,30},{31,1,2,4,4,8,8}
    };
    for (int pass=0;pass<3;pass++)
        for (int j=0;j<7;j++) for (int i=0;i<5;i++) {
            if (!(masks[digit==7?4:digit][j]&(16>>i))) continue;
            int a=x+i*size,b=y+j*size;
            if (!pass) box(a-2,b-2,size+6,size+8,ink);
            if (pass==1) box(a+1,b+3,size+1,size+1,rgb(198,65,41));
            if (pass==2) {
                box(a,b,size+1,size+1,blend(rgb(255,249,167),gold,40*j));
                box(a,b,size,1,white);
                dot(a+size/2,b+size/2,white);
            }
        }
}

void Scene::firework(int x,int y,float age,int radius,uint16_t color) {
    if (age<0 || age>1) return;
    if (age<.2f) {
        int h=int(103+(y-103)*age*5);
        for (int i=0;i<12;i++) dot(x,h+i,blend(color,ink,20*i));
        oval(x,h,1,1,white);
        return;
    }
    float t=(age-.2f)*1.25f;
    // Sample earlier positions along each spark's arc for the fading trails.
    for (int i=0;i<36;i++) {
        float a=tau*i/36+.12f;
        float dx=std::cos(a),dy=std::sin(a);
        float speed=radius*(i%3==0?.62f:1.f);
        for (int j=11;j>=0;j--) {
            float u=t-.014f*j;
            if (u<0) continue;
            float r=speed*u*(2-u);
            int px=x+int(dx*r+gx_*12*u);
            int py=y+int(dy*r+u*u*(18+gy_*9));
            int gain=int((1-u*u)*(j?315-22*j:590));
            if (i%2 && u>.7f && (tick_+i)%5<2) continue;
            dot(px,py,blend(ink,j?color:blend(color,white,130),gain));
            if (!j && i%2==0 && t<.8f) dot(px+1,py,color);
        }
    }
}

void Scene::draw() {
    float p=tick_*tau/320;
    const uint16_t horizons[]={rgb(89,44,138),rgb(7,119,145),rgb(177,50,91)};
    const uint16_t sparks[]={gold,rgb(255,78,144),rgb(75,239,255),rgb(169,130,255),rgb(115,255,177)};
    for (int y=0;y<H;y++) box(0,y,W,1,blend(rgb(8,10,46),horizons[theme_],y*2));
    for (int i=1;i<96;i++) {
        int x=i*157%239,y=i*31%93;
        int intensity=int(130+123*std::sin(p*3+i*7));
        dot(x,y,blend(ink,white,intensity));
        if (i%5==1 && intensity>215) {
            line(x-1,y,x+1,y,ice); line(x,y-2,x,y+2,white);
        }
    }
    // A waterfront skyline with shimmering reflections.
    for (int i=0;i<32;i++) {
        int x=i*8,h=6+(i*i*13+3*i)%19;
        if (i==3 || i==25) h=33;
        box(x,106-h,9,h,ink);
        if (h>21) {
            box(x+2,103-h,5,4,ink); line(x+4,105-h,x+4,96-h,ink);
            dot(x+4,96-h,red);
        }
        for (int j=0;j<h-3;j+=4) for (int k:{1,5}) if ((j+i+k)%3)
            box(x+k,103-j,2,2,(i+j)%4?gold:ice);
    }
    for (int j=0;j<29;j++) {
        int shift=int(3*std::sin(p*3+j*2));
        for (int x=0;x<W;x++) {
            auto c=pixels_[(105-j)*W+std::max(0,std::min(W-1,x+shift))];
            dot(x,106+j,blend(c,rgb(14,32,76),98+j*5));
        }
    }
    for (int i=0;i<85;i++) {
        int x=(i*67+int(4*std::sin(p+i))+W)%W;
        box(x,108+i*17%27,2+i%7,1,blend(horizons[theme_],ice,(i*17+tick_*4)%160));
    }
    for (int i=0;i<12;i++) {
        float age=((int(tick_)+320-i*320/12)%320)/99.f;
        firework(i%2?194+i*11%28:19+i*11%27,20+i*17%27,age,32+i%3*6,sparks[(i+theme_)%5]);
    }
    if (burst_) for (int i=0;i<3;i++)
        firework(40+80*i,23+(i%2)*16,(112-burst_-i*7)/98.f,49,sparks[(i+theme_+1)%5]);
    if (tick_<120) {
        // Sixty ticks form the countdown dial.
        oval(120,54,44,44,ink);
        oval(120,54,42,42,blend(ink,horizons[theme_],95));
        for (int i=0;i<60;i++) {
            float a=i*tau/60;
            int x=120+int(39*std::sin(a)),y=54-int(39*std::cos(a));
            int r=i%5?1:2;
            oval(x,y,r,r,i*2<=int(tick_)?gold:rgb(105,103,170));
        }
        int size=tick_%40<5?8:7;
        digit(120-5*size/2,54-7*size/2,3-tick_/40,size);
        return;
    }
    for (int i=0;i<65;i++) {
        int y=(i*43+(tick_-120)*135/80)%135;
        int x=i*113%240+int(6*std::sin(p*4+i));
        line(x,y,x+i%3-1,y+2,sparks[(i+theme_)%5]);
    }
    // Bitmap lettering for the Spanish greeting, including the tilde.
    static const int letters[][7]={
        {0,4,0,4,4,4,4},{31,16,16,30,16,16,16},{31,16,16,30,16,16,31},
        {16,16,16,16,16,16,31},{14,4,4,4,4,4,14},{31,1,2,4,8,16,31},
        {0,0,0,0,0,0,0},{14,17,17,31,17,17,17},{17,25,25,21,19,19,17},
        {14,17,17,17,17,17,14},{4,4,4,4,0,4,0}
    };
    box(51,11,138,24,ink);
    box(55,10,130,1,gold); box(55,35,130,1,gold);
    for (int k=0;k<11;k++) for (int j=0;j<7;j++) for (int i=0;i<5;i++)
        if (letters[k][j]&(16>>i)) box(55+12*k+i*2,18+j*2,2,2,white);
    box(151,14,4,2,white); box(155,15,4,2,white); box(159,13,2,2,white);
    const int year[]={2,0,2,7};
    for (int i=0;i<4;i++) digit(40+i*42,46+int(2*std::sin(p*3+i)),year[i],7);
}
}
