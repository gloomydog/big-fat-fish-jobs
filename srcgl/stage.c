// 舞台と1画面の組み立て。床の映り込み → 書庫 → 2人 → 光と粒 → 文字、の順に描く
#include "gl.h"
extern V3 ax;
Cam cam;float zb[W*H];int gl_ok,rw=W*3,rh=H*3;static GLuint sp,svao,wall,csp,wsp,nbp,neb,fbm,fbr,cm,dm,ct,rfb,rft,rfd;static int mw,mh,mm,ms_=4,wph=-1;
int proj(V3 p,float*sx,float*sy,float*z){float dx=p.x-cam.x,dz=p.z-cam.z,rx=dx*cam.c-dz*cam.s,h_=dx*cam.s+dz*cam.c,dy=p.y-cam.y,rz=h_*cam.pc-dy*cam.ps;*z=rz;if(rz<8){*sx=-999;*sy=-999;return 0;}gx_z=rz;*sx=W/2+cam.f*rx/rz;*sy=cam.hor-cam.f*(dy*cam.pc+h_*cam.ps)/rz;return 1;}
GLuint gl_prog(const char*vs,const char*fs){GLuint p=glCreateProgram();for(int i=0;i<2;i++){GLuint s=glCreateShader(i?GL_FRAGMENT_SHADER:GL_VERTEX_SHADER);const char*q=i?fs:vs;glShaderSource(s,1,&q,0);glCompileShader(s);GLint ok;glGetShaderiv(s,GL_COMPILE_STATUS,&ok);if(!ok){char b[2000];glGetShaderInfoLog(s,2000,0,b);fprintf(stderr,"shionari: shader: %s\n",b);exit(1);}glAttachShader(p,s);glDeleteShader(s);}
  glLinkProgram(p);GLint ok;glGetProgramiv(p,GL_LINK_STATUS,&ok);if(!ok){char b[2000];glGetProgramInfoLog(p,2000,0,b);fprintf(stderr,"shionari: shader: %s\n",b);exit(1);}return p;}
GLuint gl_tex(int w,int h,const void*d,int mip){GLuint t;glGenTextures(1,&t);glBindTexture(GL_TEXTURE_2D,t);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA8,w,h,0,GL_RGBA,GL_UNSIGNED_BYTE,d);if(mip)glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);if(mip){float an=4;glTexParameterf(GL_TEXTURE_2D,GL_TEXTURE_MAX_ANISOTROPY_EXT,an);}return t;}
static const char*VS="#version 330 core\nout vec2 v;void main(){v=vec2((gl_VertexID<<1)&2,gl_VertexID&2);gl_Position=vec4(v*2.-1.,0.,1.);}";
static const char*FS="in vec2 v;out vec4 o;uniform vec4 C;uniform vec4 D;uniform vec2 T;uniform vec4 A[2];uniform sampler2D nz,vz;uniform float gt;uniform sampler2D wall,refl;uniform sampler2D neb;\n"
"const float PI2=6.2831853,ROUND=460.,WALL=720.;const vec3 base[3]=vec3[](vec3(.31,.19,.22),vec3(.095,.125,.30),vec3(.11,.29,.47)),ln[3]=vec3[](vec3(.60,.38,.30),vec3(.25,.32,.58),vec3(.42,.69,.82)),top[3]=vec3[](vec3(.08,.04,.08),vec3(.02,.03,.09),vec3(.05,.10,.27)),ring[3]=vec3[](vec3(1.,.76,.44),vec3(.60,.70,1.),vec3(1.,.90,.63));\n"
"vec3 shelf(float u,float h,float lod){float y=(206.-h/1.4)/270.;vec3 c=textureLod(wall,vec2(u,max(y,.002)),lod).rgb;return mix(c,top[ph],clamp(-y*3.2,0.,1.));}\n"
"float ln_(float d,float w){return 1.-smoothstep(w*.5,w*1.5,d);}\n"
/* ---- ジェミニの舞台: 上も下も星空。床は星を映す円盤 ---- */
"vec4 hs(vec3 p){vec4 q=fract(p.xyzx*vec4(.1031,.1030,.0973,.1099));q+=dot(q,q.wzxy+33.33);return fract((q.xxyz+q.yzzw)*q.zywx);}\n"
"vec3 stars(vec3 n,float N,float dens,float size,float px,float cr){vec3 a=abs(n);vec2 p;float f;if(a.x>a.y&&a.x>a.z){p=n.zy/a.x;f=n.x>0.?1.:2.;}else if(a.z>a.y){p=n.xy/a.z;f=n.z>0.?3.:4.;}else{p=n.xz/a.y;f=n.y>0.?5.:6.;}\n"
" vec2 g=p*N,c=floor(g);vec4 h=hs(vec3(c,f*37.+N));if(h.x>dens)return vec3(0.);vec2 q=(g-c-.5-(h.yz-.5)*(cr>0.?.3:.7))/N;float tw=.55+.45*sin(gt*(.5+h.w*1.6)+h.y*50.),r=max(size*(.6+h.w*.8),px*.75),b=min(size*size*1.4/(r*r),1.);\n"
" vec3 k=h.w<.45?vec3(.80,.90,1.):h.w<.65?vec3(1.,.80,.95):h.w<.85?vec3(1.,.93,.74):vec3(.74,.80,1.);float l=exp(-dot(q,q)/(r*r)*1.6)*b*(.45+.75*tw);\n"
" if(cr>0.){vec2 e=abs(q)/(cr*(.55+.6*tw));e.x*=1.5;float z=max(1.-pow(e.x+1e-4,.5)-pow(e.y+1e-4,.5),0.);l+=z*z*3.+.20*tw*exp(-dot(q,q)/(cr*cr)*9.);}return k*l;}\n" // cr>0: 髪飾りと同じ、十字にまたたく星
"vec3 heaven(vec3 n,float px,float lod){vec3 c=textureLod(neb,vec2(atan(n.x,n.z)/PI2+.5,asin(clamp(n.y,-1.,1.))/3.14159265+.5),lod).rgb;c+=stars(n,6.,.50,.0024,px,.056);if(lod<.5)c+=stars(n,26.,.42,.0021,px,0.)*1.15;return c;}\n"
"vec3 cas(float u,float h,float lod){vec3 c=textureLod(neb,vec2(u,clamp(h/560.,.002,.998)),lod).rgb;return h>560.&&ph==0?c*max(1.-(h-560.)/200.,0.):c;}\n"
"float vn(vec2 p){return texture(nz,p/64.).r;}float fb2(vec2 p){return vn(p)*.52+vn(p*2.1+5.)*.28+vn(p*4.3+9.)*.20;}vec3 vor(vec2 p){return texture(vz,p/16.).rgb;}\n" // x: 割れ目までの近さ y: 欠片の番号
"void main(){vec2 s=vec2(v.x*480.,(1.-v.y)*270.);float e_=(s.y-D.w)/D.z,F=T.y-e_*T.x,k=(s.x-240.)/D.z/F,r=D.z*(T.x+e_*T.y)/F;vec2 d=vec2(D.x+D.y*k,D.y-D.x*k);float a=dot(d,d),b=dot(C.xz,d),c=dot(C.xz,C.xz)-WALL*WALL,t=(-b+sqrt(max(b*b-a*c,0.)))/a;vec3 nd=normalize(vec3(d.x,-r/D.z,d.y));float px=fwidth(v.y)*270./D.z;vec2 q=C.xz+d*t;float u=atan(q.x,q.y)/PI2+.5,zf=r>.2?D.z*C.y/r:1e9;vec3 col;\n"
" if(sky==1){vec2 X=C.xz+d*min(zf,1e5);float R=length(X),w=fwidth(v.y)*270.*zf/D.z*(1.+zf/max(C.y,1.)*.5)+.2;if(zf>1e5||R>ROUND+9.)col=heaven(nd,px,0.)*(zf>1e5?1.:.9);\n"
"  else{vec3 m=normalize(vec3(nd.x,-nd.y,nd.z)+vec3(sin(X.y*.05+gt*.35),0.,sin(X.x*.06-gt*.3))*.004);float fr=(1.-m.y)*(1.-m.y);col=base[ph==2?1:ph]*vec3(.34,.42,.80)*(ph==0?.62:ph==1?.60:.75)+heaven(m,px*1.3,.6)*(.42+.45*fr);\n"
"   float e=max(ln_(abs(R-ROUND),w*2.4),max(ln_(abs(R-ROUND+13.),w*.8),max(ln_(abs(R-300.),w),ln_(abs(R-128.),w))));if(ph==1){float an=atan(X.x,X.y)+gt*.012,k1=abs(fract(an/PI2*72.)-.5)*PI2*R/72.,k2=abs(fract(an/PI2*12.)-.5)*PI2*R/12.;k1=PI2*R/144.-k1;k2=PI2*R/24.-k2;e=max(e,ln_(k1,w)*step(424.,R)*step(R,447.));e=max(e,ln_(k2,w*1.6)*step(300.,R)*step(R,447.));for(int i=0;i<4;i++){float a=float(i)*1.5708+gt*.012;vec2 n=vec2(cos(a),sin(a)),m=vec2(-n.y,n.x);e=max(e,ln_(abs(length(X-n*86.)-214.),w)*step(R,300.));}e=max(e,ln_(abs(R-212.),w*1.4));}\n"
"   if(ph==2){vec3 q=vor(X/84.);float g=smoothstep(200.,430.,R),cr=smoothstep(.10,.02,q.x);col=mix(col,heaven(nd,px,0.)*.9,cr*g);e=max(e*(1.-cr*g),smoothstep(.05,.0,abs(q.x-.10))*(.25+.75*g)*1.1);col+=vec3(.55,.22,.95)*exp(-abs(q.x-.08)*16.)*.22*g;float sp=.5+.5*cos(2.*atan(X.x,X.y)-6.*log(R*.01+.05)+gt*.08);col+=vec3(.50,.26,.85)*pow(sp,3.)*exp(-R/170.)*.55;}\n"
"   for(int i=0;i<2&&ph==0;i++){vec2 l=abs(i==0?X:vec2(X.x+X.y,X.x-X.y)*.70711)/(i==0?300.:128.);if(max(l.x,l.y)<1.05){l=max(l,1e-3);vec2 h=sqrt(l);float d_=abs(1.-h.x-h.y)/length(.5/h/(i==0?300.:128.));e=max(e,ln_(d_,w*1.1)*step(max(l.x,l.y),1.));}}\n" // 床に彫った星
"   col=mix(col,vec3(.62,.70,1.),e*.50);vec4 rf=texture(refl,v);col=mix(col,rf.rgb/max(rf.a,.01),rf.a*.42);for(int i=0;i<2;i++){float g=length(X-A[i].xy)/A[i].z;col*=1.-A[i].w*(1.-smoothstep(.15,1.,g));}\n"
"   if(R>=ROUND)col+=vec3(.30,.36,.75)*(1.-(R-ROUND)/9.);}\n"
"  vec2 e=v-.5;col*=1.05-.45*dot(e,e);o=vec4(col,1.);return;}\n"
" if(sky==2){if(zf>=t){float h=C.y-r*t/D.z,U=u*12.;col=cas(u,h,0.);float i=floor(U+.5),du=(U-i)*377.;for(int j=-1;j<2;j+=2){vec2 q=vec2(du-12.*float(j),h-168.);float f=.82+.18*sin(gt*(3.1+.4*float(j))+i*2.4)*sin(gt*1.7+i);q.x+=sin(gt*4.+h*.12+i)*max(q.y,0.)*.12;if(ph==0)col+=vec3(1.,.50,.16)*f*(.20*exp(-dot(q,q)/2600.)+.55*exp(-dot(q,q)/170.));vec2 e=q*vec2(1.,q.y>0.?.42:1.);if(ph==0)col+=vec3(1.,.86,.52)*exp(-dot(e,e)/7.)*1.3;}}\n" // 燭台の火
"  else{vec2 X=C.xz+d*zf;float R=length(X),w=fwidth(zf)*.35+zf*.0016+.35,hh=(r-D.z*C.y/t)*t/D.z,far=exp(-zf*.0014);vec3 lt=ph==0?vec3(1.,.42,.24):ph==1?vec3(.46,.62,1.):vec3(1.,.16,.16),gd=vec3(.80,.54,.24);\n"
"   if(ph==1){float rw=floor(X.y/44.);vec2 g=vec2((X.x+mod(rw,2.)*41.)/82.,X.y/44.),id=floor(g),e2=(.5-abs(fract(g)-.5))*vec2(82.,44.);float z=hs(vec3(id,3.)).x,f=fb2(X*.05);col=vec3(.120,.136,.215)*(.62+.42*z+.55*(f-.5));col=mix(col,vec3(.022,.026,.052),max(ln_(e2.x,w*1.3),ln_(e2.y,w*1.3))*.85*far);col+=vec3(.13,.18,.32)*smoothstep(.50,.78,fb2(X*.011+2.))*.55;\n" // 城壁の上の石畳。月明かりが斑に落ちる
"    float e=max(ln_(abs(R-ROUND),w*2.6),max(ln_(abs(R-440.),w*1.4),max(ln_(abs(R-150.),w*1.8),ln_(abs(R-138.),w))));for(int i=0;i<2;i++){vec2 q=i==0?X:vec2(X.x+X.y,X.x-X.y)*.70711;e=max(e,ln_(abs(max(abs(q.x),abs(q.y))-97.),w*1.2));}vec2 m=X-vec2(20.,0.);e=max(e,ln_(abs(max(length(X)-58.,46.-length(m))),w*1.6));col=mix(col,vec3(.62,.70,.92),e*.50);}\n" // 三日月の紋
"   else if(ph==2){vec3 q=vor(X/62.),q2=vor(X/23.+7.);float f=fb2(X*.045),pu=.70+.30*sin(gt*.9+R*.016);col=vec3(.115,.050,.066)*(.55+.55*q.y+.7*(f-.5));float cr=smoothstep(.10,.015,q.x-.05*(f-.4)),c2=smoothstep(.07,.01,q2.x)*step(.55,q2.y);col=mix(col,vec3(.020,.004,.010),max(smoothstep(.16,.04,q.x),c2*.8));col+=vec3(1.,.13,.07)*cr*pu*.80*(.35+.65*smoothstep(80.,420.,R));col+=vec3(.34,.03,.03)*exp(-q.x*9.)*pu*.35;\n" // 割れた床。割れ目の奥で血が光る
"    float e=max(ln_(abs(R-150.),w*1.9),max(ln_(abs(R-138.),w),ln_(abs(R-62.),w*1.3)));for(int i=0;i<3;i++){float a=float(i)*2.0944;vec2 n=vec2(cos(a),sin(a));e=max(e,max(ln_(abs(dot(X,n)-69.),w*1.4),ln_(abs(dot(X,n)+69.),w*1.4))*step(R,138.));}col=mix(col,vec3(.95,.16,.12)*pu,e*.62);col=mix(col,vec3(1.,.42,.30),ln_(abs(R-ROUND),w*2.8)*.8);\n"
"    if(R>ROUND+4.){float z=sin(X.x*.045+gt*.8+f*5.)+sin(X.y*.052-gt*.7+f*4.);col=vec3(.30,.016,.028)*(.75+.18*z)+vec3(.55,.10,.08)*smoothstep(1.45,1.95,z);}}\n" // 外は血の海
"   else{vec2 g=vec2(X.x+X.y,X.x-X.y)*.70711/54.,id=floor(g),e2=(.5-abs(fract(g)-.5))*54.;float ck=mod(id.x+id.y,2.),vn=sin(X.x*.043+sin(X.y*.031)*2.3)+sin(X.y*.061+sin(X.x*.047)*1.9);col=mix(ph==1?vec3(.050,.050,.085):vec3(.066,.044,.060),ph==1?vec3(.115,.120,.200):ph==0?vec3(.180,.125,.120):vec3(.185,.080,.100),ck);col*=1.+.10*vn;col+=.05*smoothstep(1.55,1.95,vn);col=mix(col,gd*.45,max(ln_(e2.x,w),ln_(e2.y,w))*.34*far);\n"
"   float cp=smoothstep(382.-w,382.+w,R)*(1.-smoothstep(440.-w,440.+w,R)),md=1.-smoothstep(150.-w,150.+w,R);col=mix(col,vec3(.300,.022,.050)*(.88+.10*sin(R*1.3)+.06*vn),max(cp,md)*.90);\n" // 緋の敷物
"   float e=max(max(ln_(abs(R-ROUND),w*2.6),max(ln_(abs(R-440.),w*1.8),ln_(abs(R-382.),w*1.8))),max(ln_(abs(R-150.),w*1.8),ln_(abs(R-141.),w)));for(int i=0;i<4;i++){float a_=float(i)*1.5708;vec2 q=X-52.*vec2(cos(a_),sin(a_));e=max(e,ln_(abs(length(q)-46.),w*1.3)*step(length(q-X),1e4)*md);}e=max(e,ln_(abs(abs(X.x)+abs(X.y)-122.),w*1.3)*md);float an=atan(X.x,X.y);e=max(e,ln_(abs(R-411.-13.*sin(an*36.)),w*1.2)*cp*.8);col=mix(col,gd,e*.62);}float an=atan(X.x,X.y);\n"
"   float U=an/PI2*12.+6.5,kb=mod(floor(U),2.),xs=(fract(U)-.5)*.5236*R,l=(R-196.)/210.;float wd=max(abs(xs)-44.*(l<.35?sqrt(max(l/.35,0.)):1.),0.),pt=(1.-smoothstep(0.,9.,wd))*smoothstep(0.,.04,l)*(1.-smoothstep(.90,1.,l))*(1.-kb);pt*=smoothstep(1.,4.,abs(xs))*smoothstep(.6,2.6,abs(abs(xs)-22.))*smoothstep(.012,.035,abs(mod(l,.25)-.125));\n" // 窓の光が床に落ちる
"   if(ph==0)col+=lt*pt*.15;col=mix(col,cas(u,hh,2.6),clamp((ph==1?80.:72.)/256.-hh*.0006,0.,1.));vec4 rf=texture(refl,v);col=mix(col,rf.rgb/max(rf.a,.01),rf.a*.30);for(int i=0;i<2;i++){float z=length(X-A[i].xy)/A[i].z;col*=1.-A[i].w*(1.-smoothstep(.15,1.,z));}if(R>ROUND&&ph<2)col*=.66;}\n"
"  vec2 e=v-.5;col*=1.08-.60*dot(e,e);o=vec4(col,1.);return;}\n"
" if(sky==3){if(zf>=t)col=cas(u,C.y-r*t/D.z,0.);\n" // 白い聖堂
"  else{vec2 X=C.xz+d*zf;float R=length(X),w=fwidth(zf)*.35+zf*.0016+.35,hh=(r-D.z*C.y/t)*t/D.z,far=exp(-zf*.0013);vec3 st=ph==0?vec3(.830,.810,.815):ph==1?vec3(.610,.670,.800):vec3(.735,.700,.840),gd=ph==1?vec3(.80,.72,.52):vec3(.80,.58,.24),lt=ph==0?vec3(1.,.84,.56):ph==1?vec3(.56,.76,1.):vec3(.96,.76,.92);\n"
"   if(ph==1){float rn=floor(R/46.),n=max(floor(rn*6.2831853*46./84.),1.)*1.,a0=atan(X.x,X.y)/PI2+.5+mod(rn,2.)*.5/n,ti=floor(a0*n),ea=(.5-abs(fract(a0*n)-.5))*PI2*R/n,er=(.5-abs(fract(R/46.)-.5))*46.,z=hs(vec3(rn,mod(ti,n),2.)).x,f=fb2(X*.03);col=st*(.92+.18*z-.13*smoothstep(.016,.0,abs(f-.5))*smoothstep(.35,.6,vn(X*.013+4.)));col=mix(col,st*.60,max(ln_(ea,w),ln_(er,w))*.6*far);\n" // 円く並ぶ敷石
"    float ch=smoothstep(384.-w,384.+w,R)*(1.-smoothstep(436.-w,436.+w,R)),wv=sin(X.x*.09+gt*.9+f*6.)+sin(X.y*.10-gt*.8+f*5.)+sin((X.x+X.y)*.05+gt*.5);col=mix(col,mix(vec3(.24,.46,.80),vec3(.40,.66,.94),.5+.2*wv)+smoothstep(1.7,2.6,wv)*.35,ch);float an=atan(X.x,X.y),e=max(max(ln_(abs(R-ROUND),w*2.6),max(ln_(abs(R-436.),w*2.2),ln_(abs(R-384.),w*2.2))),max(ln_(abs(R-150.),w*1.9),ln_(abs(R-52.),w*1.4)));e=max(e,ln_(abs(R-(100.+46.*abs(cos(an*4.)))),w*1.5));e=max(e,ln_(abs(R-(66.+30.*abs(sin(an*4.)))),w*1.3));col=mix(col,gd,e*.75);}\n" // 水路と、花の象嵌
"   else if(ph==2){vec3 q=vor(X/74.);float f=fb2(X*.03),br=ROUND+3.;col=st*(.86+.20*q.y-.12*smoothstep(.016,.0,abs(f-.5))*smoothstep(.35,.6,vn(X*.013+4.)));col=mix(col,vec3(.46,.36,.60),smoothstep(.075,.02,q.x)*.80*far);col+=vec3(1.,.72,.50)*exp(-q.x*22.)*.30*(.7+.3*sin(gt+R*.02))*smoothstep(120.,440.,R);\n" // 割れた大理石
"    float an=atan(X.x,X.y),z=mod(an+.2618,.5236)-.2618;vec2 p=vec2(R*cos(z),R*sin(z));float e=max(ln_(abs(R-150.),w*1.9),max(ln_(abs(R-138.),w),max(ln_(abs(R-54.),w*1.5),ln_(abs(length(p-vec2(96.,0.))-24.),w*1.3))));e=max(e,ln_(abs(p.y),w*1.1)*step(150.,R)*step(R,300.+60.*cos(an*6.)));e=max(e,ln_(abs(sin(an*6.))*R/6.,w)*step(R,54.));col=mix(col,gd,e*.72);col=mix(col,vec3(1.,.95,.86),ln_(abs(R-ROUND),w*3.)*.95);\n"
"    if(R>br){float c1=fb2(X*.012+vec2(gt*.05,0.)),c2=fb2(X*.030-vec2(0.,gt*.07)+c1);col=mix(vec3(.60,.46,.76),vec3(1.,.93,.92),smoothstep(.28,.70,c1*.6+c2*.4));col=mix(col,vec3(1.,.82,.72),.18);col*=mix(.80,1.,smoothstep(0.,40.,R-br));}}\n" // 外は雲の海
"   else{vec2 g=X/66.,id=floor(g),e2=(.5-abs(fract(g)-.5))*66.;float ck=mod(id.x+id.y,2.),vn=sin(X.x*.031+sin(X.y*.027+id.x)*2.6)+sin(X.y*.043+sin(X.x*.037+id.y)*2.2);col=st*mix(.90,1.05,ck);col*=1.-.13*smoothstep(1.35,1.95,vn)*far;col=mix(col,st*.62,max(ln_(e2.x,w),ln_(e2.y,w))*.45*far);\n" // 大理石
"   float md=1.-smoothstep(150.-w,150.+w,R),cp=smoothstep(384.-w,384.+w,R)*(1.-smoothstep(442.-w,442.+w,R)),an=atan(X.x,X.y);col=mix(col,st*vec3(.74,.74,.92),cp*.75);col=mix(col,st*1.12,md*.85);\n"
"   float e=max(max(ln_(abs(R-ROUND),w*2.6),max(ln_(abs(R-442.),w*1.6),ln_(abs(R-384.),w*1.6))),max(ln_(abs(R-150.),w*1.9),ln_(abs(R-140.),w*.9)));float z=mod(an+.19635,.3927)-.19635;vec2 q=vec2(R*cos(z),R*sin(z));e=max(e,ln_(abs(length(q-vec2(413.,0.))-22.),w*1.2)*cp);e=max(e,ln_(abs(length(q-vec2(112.,0.))-21.),w*1.2)*md);\n"
"   for(int i=0;i<2;i++){vec2 l=max(abs(i==0?X:vec2(X.x+X.y,X.x-X.y)*.70711)/(i==0?300.:200.),1e-3);vec2 s_=sqrt(l);e=max(e,ln_(abs(1.-s_.x-s_.y)/length(.5/s_/(i==0?300.:200.)),w*1.1)*step(max(l.x,l.y),1.)*step(150.,R));}e=max(e,max(ln_(abs(R-86.),w*1.3),ln_(abs(R-30.),w*1.3)));e=max(e,ln_(abs(sin(an*8.))*R/8.,w*1.1)*step(30.,R)*step(R,86.));col=mix(col,gd,e*.72);}float an=atan(X.x,X.y);\n" // 金の象嵌
"   float U=an/PI2*12.+6.5,kb=mod(floor(U),2.),xs=(fract(U)-.5)*.5236*R,l=(R-190.)/215.,hw=kb<.5?56.:34.,wd=max(abs(xs)-hw*(l<.35?sqrt(max(l/.35,0.)):1.),0.),pt=(1.-smoothstep(0.,12.,wd))*smoothstep(0.,.05,l)*(1.-smoothstep(.88,1.,l));pt*=smoothstep(1.,5.,abs(xs))*smoothstep(.012,.04,abs(mod(l,.25)-.125));vec3 pc=mix(lt,vec3(1.)-lt.zxy*.4,.35*step(.5,fract(floor(l*8.)*.5+floor(xs/14.)*.5)));\n"
"   if(ph==0)col+=pc*pt*.17;col=mix(col,cas(u,hh,2.8),clamp((ph==2&&R>ROUND?.10:ph==1&&R>384.&&R<436.?.55:.34)-hh*.0007,0.,1.));vec4 rf=texture(refl,v);col=mix(col,rf.rgb/max(rf.a,.01),rf.a*.36);for(int i=0;i<2;i++){float y=length(X-A[i].xy)/A[i].z;col*=1.-A[i].w*.80*(1.-smoothstep(.15,1.,y));}if(R>ROUND&&ph<2)col*=.84;}\n"
"  vec2 e=v-.5;col*=1.04-.55*dot(e,e);o=vec4(col,1.);return;}\n"
" if(zf>=t){float h=C.y-r*t/D.z;col=shelf(u,h,.9);col*=mix(.55,1.,smoothstep(0.,60.,h));col=mix(col,top[ph],.10);}\n"
" else{vec2 X=C.xz+d*zf;float R=length(X),w=fwidth(zf)*.35+zf*.0016+.35,hh=(r-D.z*C.y/t)*t/D.z;vec2 rp=vec2(0.);if(ph==2){hh+=sin(zf*.11-gt*1.6+X.x*.02)*5.;rp=vec2(sin(zf*.23+gt)*.0025,sin(zf*.19-gt*1.3)*.003);u+=rp.x*.4;}\n"
"  col=base[ph];float f=clamp((ph==2?150.-hh*.25:112.-hh*.35)/256.,0.,1.);col=mix(col,shelf(u,hh,2.6),f);\n"
"  if(ph<2){vec2 g=abs(X-round(X/52.)*52.),id=round(X/52.);float chk=mod(id.x+id.y,2.);float far=exp(-zf*.0016);col*=1.-.10*chk*far;col=mix(col,ln[ph],max(ln_(g.x,w),ln_(g.y,w))*.30*far);\n"
"   float e=max(max(ln_(abs(R-ROUND),w*2.6),ln_(abs(R-ROUND+14.),w)),max(ln_(abs(R-128.),w*1.5),max(ln_(abs(R-300.),w*1.5),ln_(abs(R-136.),w))));col=mix(col,ring[ph],e*.5);}\n"
"  else{float g=sin(X.x*.05+gt)+sin(X.y*.071-gt*1.3)+sin((X.x+X.y)*.033+gt*.7);col=mix(col,vec3(.85,.94,1.),smoothstep(1.7,2.7,g)*.4);col=mix(col,ring[2],ln_(abs(R-ROUND),w*2.)*.45);}\n"
"  vec4 rf=texture(refl,v+rp);col=mix(col,rf.rgb/max(rf.a,.01),rf.a*(ph==2?.50:.30));\n"
"  for(int i=0;i<2;i++){float e=length(X-A[i].xy)/A[i].z;col*=1.-A[i].w*(1.-smoothstep(.15,1.,e));}\n"
"  if(R>ROUND)col*=.72;}\n"
" vec2 e=v-.5;col*=1.06-.62*dot(e,e);o=vec4(col,1.);}";
/* 床の模様の元。起動した時に1度だけ描く。0: 64升で一周する雲 1: 16升で一周する割れ目 */
static const char*ZFS="#version 330 core\nin vec2 v;out vec4 o;uniform int k;\n"
"vec4 hs(vec3 p){vec4 q=fract(p.xyzx*vec4(.1031,.1030,.0973,.1099));q+=dot(q,q.wzxy+33.33);return fract((q.xxyz+q.yzzw)*q.zywx);}\n"
"void main(){if(k==0){vec2 p=v*64.,i=floor(p),f=p-i;f=f*f*(3.-2.*f);\n#define Q(a,b) hs(vec3(mod(i+vec2(a,b),64.),1.)).x\n"
"o=vec4(mix(mix(Q(0,0),Q(1,0),f.x),mix(Q(0,1),Q(1,1),f.x),f.y));return;}vec2 p=v*16.,i=floor(p),f=p-i;float a=9.,b=9.,z=0.;for(int y=-1;y<2;y++)for(int x=-1;x<2;x++){vec2 g=vec2(x,y);vec4 q=hs(vec3(mod(i+g,16.),5.));vec2 r=g+.15+.7*q.xy-f;float d=dot(r,r);if(d<a){b=a;a=d;z=q.z;}else if(d<b)b=d;}o=vec4(sqrt(b)-sqrt(a),z,sqrt(a),1.);}";
/* 星雲と天の川。段階が変わる時に1度だけ描いておく: 薄明の天の川、極光、渦を巻く銀河 */
static const char*NFS="#version 330 core\nin vec2 v;out vec4 o;uniform int ph;\n"
"float h1(vec3 p){p=fract(p*.1031);p+=dot(p,p.zyx+31.32);return fract((p.x+p.y)*p.z);}\n"
"float ns(vec3 p){vec3 i=floor(p),f=p-i;f=f*f*(3.-2.*f);vec2 e=vec2(0.,1.);return mix(mix(mix(h1(i),h1(i+e.yxx),f.x),mix(h1(i+e.xyx),h1(i+e.yyx),f.x),f.y),mix(mix(h1(i+e.xxy),h1(i+e.yxy),f.x),mix(h1(i+e.xyy),h1(i+e.yyy),f.x),f.y),f.z);}\n"
"float fb(vec3 p){float a=.5,s=0.;for(int i=0;i<6;i++){s+=a*ns(p);p=p.yzx*2.03+7.1;a*=.5;}return s;}\n"
"void main(){float a=(v.x-.5)*6.2831853,e=(v.y-.5)*3.14159265;vec3 n=vec3(sin(a)*cos(e),sin(e),cos(a)*cos(e)),w=n*2.6+vec3(fb(n*3.+4.),fb(n*3.+9.),fb(n*3.+17.))*1.5;float f=fb(w),g=fb(w*2.1+5.);\n"
" vec3 ax=normalize(ph==0?vec3(.45,.80,.40):ph==1?vec3(-.50,.70,.50):vec3(.30,.88,-.36));float b=dot(n,ax),bd=exp(-b*b*(ph==2?9.:14.)),dk=smoothstep(.46,.66,g)*exp(-b*b*50.);vec3 c;\n"
" if(ph==0){c=mix(vec3(.085,.060,.190),vec3(.025,.035,.120),smoothstep(-.3,.7,n.y));c+=bd*(vec3(.42,.27,.62)*smoothstep(.30,.72,f)+vec3(.50,.36,.50)*pow(g,3.)*1.3);c+=vec3(.20,.08,.26)*smoothstep(.50,.78,f);}\n"
" else if(ph==1){c=mix(vec3(.015,.055,.110),vec3(.012,.022,.080),smoothstep(-.2,.6,n.y));c+=bd*vec3(.16,.26,.52)*smoothstep(.34,.72,f);float q=.24+.13*sin(a*2.+1.)+.07*sin(a*5.)+.10*(f-.5),y=n.y-q,r=.55+.45*ns(vec3(cos(a)*26.,sin(a)*26.,2.));c+=(y>0.?exp(-y*5.5):exp(y*42.))*r*mix(vec3(.10,.62,.52),vec3(.42,.22,.72),clamp(y*2.6,0.,1.))*.80;}\n"
" else{c=vec3(.040,.018,.095);vec3 k=normalize(vec3(.75,.30,.58)),x=normalize(cross(k,vec3(0.,1.,0.))),y=cross(k,x);c+=bd*(vec3(.55,.20,.60)*smoothstep(.28,.70,f)+vec3(.18,.42,.78)*smoothstep(.42,.74,g));for(int i=0;i<2;i++){vec3 z=i==0?k:-k;float d=dot(n,z);if(d>0.){vec2 q=vec2(dot(n,x),dot(n,y)*1.7);float r=length(q),t=atan(q.y,q.x);c+=exp(-r*4.2)*(.35+.65*pow(.5+.5*cos(2.*t-9.*log(r+.03)),1.6))*mix(vec3(1.,.82,.62),vec3(.62,.36,.95),clamp(r*2.6,0.,1.))*(.6+.8*f)+exp(-r*17.)*vec3(.9,.75,.6);}}}\n"
" c*=1.-.72*dk;vec3 A=abs(n);vec2 p;float F;if(A.x>A.y&&A.x>A.z){p=n.zy/A.x;F=n.x>0.?1.:2.;}else if(A.z>A.y){p=n.xy/A.z;F=n.z>0.?3.:4.;}else{p=n.xz/A.y;F=n.y>0.?5.:6.;}\n"
" for(int i=0;i<2;i++){float N=i==0?24.:52.;vec2 q=p*N,k=floor(q);vec3 z=vec3(k,F*37.+N);float t=h1(z);if(t<.45){vec2 r=(q-k-.5-(vec2(h1(z+11.),h1(z+23.))-.5)*.7)/N;float b=h1(z+41.);c+=exp(-dot(r,r)/3.4e-6)*(i==0?.95:.55)*(.35+.65*b)*mix(vec3(.78,.88,1.),vec3(1.,.90,.86),h1(z+57.));}}\n"
" o=vec4(c+(h1(vec3(gl_FragCoord.xy,1.))-.5)/200.,1.);}";
/* ---- グロックの舞台: 吸血鬼の城の大広間。壁は段階が変わる時に1度だけ描いておく (12の柱間: 尖った窓と、紋章の垂れ幕が交互に並ぶ) ---- */
static const char*CFS="#version 330 core\nin vec2 v;out vec4 o;uniform int ph;\n"
"float h1(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}\n"
"float ns(vec2 p){vec2 i=floor(p),f=p-i;f=f*f*(3.-2.*f);vec2 e=vec2(0.,1.);return mix(mix(h1(i),h1(i+e.yx),f.x),mix(h1(i+e.xy),h1(i+e.yy),f.x),f.y);}\n"
"float fb(vec2 p){float a=.5,s=0.;for(int i=0;i<5;i++){s+=a*ns(p);p=mat2(1.6,1.2,-1.2,1.6)*p+7.;a*=.5;}return s;}\n"
"float arch(vec2 p,float w,float s){return p.y<s?abs(p.x)-w:length(vec2(abs(p.x)+w,p.y-s))-2.*w;}\n" // 尖ったアーチ。内側が負
"float on(float d){return 1.-smoothstep(-.8,.8,d);}\n"
"vec3 sky(float X,float h){vec3 a=ph==0?vec3(.80,.27,.16):ph==1?vec3(.20,.27,.56):vec3(.78,.09,.10),b=ph==0?vec3(.16,.06,.17):ph==1?vec3(.035,.045,.15):vec3(.17,.012,.05);vec3 c=mix(a,b,smoothstep(80.,430.,h));float f=fb(vec2(X*.011,h*.026)+float(ph)*9.);c=mix(c,c*.35,smoothstep(.42,.72,f)*.85);\n"
" vec2 q=vec2(X,h-(ph==2?285.:300.));float R=ph==0?30.:ph==1?42.:60.,l=length(q);vec3 m=ph==0?vec3(1.,.80,.62):ph==1?vec3(.93,.96,1.):vec3(1.,.36,.26);c+=m*exp(-max(l-R,0.)/(ph==2?46.:30.))*.55;c=mix(c,m*(.72+.40*fb(q*.06+3.)),on(l-R)*.96);\n"
" float t=h-(112.+26.*fb(vec2(X*.02,3.)));for(int i=0;i<3;i++){float x=X-(float(i)-1.)*46.-9.*h1(vec2(floor(X/400.),i)),w=7.+4.*float(i==1),H=165.+float(i==1)*46.;t=min(t,max(abs(x)-(h>H?max(w*1.5*(1.-(h-H)/46.),0.):w),h-H-46.));}return mix(c,vec3(.018,.010,.028),on(t));}\n" // 遠くの塔の影
"float bat(vec2 p){float t=abs(p.x)/44.;if(t>1.)return 9.;float a=9.+13.*sin(t*2.5)*(1.-.35*t),b=-7.+10.*abs(sin(t*9.42))*step(.12,t)+t*9.;float d=max(p.y-a,b-p.y);return min(d,min(length(p*vec2(1.3,.75)+vec2(0.,1.))-9.,max(abs(abs(p.x)-4.)-2.6+(p.y-9.)*.25,max(p.y-19.,-p.y))));}\n"
"float cy(vec2 p,vec2 s,float o){float P=4524.;return mix(fb(p*s+o),fb((p-vec2(P,0.))*s+o),smoothstep(P*.5-400.,P*.5,p.x));}\n" // 一周して、つなぎ目なくつながる雲
/* 第二段階: 月夜の城壁の上。第三段階: 血の海に沈んだ廃墟と、巨大な紅い月 */
"vec3 out_(float X,float h){float P=mod(X+1131.,2262.)-1131.;vec3 c;if(ph==1){c=mix(vec3(.24,.30,.56),vec3(.022,.030,.095),smoothstep(60.,470.,h));vec2 g=vec2(X,h)/19.,i=floor(g);float z=h1(i);c+=vec3(.8,.88,1.)*step(.93,z)*exp(-dot(fract(g)-.5,fract(g)-.5)*(90.+300.*h1(i+7.)))*step(h,540.);vec2 q=vec2(P,h-318.);float l=length(q);c+=vec3(.55,.68,1.)*exp(-max(l-74.,0.)/60.)*.55;c=mix(c,vec3(.90,.94,1.)*(.74+.36*fb(q*.035+3.)),on(l-74.));float f=smoothstep(.44,.72,cy(vec2(X,h),vec2(.005,.020),3.))*(1.-smoothstep(400.,500.,h));c=mix(c,vec3(.13,.16,.30)+vec3(.20,.24,.34)*exp(-max(l-60.,0.)/150.),f*.80);\n"
"  float t=h-(120.+170.*cy(vec2(X,0.),vec2(.0052,1.),11.));c=mix(c,vec3(.070,.090,.190),on(t));for(int j=0;j<2;j++){float w=j==0?377.:565.5,m=floor(X/w+.5),x=X-m*w,y=h1(vec2(mod(m,j==0?12.:8.),float(j)+3.)),H=150.+150.*y,b=11.+12.*y;x-=(y-.5)*w*.5;float d=max(abs(x)-(h>H?b*1.5*max(1.-(h-H)/(60.+40.*y),0.):b),h-H-100.);d=min(d,max(abs(x)-b*3.2,h-H*.72-7.*step(.5,fract(x/14.))));c=mix(c,vec3(.030,.036,.085),on(d));vec2 e=abs(vec2(mod(x+b*.5,b)-b*.5,mod(h,34.)-17.));c+=vec3(1.,.58,.22)*on(max(e.x-1.8,e.y-4.))*on(d+4.)*step(h,H)*step(.45,h1(vec2(floor(x/b+.5)+m*7.,floor(h/34.))));}return c;}\n" // 山並みと、灯のともる城
"  c=mix(vec3(.80,.12,.09),vec3(.10,.008,.040),smoothstep(50.,500.,h));vec2 q=vec2(P,h-236.);float l=length(q);c+=vec3(1.,.22,.12)*exp(-max(l-150.,0.)/70.)*.6;c=mix(c,vec3(1.,.44,.27)*(.72+.62*fb(q*.020+3.)),on(l-150.));float f=smoothstep(.45,.70,cy(vec2(X,h),vec2(.0042,.026),3.))*(1.-smoothstep(420.,520.,h));c=mix(c,vec3(.13,.012,.035),f*mix(.78,.42,on(l-150.)));\n"
"  float t=h-(66.+150.*max(cy(vec2(X,0.),vec2(.012,1.),11.)-.36,0.));return mix(c,vec3(.10,.010,.028),on(t)*.85);}\n"
"vec3 open_(float U,float k,float x,float h,float X){vec3 c=out_(X,h);float n=fb(vec2(X,h)*.05),D=188.5-abs(x);if(ph==1){vec3 st=vec3(.150,.165,.255),gd=vec3(.42,.46,.62);float r=floor(h/22.),bx=(X+mod(r,2.)*23.5)/47.12,j=min(23.5-abs(fract(bx)-.5)*47.,11.-abs(mod(h,22.)-11.));vec3 w=st*(.66+.42*h1(vec2(floor(bx),r))+.45*(n-.5))*mix(.42,1.,smoothstep(.5,2.2,j));\n"
"  float mx=abs(mod(X+47.1,94.25)-47.1),mer=max(mx-29.,h-128.),d=min(h-78.,mer);w=mix(w,vec3(.32,.38,.58)*(.8+.4*n),max(on(abs(h-125.)-3.)*on(mx-31.),on(abs(h-76.)-2.6)*(1.-on(mx-29.))));w=mix(w,out_(X,h)*.8,max(on(max(mx-1.7,abs(h-98.)-15.)),on(max(mx-7.,abs(h-98.)-1.7))));c=mix(c,w,on(d));\n" // 胸壁と、十字の狭間
"  if(abs(mod(k,3.)-1.)<.5){float b=abs(x),H=348.,W_=h>H-26.?92.:78.,e=sqrt(max(1.-pow(x/W_,2.),0.)),cr=h>H?92.*max(1.-(h-H)/178.,0.):W_;float r2=floor(h/22.),a=asin(clamp(x/W_,-1.,1.))*62.,b2=(a+mod(r2,2.)*18.)/36.,j2=min(18.-abs(fract(b2)-.5)*36.,11.-abs(mod(h,22.)-11.));vec3 v=st*(.50+.80*e)*(.72+.36*h1(vec2(floor(b2),r2+k)))*mix(.45,1.,smoothstep(.5,2.,j2));if(h>H)v=vec3(.105,.075,.150)*(.45+1.1*sqrt(max(1.-pow(x/max(cr,1.),2.),0.)))*(.86+.14*sin((h-H)*.7));v=mix(v,gd*(.4+.6*e),on(abs(h-H)-3.)+on(abs(h-H+26.)-2.));\n"
"   float wd=max(arch(vec2(x,h),15.,222.),178.-h);v=mix(v,st*1.5,on(wd-6.));v=mix(v,vec3(1.,.62,.24)*(1.1-.004*abs(h-205.)),on(wd));v=mix(v,vec3(.05,.03,.05),on(wd)*max(on(b-1.4),on(abs(h-206.)-1.4)));v+=vec3(.9,.45,.14)*exp(-max(wd,0.)/22.)*.22;c=mix(c,v,on(b-cr));}\n" // 円い塔
"  return c;}\n"
" vec3 st=vec3(.120,.040,.062);float w=st.x;if(mod(k,2.)<.5){float d=max(arch(vec2(x,h),88.,250.),30.-h),H=300.+190.*(fb(vec2(X*.011,k))-.42)+26.*(fb(vec2(X*.06,k))-.5);float fr=max(abs(d-14.)-14.,h-H);fr=min(fr,max(max(abs(x)-4.,h-min(H,320.)),d));fr=min(fr,max(max(abs(length(vec2(x,h-296.))-34.)-4.,h-H),d));fr=min(fr,max(abs(x)-122.,h-(76.+50.*(fb(vec2(X*.03,k+4.))-.4))));c=mix(c,st*(.45+1.1*n)+vec3(.26,.03,.03)*exp(-abs(fr+2.)/3.),on(fr));}\n" // 折れた大窓
" else for(int i=0;i<3;i++){vec2 p=vec2(x-(float(i)-1.)*104.+30.*(h1(vec2(k,i))-.5),h-26.);float a=.55*(h1(vec2(k,float(i)+9.))-.5),z=.8+.7*h1(vec2(k,float(i)+5.));p=mat2(cos(a),sin(a),-sin(a),cos(a))*p/z;float d=min(max(abs(p.x)-6.5,abs(p.y-50.)-72.),max(abs(p.y-84.)-6.5,abs(p.x)-31.))*z;c=mix(c,st*(.35+.9*n)+vec3(.30,.04,.04)*exp(-abs(d+1.5)/2.5),on(d));}\n" // 傾いた墓標
" for(int i=0;i<3;i++){float f=float(i),y=52.+34.*f+30.*sin(X*6.2831853/4524.*(9.+4.*f)+f*2.)+13.*sin(X*6.2831853/4524.*(31.+6.*f)),d=abs(h-y)-(5.-f),q=X*.0555+f*.4,t=(abs(fract(q)-.5)-.36)*18.;d=min(d,max(abs(fract(q)-.5)*18.-max(4.-abs(h-y)*.27,0.),abs(h-y)-16.));c=mix(c,vec3(.050,.010,.026)+vec3(.20,.02,.03)*on(abs(h-y-3.)-1.),on(d));}\n" // 茨
" c=mix(c,vec3(.44,.030,.042),smoothstep(66.,0.,h)*.85);return c;}\n"
"void main(){float U=v.x*12.+.5,k=mod(floor(U),12.),x=(fract(U)-.5)*377.,h=v.y*560.,X=(U-6.5)*377.;if(ph>0){vec3 c=open_(U,k,x,h,X);o=vec4(c+(h1(gl_FragCoord.xy)-.5)/220.,1.);return;}vec3 st=ph==0?vec3(.260,.205,.215):ph==1?vec3(.145,.155,.235):vec3(.225,.125,.155),gd=vec3(.72,.50,.22);\n"
" float r=floor(h/26.),bx=(X+mod(r,2.)*29.)/58.,j=min(abs(fract(bx)-.5)*-58.+29.,13.-abs(mod(h,26.)-13.));float n=fb(vec2(X,h)*.05);vec3 c=st*(.62+.42*h1(vec2(floor(bx),r))+.45*(n-.5));c*=mix(.42,1.,smoothstep(.6,2.4,j));c*=1.+.20*smoothstep(4.,1.8,mod(h,26.)-20.);\n"
" if(mod(k,2.)<.5){float d=arch(vec2(x,h),72.,262.);d=max(d,92.-h);vec3 s=sky(X,h);c+=s*exp(-max(d,0.)/34.)*.35;float bev=smoothstep(0.,15.,d);c=mix(c,st*(1.75-1.1*bev)*(.85+.3*n),on(d-15.));\n"
"  float g=max(on(abs(x)-2.6),on(abs(abs(x)-36.)-1.7))*step(h,300.);g=max(g,on(abs(mod(h-92.,56.)-28.)-1.4)*step(h,300.));float q=length(vec2(x,h-326.));g=max(g,on(abs(q-24.)-2.4));for(int i=0;i<4;i++){float z=float(i)*1.5708+.785;g=max(g,on(abs(length(vec2(x,h-326.)-13.*vec2(cos(z),sin(z)))-9.)-1.2));}g=max(g,on(abs(arch(vec2(abs(x)-36.,h),34.,236.))-1.6)*step(236.,h)*step(h,302.));\n"
"  vec3 gl=s*(1.+.10*sin(X*.35)*sin(h*.35));gl=mix(gl,vec3(.62,.05,.10)*(.4+1.4*s),.62*step(300.,h)*on(q-24.));gl=mix(gl,vec3(.40,.10,.42)*(.4+1.3*s),.45*step(292.,h)*(1.-on(q-24.)));c=mix(c,mix(gl,vec3(.030,.020,.035),g),on(d));\n"
"  float cx=abs(x)-(82.+26.*(1.-exp(-pow((h-190.)/90.,2.))));float w=30.+8.*sin(h*.02);if(cx>0.&&cx<w&&h<392.&&h>34.){float f=.5+.5*sin(cx*.62+sin(h*.012)*1.6);c=vec3(.34,.022,.055)*(.30+1.05*f*f)*(ph==1?.80:1.);c=mix(c,gd,on(abs(h-188.)-4.)*.85);c=mix(c,gd,on(cx-2.)*.7);}\n"
"  c=mix(c,gd*(.75+.35*sin(x*.4)),on(abs(h-396.)-3.5)*step(abs(x),150.));}\n"
" else{float b=max(abs(x)-58.,max(h-384.,150.-h-(26.-abs(abs(x)-29.)*.9)));float f=.80+.20*sin(x*.11+h*.012);if(b<0.){c=vec3(.33,.020,.050)*f*(.75+.35*smoothstep(150.,380.,h));c=mix(c,gd*f,on(abs(b+8.)-1.8));vec2 p=vec2(x,h-286.);c=mix(c,gd*(.72+.40*f),on(bat(p)));c=mix(c,gd*f,on(abs(length(p)-49.)-1.3));p.y+=88.;c=mix(c,gd*f,on(min(max(abs(p.x)-2.6,abs(p.y)-23.),max(abs(p.y-7.)-2.6,abs(p.x)-13.))));}else c*=1.-.55*exp(-b/9.);\n"
"  c=mix(c,gd*.9,on(max(abs(h-389.)-4.,abs(x)-68.)));}\n"
" float R=arch(vec2(x,h),176.,392.);if(h>392.){c=mix(c,st*(1.45-.05*abs(R)),on(abs(R)-11.));c*=mix(1.,.40,on(-R+11.));}\n"
" float D=188.5-abs(x),W_=h<44.?40.:h<58.?35.:h>372.&&h<392.?35.+(h-372.)*.25:27.;if(D<W_&&h<404.){float z=D/W_,e=sqrt(max(1.-z*z,0.));c=st*(.30+1.25*e)*(.86+.28*n)*(1.-.16*smoothstep(.55,1.,abs(sin(asin(clamp(z,0.,1.))*7.)))*step(58.,h)*step(h,372.));c=mix(c,gd*(.35+.8*e),max(on(abs(h-66.)-2.4),max(on(abs(h-364.)-2.8),on(abs(h-392.)-2.4))));\n"
"  vec2 p=vec2(D,h-150.);c=mix(c,vec3(.055,.045,.055),max(on(max(abs(p.y)-2.6,p.x-15.)),on(max(p.x-2.4,abs(p.y+9.)-12.))));c=mix(c,vec3(.86,.80,.68),on(max(abs(p.x-12.)-2.6,abs(p.y-8.)-6.)));}\n" // 柱と、燭台の腕と蝋燭
" else c*=1.-.45*exp(-(D-W_)/20.);\n"
" if(h<50.&&D>40.){c=mix(vec3(.085,.040,.048),vec3(.135,.062,.066),smoothstep(3.,6.,min(abs(mod(x+30.,60.)-30.),abs(h-24.)*-1.+20.)));c=mix(c,gd*.75,on(abs(h-49.)-1.6));}\n"
" vec2 L=vec2(D,h-170.);c+=c*vec3(3.4,1.75,.72)*exp(-dot(L,L)/7200.)*(ph==1?1.15:.95);c*=mix(1.12,.20,smoothstep(230.,540.,h));o=vec4(c+(h1(gl_FragCoord.xy)-.5)/220.,1.);}";
/* ---- GPT の舞台: 白い聖堂。壁は城と同じく、段階が変わる時に1度だけ描いておく (大窓の柱間と、三連の細窓と薔薇窓の柱間が交互に並ぶ) ---- */
static const char*WFS="#version 330 core\nin vec2 v;out vec4 o;uniform int ph;\n"
"float h1(vec2 p){vec3 q=fract(vec3(p.xyx)*.1031);q+=dot(q,q.yzx+33.33);return fract((q.x+q.y)*q.z);}\n"
"float ns(vec2 p){vec2 i=floor(p),f=p-i;f=f*f*(3.-2.*f);vec2 e=vec2(0.,1.);return mix(mix(h1(i),h1(i+e.yx),f.x),mix(h1(i+e.xy),h1(i+e.yy),f.x),f.y);}\n"
"float fb(vec2 p){float a=.5,s=0.;for(int i=0;i<5;i++){s+=a*ns(p);p=mat2(1.6,1.2,-1.2,1.6)*p+7.;a*=.5;}return s;}\n"
"float arch(vec2 p,float w,float s){return p.y<s?abs(p.x)-w:length(vec2(abs(p.x)+w,p.y-s))-2.*w;}\n"
"float on(float d){return 1.-smoothstep(-.8,.8,d);}\n"
/* 淡い色硝子。菱形の小片ごとに色が変わる */
"vec3 glass(vec2 p,float h){vec2 g=vec2(p.x+p.y*.6,p.x-p.y*.6)/17.,i=floor(g),f=abs(fract(g)-.5);float z=h1(i+3.);vec3 a=ph==0?vec3(1.,.88,.66):ph==1?vec3(.66,.82,1.):vec3(.86,.74,1.),b=ph==0?vec3(.98,.94,.90):ph==1?vec3(.86,.93,1.):vec3(1.,.90,.72),c=ph==0?vec3(.72,.82,.98):ph==1?vec3(.50,.62,.96):vec3(.62,.60,1.);\n"
" vec3 k=z<.45?b:z<.80?a:c;k*=.90+.20*h1(i+9.);k*=mix(.86,1.12,smoothstep(80.,380.,h));return mix(k,k*.55,smoothstep(.44,.49,max(f.x,f.y)));}\n"
"float cy(vec2 p,vec2 s,float o){float P=4524.;return mix(fb(p*s+o),fb((p-vec2(P,0.))*s+o),smoothstep(P*.5-400.,P*.5,p.x));}\n" // 一周して、つなぎ目なくつながる雲
/* 第二段階: 雲の上の回廊。壁が開いて、アーチの向こうは青空と雲の海 */
"vec3 air(float X,float h){if(ph==1){vec3 c=mix(vec3(.62,.78,.97),vec3(.17,.33,.70),smoothstep(70.,520.,h));c=mix(c,vec3(.96,.98,1.),smoothstep(.47,.70,cy(vec2(X,h),vec2(.0062,.015),3.))*.85*(1.-smoothstep(420.,520.,h)));\n"
"  for(int i=0;i<2;i++){float w=i==0?452.4:646.3,j=floor(X/w+.5),x=X-j*w,z=h1(vec2(mod(j,i==0?10.:7.),float(i)+4.)),H=170.+z*150.,b=15.+z*12.;x-=(z-.5)*150.;float d=max(abs(x)-(h>H?b*1.35*max(1.-(h-H)/(70.+50.*z),0.):b),h-H-120.);d=min(d,max(abs(abs(x)-b*1.9)-(h>H-60.?6.*max(1.-(h-H+60.)/44.,0.):6.),h-H+16.));vec3 k=mix(vec3(.90,.94,1.),vec3(.56,.69,.92),smoothstep(-b,b,x));c=mix(c,mix(k,c,i==0?.45:.22),on(d));}\n" // 遠くの白い塔
"  float n=cy(vec2(X,h),vec2(.011,.020),9.),t=h-(70.+150.*(cy(vec2(X,0.),vec2(.0085,1.),21.)-.22));c=mix(c,mix(vec3(.66,.78,.96),vec3(1.),smoothstep(.30,.66,n+max(t+60.,-40.)*.003)),smoothstep(16.,-16.,t));return c;}\n"
/* 第三段階: 天上の廃墟。暁の空に、薔薇窓の形をした光の輪が昇る */
" vec3 c=mix(vec3(1.,.80,.70),vec3(.62,.46,.80),smoothstep(60.,270.,h));c=mix(c,vec3(.20,.16,.44),smoothstep(230.,520.,h));c=mix(c,vec3(1.,.90,.88),smoothstep(.50,.74,cy(vec2(X,h),vec2(.0048,.020),5.))*.55*(1.-smoothstep(330.,480.,h)));vec2 p=vec2(mod(X+1131.,2262.)-1131.,h-262.);float q=length(p),a=atan(p.y,p.x),g=max(on(abs(q-60.)-3.),max(on(abs(q-128.)-4.),on(abs(q-142.)-1.6)));float z=mod(a+.19635,.3927)-.19635;vec2 e=vec2(q*cos(z),q*sin(z));g=max(g,on(abs(length(e-vec2(106.,0.))-19.)-2.));g=max(g,on(abs(e.y)-1.6)*step(60.,q)*step(q,88.));g=max(g,on(abs(sin(a*4.))*q/4.-1.8)*step(q,60.));\n"
"  c+=vec3(1.,.80,.62)*(exp(-abs(q-128.)/34.)*.30+exp(-q/74.)*.75);c+=vec3(.16,.12,.15)*pow(max(sin(a*16.),0.),2.)*step(144.,q)*exp(-(q-144.)/90.);c=mix(c,vec3(1.,.97,.90),g*.95);\n"
"  float n=cy(vec2(X,h),vec2(.010,.022),9.),t=h-(60.+120.*(cy(vec2(X,0.),vec2(.008,1.),21.)-.2));return mix(c,mix(vec3(.70,.56,.82),vec3(1.,.93,.92),smoothstep(.30,.68,n)),smoothstep(18.,-18.,t));}\n"
"vec3 open_(float U,float k,float x,float h,float X){vec3 st=ph==1?vec3(.70,.76,.88):vec3(.80,.74,.86),gd=ph==1?vec3(.80,.72,.52):vec3(.88,.66,.40),c=air(X,h);float n=fb(vec2(X,h)*.03),D=188.5-abs(x);\n"
" if(ph==1){float d=arch(vec2(x,h),146.,176.),in_=on(d)*step(h,432.);vec3 w=st*(.94+.18*(n-.5));w=mix(w,st*(1.24-.02*max(d,0.)),on(d-16.));w=mix(w,gd,on(abs(d-17.)-1.6)*.9);vec2 p=vec2(D,h-372.);float q=length(p);w=mix(w,gd,on(abs(q-32.)-2.)*.9);w=mix(w,c,on(min(q-15.,min(length(abs(p)-vec2(13.,0.)),length(abs(p)-vec2(0.,13.)))-13.)));\n"
"  w=mix(w,st*1.22*(.86+.14*on(abs(h-444.)-4.)),on(abs(h-446.)-15.));w=mix(w,gd,on(abs(h-432.)-2.));float up=on(h-459.);float ro=max(on(abs(mod(x+15.7,31.4)-15.7)-5.-2.5*sin((h-459.)*.16)),on(abs(h-500.)-5.))*on(h-505.);c=mix(c,mix(w,c,in_),up);c=mix(c,st*1.12,ro*(1.-up));\n"
"  float W_=h<34.?30.:h<46.?26.:h>160.&&h<182.?20.+(h-160.)*.5:19.;if(h<182.&&D<W_){float e=sqrt(max(1.-pow(fract(D/W_*(h<46.||h>160.?1.:1.5)+(h<46.||h>160.?0.:.5))*2.-1.,2.),0.));if(h<46.||h>160.)e=sqrt(max(1.-pow(D/W_,2.),0.));c=mix(st*(.55+.66*e),gd*(.6+.55*e),max(on(abs(h-48.)-1.8),on(abs(h-158.)-1.8)));}\n"
"  else if(h<62.){float b=abs(mod(x+13.5,27.)-13.5),r=4.2+3.2*sin(h*.13);if(h>52.||h<13.||b<r)c=st*(h>52.||h<13.?1.10-.3*smoothstep(52.,54.,h)*(1.-smoothstep(54.,57.,h)):.74+.5*sqrt(max(1.-b*b/(r*r),0.)));c=mix(c,gd,on(abs(h-61.)-1.2));}return c;}\n" // 手すり
" float ed=mod(floor(U+.5),12.),r=h1(vec2(ed,7.)),s=x>0.?-1.:1.;float full=step(.52,r),H=mix(70.+300.*r,392.,full)+(1.-full)*20.*(fb(vec2(X*.09,ed))-.5)-(1.-full)*D*s*.35;\n"
" float R=arch(vec2(x,h),176.,392.),jag=26.*(fb(vec2(X,h)*.05)-.5);if(h>392.&&full>.5&&D<46.+90.*h1(vec2(ed,s+5.))+jag){vec3 w=st*(1.12-.03*abs(R));w=mix(w,gd,on(abs(abs(R)-14.)-1.4)*.8);c=mix(c,w,on(abs(R)-17.));}\n" // 折れたアーチ
" float W_=h<30.?46.:h<44.?40.:h>366.?32.+(h-366.)*.55:29.;if(D<W_&&h<H&&h<404.){float b=h<44.||h>366.?0.:1.,z=fract(D/W_*(b>0.?2.5:1.)+b*.5)*2.-1.,e=b>0.?sqrt(max(1.-z*z,0.)):sqrt(max(1.-pow(D/W_,2.),0.));c=st*(.50+.62*e)*(.92+.16*n);c=mix(c,gd*(.6+.55*e),max(on(abs(h-50.)-2.),on(abs(h-360.)-2.6)));if(full<.5)c=mix(c,st*1.25,on(h>H-5.?-1.:2.));}\n"
" float L=34.+70.*(fb(vec2(X*.018,ed*0.+2.))-.35);if(h<L&&D>W_){float r_=floor(h/24.),bx=(X+mod(r_,2.)*31.)/62.,j=min(31.-abs(fract(bx)-.5)*62.,12.-abs(mod(h,24.)-12.));c=st*(.74+.16*h1(vec2(floor(bx),r_))+.2*(n-.5))*mix(.72,1.,smoothstep(.4,1.8,j));c=mix(c,st*1.2,on(L-h-3.));}\n" // 崩れ残った壁
" for(int i=0;i<3;i++){vec2 q=vec2(x-120.*(h1(vec2(k,float(i)+31.))-.5)*2.,h-(190.+170.*h1(vec2(k,float(i)+41.))));float z=9.+20.*h1(vec2(k,float(i)+51.));float d=max(abs(q.x)+abs(q.y)*.55-z,q.y-z*.45)+5.*(fb(vec2(X,h)*.08)-.5);c=mix(c,st*(.60+.50*smoothstep(-z,z*.4,q.y)),on(d));}return c;}\n" // 浮かぶ欠片
"void main(){float U=v.x*12.+.5,k=mod(floor(U),12.),x=(fract(U)-.5)*377.,h=v.y*560.,X=(U-6.5)*377.;if(ph>0){vec3 c=open_(U,k,x,h,X);o=vec4(c+(h1(gl_FragCoord.xy)-.5)/220.,1.);return;}vec3 st=ph==0?vec3(.830,.805,.800):ph==1?vec3(.620,.680,.800):vec3(.740,.700,.830),gd=ph==1?vec3(.70,.66,.58):vec3(.80,.64,.36);\n"
" float r=floor(h/38.),bx=(X+mod(r,2.)*47.)/94.,j=min(47.-abs(fract(bx)-.5)*94.,19.-abs(mod(h,38.)-19.)),n=fb(vec2(X,h)*.03),vn=smoothstep(.03,0.,abs(fb(vec2(X*.012+n,h*.012))-.5));vec3 c=st*(.90+.10*h1(vec2(floor(bx),r))+.16*(n-.5)-.10*vn);c*=mix(.80,1.,smoothstep(.4,1.8,j));float gw=0.;\n" // 白い石積み
" if(mod(k,2.)<.5){float d=max(arch(vec2(x,h),96.,250.),84.-h),bev=smoothstep(0.,18.,d);c=mix(c,st*(1.28-.42*bev),on(d-18.));c=mix(c,gd,on(abs(d-19.5)-1.6)*.9);\n"
"  float q=length(vec2(x,h-330.)),g=on(abs(x)-3.4)*step(h,292.);g=max(g,on(abs(abs(x)-48.)-2.2)*step(h,300.));g=max(g,on(abs(q-36.)-3.));for(int i=0;i<8;i++){float z=float(i)*.7854;vec2 e=vec2(x,h-330.)-22.*vec2(cos(z),sin(z));g=max(g,on(abs(length(e)-11.)-1.5));}g=max(g,on(abs(arch(vec2(abs(x)-48.,h),44.,226.))-2.2)*step(226.,h)*step(h,304.));g=max(g,on(abs(mod(h-84.,74.)-37.)-1.3)*step(h,226.));\n"
"  vec3 gl=glass(vec2(x,h),h);if(q<35.){float a=atan(h-330.,x);gl=mix(gl,(ph==1?vec3(.70,.84,1.):vec3(1.,.90,.70))*(.95+.12*cos(a*8.)),.75);}c=mix(c,mix(gl,st*.62,g),on(d));gw=exp(-max(d,0.)/52.);}\n"
" else{for(int i=-1;i<2;i++){vec2 p=vec2(x-float(i)*62.,h);float s=i==0?212.:188.,d=max(arch(p,21.,s),96.-h);c=mix(c,st*(1.25-.40*smoothstep(0.,10.,d)),on(d-10.));c=mix(c,gd,on(abs(d-11.)-1.1)*.9);vec3 gl=glass(p*1.15+40.*float(i),h);float g=max(on(abs(p.x)-1.4),on(abs(mod(h-96.,46.)-23.)-1.1));c=mix(c,mix(gl,st*.62,g),on(d));gw=max(gw,exp(-max(d,0.)/34.)*.8);}\n"
"  vec2 p=vec2(x,h-322.);float q=length(p),a=atan(p.y,p.x),d=q-52.;c=mix(c,st*(1.28-.42*smoothstep(0.,13.,d)),on(d-13.));c=mix(c,gd,on(abs(d-14.)-1.4)*.9);float g=max(on(abs(q-17.)-2.),on(abs(q-49.)-2.2));g=max(g,on(abs(sin(a*6.))*q/6.-1.4)*step(17.,q)*step(q,36.));float z=mod(a+.2618,.5236)-.2618;g=max(g,on(abs(length(vec2(q*cos(z)-38.,q*sin(z)))-9.6)-1.4));\n"
"  vec3 gl=glass(p*1.3,h);gl=mix(gl,ph==1?vec3(.62,.80,1.):vec3(1.,.84,.58),on(q-17.)*.8);c=mix(c,mix(gl,st*.62,g),on(d));gw=max(gw,exp(-max(d,0.)/40.));}\n" // 薔薇窓
" c+=(ph==0?vec3(.20,.17,.11):ph==1?vec3(.10,.15,.24):vec3(.19,.15,.19))*gw*.55;\n"
" float R=arch(vec2(x,h),176.,392.);if(h>392.){c=mix(c,st*(1.30-.03*abs(R)),on(abs(R)-9.));c=mix(c,gd,on(abs(abs(R)-10.)-1.1)*.7);c*=mix(1.,.78,on(-R+9.));}\n"
" float D=188.5-abs(x),W_=h<30.?46.:h<44.?40.:h>366.&&h<392.?32.+(h-366.)*.55:29.;if(D<W_&&h<404.){float z=fract(D/W_*(h<44.||h>366.?1.:2.5)+(h<44.||h>366.?0.:.5))*2.-1.,e=h<44.||h>366.?sqrt(max(1.-pow(D/W_,2.),0.)):sqrt(max(1.-z*z,0.));c=st*(.62+.62*e)*(.95+.10*n);c=mix(c,gd*(.60+.55*e),max(on(abs(h-50.)-2.),max(on(abs(h-360.)-2.6),on(abs(h-394.)-2.4))));}else c*=1.-.24*exp(-(D-W_)/16.);\n" // 束ねた柱
" if(h<62.&&D>W_){c=mix(st*.86,st*1.08,smoothstep(2.,5.,min(24.-abs(mod(x+24.,48.)-24.),21.-abs(h-30.))));c=mix(c,gd,on(abs(h-60.)-1.6)*.9);}\n"
" float sh=smoothstep(.45,.95,sin(X*.0333+h*.022)*.5+.5)*smoothstep(20.,300.,h);c+=(ph==0?vec3(.11,.09,.05):ph==1?vec3(.05,.08,.13):vec3(.10,.08,.09))*sh;\n" // 斜めに差す光
" c=mix(c,ph==0?vec3(.86,.82,.76):ph==1?vec3(.40,.50,.72):vec3(.76,.68,.88),smoothstep(380.,560.,h)*.55);o=vec4(c+(h1(gl_FragCoord.xy)-.5)/220.,1.);}";
static void fbo(GLuint*f,GLuint c,int tex,GLuint d,int w,int h,int ms){
  glGenFramebuffers(1,f);glBindFramebuffer(GL_FRAMEBUFFER,*f);if(tex)glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,c,0);else{glBindRenderbuffer(GL_RENDERBUFFER,c);glRenderbufferStorageMultisample(GL_RENDERBUFFER,ms,GL_RGBA8,w,h);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_RENDERBUFFER,c);}
  if(d){glBindRenderbuffer(GL_RENDERBUFFER,d);glRenderbufferStorageMultisample(GL_RENDERBUFFER,ms,GL_DEPTH_COMPONENT24,w,h);glFramebufferRenderbuffer(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_RENDERBUFFER,d);}
  if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE){fprintf(stderr,"shionari: cannot create render targets\n");exit(1);}}
static void sized(void){const int ms=sv.lite?MIN(ms_,2):ms_;if(mw==rw&&mh==rh&&mm==ms)return;mm=ms;if(mw){GLuint f[]={fbm,fbr,rfb},t[]={ct,rft},r[]={cm,dm,rfd};glDeleteFramebuffers(3,f);glDeleteTextures(2,t);glDeleteRenderbuffers(3,r);}mw=rw;mh=rh;
  GLuint r[3];glGenRenderbuffers(3,r);cm=r[0];dm=r[1];rfd=r[2];fbo(&fbm,cm,0,dm,rw,rh,ms);ct=gl_tex(rw,rh,NULL,0);fbo(&fbr,ct,1,0,rw,rh,0);rft=gl_tex(rw/2,rh/2,NULL,0);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_CLAMP_TO_EDGE);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);fbo(&rfb,rft,1,rfd,rw/2,rh/2,0);}
enum{U_C,U_D,U_T,U_GT,U_A,U_N};static GLuint nzt[2],sps[FO_N][3];static GLint spu[FO_N][3][U_N];
static void nz_make(void){GLuint p=gl_prog(VS,ZFS),f;glBindVertexArray(svao);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glUseProgram(p);for(int k=0;k<2;k++){glGenTextures(1,&nzt[k]);glBindTexture(GL_TEXTURE_2D,nzt[k]);glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA16F,k?1536:512,k?1536:512,0,GL_RGBA,GL_FLOAT,NULL);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);glGenFramebuffers(1,&f);glBindFramebuffer(GL_FRAMEBUFFER,f);glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,nzt[k],0);glViewport(0,0,k?1536:512,k?1536:512);glUniform1i(glGetUniformLocation(p,"k"),k);glDrawArrays(GL_TRIANGLES,0,3);glBindTexture(GL_TEXTURE_2D,nzt[k]);glGenerateMipmap(GL_TEXTURE_2D);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteFramebuffers(1,&f);}glDeleteProgram(p);}
/* 舞台のシェーダーは、相手と段階ごとに要る所だけを残して作る。戦いの途中で止まらないよう、3段階ぶんを先に */
static void sp_make(void){if(!sps[foe][0])for(int i=0;i<3;i++){char b[65536];static const int sky[FO_N]={0,1,3,2};snprintf(b,sizeof b,"#version 330 core\nconst int ph=%d,sky=%d;\n%s",i,sky[foe],FS);GLuint p=sps[foe][i]=gl_prog(VS,b);glUseProgram(p);static const char*const n[5]={"wall","refl","neb","nz","vz"};for(int k=0;k<5;k++)glUniform1i(glGetUniformLocation(p,n[k]),k);static const char*const u[U_N]={"C","D","T","gt","A"};for(int k=0;k<U_N;k++)spu[foe][i][k]=glGetUniformLocation(p,u[k]);}sp=sps[foe][CLAMP(B.phase,0,2)];}
void gl_start(void){
  for(int i=0;i<W*H;i++)zb[i]=1e9f;GLint m;glGetIntegerv(GL_MAX_SAMPLES,&m);ms_=MIN(ms_,m);glGenVertexArrays(1,&svao);nz_make();
  gx_init();ch_init();gl_ok=1;wph=-1;}
void scene_make(int ph){(void)ph;wph=-1;} // 壁の絵は bg_make の後、描く時に作る
static void wall_make(void){enum{TW=4200};u32*t=malloc(sizeof(u32)*H*TW);if(!t)abort();for(int y=0;y<H;y++)for(int x=0;x<TW;x++){u32 c=bg_tex(x,y);t[y*TW+x]=0xff000000|(c&255)<<16|(c&0xff00)|(c>>16&255);}if(wall)glDeleteTextures(1,&wall);wall=gl_tex(TW,H,t,1);free(t);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);wph=B.phase;}
static void cat_make(void);static int cat_ok;
static void bake(GLuint*p,const char*fs,int TW,int TH){GLuint f;if(!*p)*p=gl_prog(VS,fs);if(neb)glDeleteTextures(1,&neb);neb=gl_tex(TW,TH,NULL,1);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_CLAMP_TO_EDGE);fbo(&f,neb,1,0,TW,TH,0);
  glViewport(0,0,TW,TH);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);glUseProgram(*p);glUniform1i(glGetUniformLocation(*p,"ph"),B.phase);glBindVertexArray(svao);glDrawArrays(GL_TRIANGLES,0,3);glBindTexture(GL_TEXTURE_2D,neb);glGenerateMipmap(GL_TEXTURE_2D);glBindFramebuffer(GL_FRAMEBUFFER,fbm);glDeleteFramebuffers(1,&f);}
static void neb_make(void){if(!cat_ok){cat_ok=1;cat_make();} /* 戦いの途中で止まらないよう、先に作る */bake(&nbp,NFS,4096,2048);}
/* 四芒星の輪郭。√x+√z=√r の曲線を4つ */
enum{SQ=10,SV=SQ*4};static const u32 irid[4]={0xff9ad8,0x9ae4ff,0xfff0b0,0xc4a4ff};
static void star_pts(const Haz*h,float k,V3*o){float s=sinf(h->a),c=cosf(h->a),r=h->r1*k;for(int j=0;j<SV;j++){int q=j/SQ;float t=(j%SQ)/(float)SQ,x=(1-t)*(1-t)*r,z=t*t*r,u=q==0?x:q==1?-z:q==2?-x:z,w=q==0?z:q==1?x:q==2?-z:-x;o[j]=(V3){h->p.x+u*c+w*s,0,h->p.z-u*s+w*c};}}
static u32 hue(float f){float q=CLAMP(f,0,.999f)*3;int i=(int)q;static const u8 o[4]={2,0,3,1};return mix(irid[o[i]],irid[o[i+1]],(int)((q-i)*256));} /* 中心から先へ: 黄、桃、藤、水色 */
/* 床の印: 落ちる前は赤に白い縁、落ちたら虹の光。カメラの後ろへ回る所だけが欠けるよう、細かく割る */
static void star_floor(void){
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_STAR)continue;int l=h->wind-h->t,n=h->r1>200?8:3;float pr=MIN(h->t/(float)h->wind,1),al=l>0?.24f+.40f*pr+(l<40&&(l&7)>3?.16f:0):.62f*CLAMP(1+l/28.f,0,1);V3 o[SV];star_pts(h,1,o);
    #define AT(q,m) (V3){h->p.x+((q).x-h->p.x)*(m),0,h->p.z+((q).z-h->p.z)*(m)}
    for(int j=0;j<SV;j++){V3 a=o[j],b=o[(j+1)%SV];for(int r=0;r<n;r++){float m0=r/(float)n,m1=(r+1)/(float)n;u32 c0=l>0?0xff5418:hue(m0),c1=l>0?0xff5418:hue(m1);V3 t1[3]={AT(a,m0),AT(a,m1),AT(b,m1)},t2[3]={AT(a,m0),AT(b,m1),AT(b,m0)};gx_tri3(t1,(u32[]){c0,c1,c1},(float[]){al,al,al},0);if(r)gx_tri3(t2,(u32[]){c0,c1,c0},(float[]){al,al,al},0);}
      if(l>0){V3 d={b.x-a.x,0,b.z-a.z};float q=1.5f/(hypotf(d.x,d.z)+.01f);V3 w={d.z*q,0,-d.x*q};for(int r=0;r<4;r++){float u0=r/4.f,u1=(r+1)/4.f;V3 A={a.x+d.x*u0,0,a.z+d.z*u0},B_={a.x+d.x*u1,0,a.z+d.z*u1},t1[3]={{A.x-w.x,0,A.z-w.z},{A.x+w.x,0,A.z+w.z},{B_.x+w.x,0,B_.z+w.z}},t2[3]={t1[0],t1[2],{B_.x-w.x,0,B_.z-w.z}};const u32 c[3]={0xffe8f8,0xffe8f8,0xffe8f8};const float q_[3]={.9f,.9f,.9f};gx_tri3(t1,c,q_,0);gx_tri3(t2,c,q_,0);}}}
  }
}
/* 紫の糸: 芯とにじみの2枚の帯を、カメラへ向けて張る */
static void strip(V3 p,V3 q,float w,u32 c,float a0,float a1,float add){V3 d={q.x-p.x,q.y-p.y,q.z-p.z},e={p.x-cam.x,p.y-cam.y,p.z-cam.z},s={d.y*e.z-d.z*e.y,d.z*e.x-d.x*e.z,d.x*e.y-d.y*e.x};float l=w/(sqrtf(s.x*s.x+s.y*s.y+s.z*s.z)+1e-3f);
  for(int i=-1;i<2;i+=2){V3 u={p.x+s.x*l*i,p.y+s.y*l*i,p.z+s.z*l*i},v={q.x+s.x*l*i,q.y+s.y*l*i,q.z+s.z*l*i};gx_tri3((V3[]){p,q,v},(u32[]){c,c,c},(float[]){a0,a1,0},add);gx_tri3((V3[]){p,v,u},(u32[]){c,c,c},(float[]){a0,0,0},add);}}
static void wire_draw(void){
  if(wire_on<=0||foe!=FO_GEMINI)return;enum{N=18};const float pd=hypotf(bp.p.x-cam.x,bp.p.z-cam.z); // 主人公より手前の糸は薄くして、2人を隠さない
  for(int i=0;i<NWI;i++){const Wire*w=&wire[i];float on=esm(CLAMP(wire_on*1.8f-i*.08f,0,1)),pu=fmodf(frameno*.006f+i*.37f,1);V3 p=wire_pt(w,0);
    for(int k=1;k<=N;k++){float u=k/(float)N;if(u>on+.001f)break;V3 q=wire_pt(w,u);float g=MAX(1-fabsf(u-pu)*7,0)*.4f+w->hit*.5f,dc=hypotf(q.x-cam.x,q.z-cam.z),fd=CLAMP((dc-60)/90,0,1)*(.28f+.72f*CLAMP((dc-pd+10)/50,0,1));strip(p,q,4.2f+2*w->hit,0x9a3cff,(.40f+g*.5f)*fd,(.40f+g*.5f)*fd,1);strip(p,q,1.1f,0xe4b8ff,(.85f+g)*fd>1?1:(.85f+g)*fd,(.85f+g)*fd>1?1:(.85f+g)*fd,0);p=q;}
    for(int e=0;e<2;e++){float x,y,z;V3 a=e?w->b:w->a;if((e?on>.98f:1)&&proj(a,&x,&y,&z)&&z>40){float q=(9+2*sinf(frameno*.05f+i))*cam.f/z;glow(x,y,q*1.8f,0xa050ff,170);spark(x-q*.6f,y,x+q*.6f,y,0xf0d8ff,230);spark(x,y-q,x,y+q,0xf0d8ff,230);}}} // 端は星に結ばれている
}
/* ---- オーラの猫。太さの違う管を滑らかに溶け合わせた体を、最初に1度だけ網目にする。0: 立つ 1: 跳ぶ ---- */
typedef struct{V3 a,b;float r0,r1;}Tube;typedef struct{V3 p,n;}CatV;static CatV cv[3][2600];static u16 cq[3][2600][4];static int cvn[3],cqn[3];
static const Tube cat_t[3][20]={ /* 2: 白竜の頭 */
 {{{0,12.5f,-8},{0,13,7},4.3f,4.5f},{{0,14.5f,7},{0,19.5f,11.5f},3.7f,3.4f},{{0,22,12.6f},{0,21.6f,14.2f},5.3f,4.6f},{{0,20.2f,17},{0,20,18.2f},2.5f,1.9f},{{2.9f,25,12.4f},{4.5f,31,11.6f},2.4f,.4f},{{-2.9f,25,12.4f},{-4.5f,31,11.6f},2.4f,.4f},
  {{2.5f,11,7},{2.6f,2,7.6f},2.3f,1.4f},{{-2.5f,11,7},{-2.6f,2,7.6f},2.3f,1.4f},{{2.6f,1.6f,7.6f},{2.6f,1.5f,9.4f},1.5f,1.5f},{{-2.6f,1.6f,7.6f},{-2.6f,1.5f,9.4f},1.5f,1.5f},
  {{2.6f,11.5f,-8.5f},{3.1f,6.6f,-6},3.5f,2.2f},{{-2.6f,11.5f,-8.5f},{-3.1f,6.6f,-6},3.5f,2.2f},{{3.1f,6.6f,-6},{3.1f,2.2f,-10},2,1.3f},{{-3.1f,6.6f,-6},{-3.1f,2.2f,-10},2,1.3f},{{3.1f,1.6f,-10},{3.1f,1.5f,-7.2f},1.4f,1.5f},{{-3.1f,1.6f,-10},{-3.1f,1.5f,-7.2f},1.4f,1.5f},
  {{0,14,-11.5f},{0,15.5f,-19},1.9f,1.6f},{{0,15.5f,-19},{0,21,-24},1.6f,1.5f},{{0,21,-24},{0,29,-23.5f},1.5f,1.4f},{{0,29,-23.5f},{0,32.5f,-20.5f},1.4f,1.1f}},
 {{{0,14,-12},{0,14.5f,9},3.9f,4.6f},{{0,15,9},{0,17.5f,14.5f},3.8f,3.5f},{{0,18.8f,16.6f},{0,18.4f,18.2f},5.2f,4.5f},{{0,17,21},{0,16.8f,22.2f},2.4f,1.9f},{{2.9f,21.8f,15.4f},{4.3f,27,11.8f},2.3f,.4f},{{-2.9f,21.8f,15.4f},{-4.3f,27,11.8f},2.3f,.4f},
  {{2.6f,12.5f,10},{3.4f,8.6f,18},2.4f,1.7f},{{-2.6f,12.5f,10},{-3.4f,8.6f,18},2.4f,1.7f},{{3.4f,8.6f,18},{3.9f,8.8f,26},1.7f,1.5f},{{-3.4f,8.6f,18},{-3.9f,8.8f,26},1.7f,1.5f},
  {{2.5f,13,-12},{3.2f,9.6f,-18},3.5f,2.2f},{{-2.5f,13,-12},{-3.2f,9.6f,-18},3.5f,2.2f},{{3.2f,9.6f,-18},{3.4f,8.6f,-26},2,1.3f},{{-3.2f,9.6f,-18},{-3.4f,8.6f,-26},2,1.3f},{{3.4f,8.6f,-26},{3.4f,7.4f,-29},1.4f,1.2f},{{-3.4f,8.6f,-26},{-3.4f,7.4f,-29},1.4f,1.2f},
  {{0,14.5f,-15},{0,18,-22},1.9f,1.6f},{{0,18,-22},{0,20.5f,-29},1.6f,1.5f},{{0,20.5f,-29},{0,20,-36},1.5f,1.4f},{{0,20,-36},{0,17.5f,-41},1.4f,1.0f}},
 {{{0,15,-6},{0,16,2},7,6.4f},{{0,15,4},{0,13.6f,20},5,3.3f},{{0,15.4f,19.5f},{0,15,21},2.7f,2.2f},{{0,8.6f,-1},{0,5.4f,16},3.5f,1.9f},{{3.6f,20,-5},{7.8f,31,-25},2.1f,.6f},{{-3.6f,20,-5},{-7.8f,31,-25},2.1f,.6f},
  {{5.6f,26,-15},{9,24.5f,-23},1.2f,.5f},{{-5.6f,26,-15},{-9,24.5f,-23},1.2f,.5f},{{4,20,5},{5,20.6f,-2},1.8f,2.1f},{{-4,20,5},{-5,20.6f,-2},1.8f,2.1f},{{6,13,-6},{9.2f,13,-16},2.6f,.7f},{{-6,13,-6},{-9.2f,13,-16},2.6f,.7f},
  {{5,9,-5},{8.2f,6,-14},2.2f,.7f},{{-5,9,-5},{-8.2f,6,-14},2.2f,.7f},{{0,14,-8},{0,14,-17},6.6f,5.6f},{{2.5f,11.5f,17},{2.7f,7.4f,18},1.2f,.7f},{{-2.5f,11.5f,17},{-2.7f,7.4f,18},1.2f,.7f},{{0,21,-4},{0,26,-15},2,.7f},{{0,4.6f,12},{0,1.4f,6},1.5f,.7f},{{0,17,16},{0,18.6f,13},1.5f,1}}};
static float cat_sd(int k,V3 p){float d=1e9f;for(int i=0;i<20;i++){const Tube*t=&cat_t[k][i];V3 e={t->b.x-t->a.x,t->b.y-t->a.y,t->b.z-t->a.z},q={p.x-t->a.x,p.y-t->a.y,p.z-t->a.z};float u=CLAMP((q.x*e.x+q.y*e.y+q.z*e.z)/(e.x*e.x+e.y*e.y+e.z*e.z),0,1);q.x-=e.x*u;q.y-=e.y*u;q.z-=e.z*u;float f=sqrtf(q.x*q.x+q.y*q.y+q.z*q.z)-(t->r0+(t->r1-t->r0)*u),K=i==4||i==5?1.f:2.2f,h=MAX(K-fabsf(d-f),0)/K;d=MIN(d,f)-h*h*K*.25f;}return d;}
static void cat_make(void){
  enum{X=16,Y=26,Z=54};static float g[X][Y][Z];static u16 id[X][Y][Z];const float C=1.45f;
  for(int k=0;k<3;k++){int n=0,m=0;for(int x=0;x<X;x++)for(int y=0;y<Y;y++)for(int z=0;z<Z;z++)g[x][y][z]=cat_sd(k,(V3){(x-7.5f)*C,(y-1)*C,(z-31)*C});memset(id,255,sizeof id);
    for(int x=0;x<X-1;x++)for(int y=0;y<Y-1;y++)for(int z=0;z<Z-1;z++){V3 a={0};int c=0;for(int e=0;e<12;e++){int ax_=e/4,u=e&1,v=e>>1&1,o[3]={0},w[3];o[(ax_+1)%3]=u;o[(ax_+2)%3]=v;memcpy(w,o,sizeof w);w[ax_]=1;float f=g[x+o[0]][y+o[1]][z+o[2]],h=g[x+w[0]][y+w[1]][z+w[2]];if((f<0)==(h<0))continue;float t=f/(f-h);a.x+=o[0]+(w[0]-o[0])*t;a.y+=o[1]+(w[1]-o[1])*t;a.z+=o[2]+(w[2]-o[2])*t;c++;}
      if(!c||n>=LEN(cv[0]))continue;V3 p={(x+a.x/c-7.5f)*C,(y+a.y/c-1)*C,(z+a.z/c-31)*C};const float E=.3f;V3 q={cat_sd(k,(V3){p.x+E,p.y,p.z})-cat_sd(k,(V3){p.x-E,p.y,p.z}),cat_sd(k,(V3){p.x,p.y+E,p.z})-cat_sd(k,(V3){p.x,p.y-E,p.z}),cat_sd(k,(V3){p.x,p.y,p.z+E})-cat_sd(k,(V3){p.x,p.y,p.z-E})};float l=sqrtf(q.x*q.x+q.y*q.y+q.z*q.z)+1e-6f;cv[k][n].p=p;cv[k][n].n=(V3){q.x/l,q.y/l,q.z/l};id[x][y][z]=(u16)n++;}
    for(int x=1;x<X-1;x++)for(int y=1;y<Y-1;y++)for(int z=1;z<Z-1;z++)for(int e=0;e<3;e++){if((g[x][y][z]<0)==(g[x+(e==0)][y+(e==1)][z+(e==2)]<0)||m>=LEN(cq[0]))continue;int u=(e+1)%3,v=(e+2)%3;u16*q=cq[k][m];int ok=1;for(int j=0;j<4;j++){int o[3]={x,y,z};o[u]-=j==1||j==2;o[v]-=j>=2;q[j]=id[o[0]][o[1]][o[2]];ok&=q[j]!=65535;}m+=ok;}
    cvn[k]=n;cqn[k]=m;}}
static void cats_draw(void){
  int any=0;for(int i=0;i<NCAT;i++)any|=cat[i].on;if(!any)return;
  for(int i=0;i<NCAT;i++){const Cat*c=&cat[i];if(!c->on)continue;int l=c->wind-c->t,k=l<=14&&l>-6;float s=sinf(c->yaw),q=cosf(c->yaw),ps=k?sinf(c->pitch):0,pc=k?cosf(c->pitch):1,K=1.5f*esm(MIN(c->t/14.f,1)),cr=l>14&&l<=CAT_LOCK?1-(l-14)/(float)(CAT_LOCK-14):0,w=sinf(frameno*.12f+i*1.7f)*.16f,al=MIN(c->t/12.f,1)*(l<0?CLAMP(1+l/20.f,0,1):1);
    const V3 X={q*K,0,-s*K},Y={s*ps*K*(1-.26f*cr),pc*K*(1-.26f*cr),q*ps*K*(1-.26f*cr)},Z={s*pc*K,-ps*K,q*pc*K}; // 飛ぶ前は低く構える
    #define CW(v) (V3){c->p.x+X.x*(v).x+Y.x*(v).y+Z.x*(v).z,c->p.y+X.y*(v).x+Y.y*(v).y+Z.y*(v).z,c->p.z+X.z*(v).x+Y.z*(v).y+Z.z*(v).z}
    static V3 o[2600];static float a_[2600];static u32 co[2600];
    for(int j=0;j<cvn[k];j++){V3 p=cv[k][j].p,n=cv[k][j].n;float tl=MAX(-14-p.z,0);p.x+=w*tl;o[j]=CW(p);V3 m={X.x*n.x+Y.x*n.y+Z.x*n.z,X.y*n.x+Y.y*n.y+Z.y*n.z,X.z*n.x+Y.z*n.y+Z.z*n.z},v={cam.x-o[j].x,cam.y-o[j].y,cam.z-o[j].z};float d=(m.x*v.x+m.y*v.y+m.z*v.z)/(sqrtf((m.x*m.x+m.y*m.y+m.z*m.z)*(v.x*v.x+v.y*v.y+v.z*v.z))+.01f),f=1-MAX(d,0);a_[j]=d<-.25f?-1:al*(.42f+.58f*f*f);co[j]=mix(0x5a1cc8,0xf0b8ff,(int)(CLAMP(f*f*1.25f+.06f*sinf(p.y*.5f-frameno*.2f),0,1)*256));}
    for(int j=0;j<cqn[k];j++){const u16*t=cq[k][j];if(a_[t[0]]<0||a_[t[1]]<0||a_[t[2]]<0||a_[t[3]]<0)continue;gx_tri3((V3[]){o[t[0]],o[t[1]],o[t[2]]},(u32[]){co[t[0]],co[t[1]],co[t[2]]},(float[]){a_[t[0]],a_[t[1]],a_[t[2]]},.45f);gx_tri3((V3[]){o[t[0]],o[t[2]],o[t[3]]},(u32[]){co[t[0]],co[t[2]],co[t[3]]},(float[]){a_[t[0]],a_[t[2]],a_[t[3]]},.45f);}
    float x,y,z;{V3 g=CW(((V3){0,k?14:15,0}));if(proj(g,&x,&y,&z)&&z>30)glow(x,y,44*cam.f/z,0x9040ff,(int)(al*(80+90*cr)));}
    for(int e=-1;e<2;e+=2){V3 h=k?(V3){e*2.3f,19.6f,21.8f}:(V3){e*2.3f,22.8f,18},g=CW(h);float fx=X.x*e*.5f+Z.x,fz=X.z*e*.5f+Z.z;if(fx*(cam.x-g.x)+fz*(cam.z-g.z)>0&&proj(g,&x,&y,&z)&&z>30){float r=1.5f*cam.f/z;glow(x,y,r*(3+4*cr),0xffe070,(int)(al*(150+100*cr)));ell(x,y,r,r*(cr>0||k?.6f:1),0xfff4b0);}}
    if(l>0&&l<=CAT_LOCK+14){float a=CLAMP((CAT_LOCK+14-l)/12.f,0,1)*(l<=CAT_LOCK?1:.5f),r=21*(l<=CAT_LOCK?1:1.5f);for(int j=0;j<20;j++){float a0=j*PI/10,a1=(j+1)*PI/10;V3 oo={c->to.x,0,c->to.z},u={oo.x+sinf(a0)*r,0,oo.z+cosf(a0)*r},v={oo.x+sinf(a1)*r,0,oo.z+cosf(a1)*r};gx_tri3((V3[]){oo,u,v},(u32[]){0xff5418,0xff5418,0xff5418},(float[]){.10f*a,.55f*a,.55f*a},0);if(l<=CAT_LOCK)strip(u,v,1.6f,0xffe8f8,.9f,.9f,0);}} // 降りてくる所
  }}
/* 上から降る、星の形をした光の柱。落ちる前は細い筋だけが見える */
static void star_draw(void){
  static const float hy[4]={1,60,170,400},ha[4]={1,.80f,.45f,0};
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_STAR)continue;int l=h->wind-h->t,big=h->r1>200;if(l>22)continue;float on=l>0?0:MIN(1,(1-l)/3.f)*CLAMP((h->life-h->t)/9.f,0,1),k=l>0?.12f:.75f+.25f*on,al=l>0?.10f*(1-l/22.f):(big?.050f:.085f)*on;
    V3 o[SV];star_pts(h,k,o);
    for(int pass=0;pass<(l>0||(!big&&h->s[0].x<=0)?1:2);pass++){float m=pass?.40f:1,a_=al*(pass?1.25f:1);
      for(int j=0;j<SV;j++){V3 a=o[j],b=o[(j+1)%SV];if(pass){a.x=h->p.x+(a.x-h->p.x)*m;a.z=h->p.z+(a.z-h->p.z)*m;b.x=h->p.x+(b.x-h->p.x)*m;b.z=h->p.z+(b.z-h->p.z)*m;}
        for(int y=0;y<3;y++){u32 c0=pass?0xffffff:irid[(j/2+y+frameno/5)&3],c1=pass?0xffffff:irid[(j/2+y+1+frameno/5)&3];V3 A={a.x,hy[y],a.z},B_={b.x,hy[y],b.z},C_={a.x,hy[y+1],a.z},D_={b.x,hy[y+1],b.z},t1[3]={A,B_,D_},t2[3]={A,D_,C_};gx_tri3(t1,(u32[]){c0,c0,c1},(float[]){a_*ha[y],a_*ha[y],a_*ha[y+1]},1);gx_tri3(t2,(u32[]){c0,c1,c1},(float[]){a_*ha[y],a_*ha[y+1],a_*ha[y+1]},1);}}}
    if(l>0&&l<=16){float x,y,z;V3 e={h->p.x,l*30.f+6,h->p.z};if(proj(e,&x,&y,&z)&&z>30){float q=(big?46:20)*cam.f/z;glow(x,y,q*1.6f,0xc4b4ff,200);spark(x-q*.6f,y,x+q*.6f,y,0xffffff,256);spark(x,y-q,x,y+q,0xffffff,256);}} // 落ちてくる星
  }}
/* ---- グロックの眷属と風 ---- */
/* コウモリ1匹。大きさ sz、羽ばたきの位相 ph。黒い体に、紅い縁と目 */
static void bat(V3 p,float yaw,float sz,float ph,float al){
  float s=sinf(yaw),c=cosf(yaw),A=.15f+.75f*sinf(ph),B_=A*1.1f-.45f+.35f*cosf(ph),x,y,z;if(al<.02f||!proj(p,&x,&y,&z)||z<30)return;p.y-=sinf(ph)*1.6f*sz;
  #define BW(X,Y,Z) (V3){p.x+(c*(X)+s*(Z))*sz,p.y+(Y)*sz,p.z+(-s*(X)+c*(Z))*sz}
  const u32 dk=0x120818,md=0x3a1030,rm=0xb83868;
  for(int k=-1;k<2;k+=2){float wx=1.6f+10*cosf(A),wy=1+10*sinf(A),tx=wx+15*cosf(B_),ty=wy+15*sinf(B_);
    #define L2(a,b,t) ((a)+((b)-(a))*(t))
    V3 S=BW(k*1.4f,1,1),W_=BW(k*wx,wy,4),T_=BW(k*tx,ty,-3),E0=BW(k*1.2f,0,-5),E1=BW(k*wx*.85f,wy*.85f-.6f,-8.5f),E2=BW(k*L2(wx,tx,.52f),L2(wy,ty,.52f)-.6f,-8),N1=BW(k*wx*.48f,wy*.48f,-4.6f),N2=BW(k*L2(wx,tx,.24f),L2(wy,ty,.24f),-4.8f),N3=BW(k*L2(wx,tx,.78f),L2(wy,ty,.78f),-4.6f);
    const V3 t[7][3]={{S,E0,N1},{S,N1,W_},{W_,N1,E1},{W_,E1,N2},{W_,N2,E2},{W_,E2,N3},{W_,N3,T_}};for(int i=0;i<7;i++)gx_tri3(t[i],(u32[]){i?md:dk,i<2?dk:md,i==1?md:dk},(float[]){.96f*al,.96f*al,.96f*al},0);
    strip(S,W_,1.0f*sz,rm,al,al,.2f);strip(W_,T_,.9f*sz,rm,al,al*.7f,.2f);strip(W_,E1,.5f*sz,rm,al*.8f,al*.4f,.2f);strip(W_,E2,.5f*sz,rm,al*.8f,al*.4f,.2f);
    V3 e0=BW(k*.6f,4.2f,3),e1=BW(k*2.9f,3.6f,3),e2=BW(k*2.7f,8.6f,2.6f);gx_tri3((V3[]){e0,e1,e2},(u32[]){dk,dk,rm},(float[]){al,al,al},0);}
  int o=ga;ga=(int)(256*al);float f;V3 b=BW(0,0,-1),h=BW(0,2.8f,3.6f);if(proj(b,&x,&y,&z)&&z>30){f=sz*cam.f/z;ell(x,y,3.5f*f,4.3f*f,rm);ell(x,y,3.0f*f,3.9f*f,dk);}if(proj(h,&x,&y,&z)&&z>30){f=sz*cam.f/z;ell(x,y,3.3f*f,3.0f*f,0x1c0c22);}ga=o;
  for(int k=-1;k<2;k+=2){V3 e=BW(k*1.4f,3.2f,6.4f);if((s+c*k*.4f)*(cam.x-p.x)+(c-s*k*.4f)*(cam.z-p.z)>0&&proj(e,&x,&y,&z)&&z>30){f=sz*cam.f/z;glow(x,y,4.5f*f,0xff2040,(int)(300*al));dot(x,y,.8f*f,0xff8080,(int)(256*al));}}
}
static void bats_draw(void){
  if(foe!=FO_GROK)return;const float pd=hypotf(bp.p.x-cam.x,bp.p.z-cam.z);
  for(int i=0;i<6;i++){float a=frameno*(.0032f+.0007f*(i%3))*(i&1?1:-1)+i*1.1f,R=520+40*(i%4);V3 p={sinf(a)*R,190+22*sinf(frameno*.02f+i*2)+12*(i%3),cosf(a)*R};if(hypotf(p.x-cam.x,p.z-cam.z)>pd+60)bat(p,a+(i&1?PI/2:-PI/2),1.1f,frameno*.34f+i*1.7f,.85f);} // 広間を舞うコウモリ
  for(int i=0;i<2;i++){const Fam*f=&fam[i];if(f->on<=0)continue;float x,y,z,k=f->ch>0?1-f->ch/34.f:0;if(proj(f->p,&x,&y,&z)&&z>30)glow(x,y,40*cam.f/z,0xa02870,(int)(120*f->on));bat(f->p,f->yaw,1.35f*esm(f->on),frameno*.30f+i*2,f->on);
    if(k>0){V3 q={f->p.x+sinf(f->yaw)*13,f->p.y-4,f->p.z+cosf(f->yaw)*13};if(proj(q,&x,&y,&z)&&z>30){float m=cam.f/z*(.3f+k);glow(x,y,38*m,0xe03080,(int)(320*k));ell(x,y,7.4f*m,7.4f*m,0xc03080);ell(x,y,5.8f*m,5.8f*m,0x0c0412);}}}
  if(flock.t>0){float u=1-flock.t/(float)FLK;for(int i=0;i<13;i++){float h=(i*.618f)-(int)(i*.618f),a=i*2.4f,k=esm(CLAMP(u*1.25f-h*.25f,0,1)),sp=sinf(k*PI)*(26+30*h)+7;V3 p={flock.a.x+(flock.b.x-flock.a.x)*k+cosf(a+u*3)*sp,flock.a.y*(1-k)+18+66*h+sinf(k*PI)*(18+20*sinf(a)),flock.a.z+(flock.b.z-flock.a.z)*k+sinf(a+u*3)*sp};
    bat(p,atan2f(flock.b.x-flock.a.x,flock.b.z-flock.a.z)+.5f*sinf(a+u*7),.95f,frameno*.6f+i*1.3f,1);}}
}
/* 旋風: 体を巻く風の筋が渦を作る */
static void wind_draw(void){
  if(whirl.k<=0||foe!=FO_GROK)return;const float k=whirl.k;
  for(int i=0;i<30;i++){float h=(i*.381966f)-(int)(i*.381966f),y=4+h*112,r=(26+h*34+9*sinf(i*2.3f))*(.6f+.4f*k),a=i*2.39996f-(float)frameno*(.40f+.10f*(i%3)),ln=1.5f+.9f*(i%4)/3.f;V3 p={0};for(int j=0;j<=7;j++){float u=j/7.f,b=a+ln*u;V3 q={bb.p.x+cosf(b)*r,bb.p.y+y+9*u,bb.p.z+sinf(b)*r};float al=MIN(sinf(u*PI)*1.25f,1)*k;if(j)strip(p,q,(2.2f+4.2f*h)*(.4f+.6f*sinf(u*PI)),i%3?0xe4dcf4:0x541a48,al*(i%3?.72f:.9f),al*(i%3?.72f:.9f),i%3?.35f:0);p=q;}}
  for(int j=0;j<28;j++){float a0=j*PI/14-frameno*.2f,a1=a0+PI/14;V3 o={bb.p.x,0,bb.p.z},u={o.x+cosf(a0)*WHL_R,0,o.z+sinf(a0)*WHL_R},v={o.x+cosf(a1)*WHL_R,0,o.z+sinf(a1)*WHL_R};gx_tri3((V3[]){o,u,v},(u32[]){0xff5418,0xff5418,0xff5418},(float[]){0,.42f*k,.42f*k},0);strip(u,v,1.5f,0xffd8d0,.75f*k,.75f*k,0);}
}
/* 投げた斧。床の影と赤い輪が、いまの当たる範囲 */
static void axe_draw(void){
  if(!axe.on||foe!=FO_GROK)return;const float r=axe.leg==2?20:AXE_R;for(int j=0;j<20;j++){float a0=j*PI/10,a1=(j+1)*PI/10;V3 o={axe.p.x,0,axe.p.z},u={o.x+cosf(a0)*r,0,o.z+sinf(a0)*r},v={o.x+cosf(a1)*r,0,o.z+sinf(a1)*r};u32 c=axe.leg==2?0x000000:0xff4418;gx_tri3((V3[]){o,u,v},(u32[]){0,c,c},(float[]){.5f,.30f,.30f},0);if(axe.leg<2)strip(u,v,1.6f,0xffd8c0,.8f,.8f,0);}
  for(int e=0;e<2;e++)for(int j=0;j<9;j++){float a0=axe.spin+e*PI-j*.17f,a1=a0-.17f,q=1-j/9.f;V3 u={axe.p.x+sinf(a0)*46,axe.p.y,axe.p.z+cosf(a0)*46},v={axe.p.x+sinf(a1)*46,axe.p.y,axe.p.z+cosf(a1)*46};strip(u,v,8*q+1,e?0xffc060:0xff7050,.55f*q,.55f*(q-.11f),.8f);}
}
/* 黒い大斧が落ちる帯: 落ちる前は赤、落ちたら黒い炎の跡 */
static float near_fade(V3 p);static V3 vadd(V3 a,V3 b,float k);
static void slam_draw(void){
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_SLAM)continue;int l=h->wind-h->t;float s=sinf(h->a),c=cosf(h->a),pr=MIN(h->t/(float)h->wind,1),al=l>0?.20f+.36f*pr+(l<16&&(l&3)>1?.18f:0):0,q=l>0?0:CLAMP(1+l/24.f,0,1);
    #define SP_(l_,k_) (V3){h->p.x+s*(l_)+c*(k_)*h->w,0,h->p.z+c*(l_)-s*(k_)*h->w}
    const int N=8;for(int j=0;j<N;j++){float a=-14+(h->r1+14)*j/N,b=-14+(h->r1+14)*(j+1)/N;V3 A=SP_(a,-1),B_=SP_(a,1),C_=SP_(b,1),D_=SP_(b,-1),M0=SP_(a,0),M1=SP_(b,0);
      if(l>0){u32 r[3]={0xff4014,0xff4014,0xff4014};float f[3]={al,al,al};gx_tri3((V3[]){A,B_,C_},r,f,0);gx_tri3((V3[]){A,C_,D_},r,f,0);float e=l<16?.95f:.6f;strip(A,D_,1.7f,0xffe0e0,e,e,0);strip(B_,C_,1.7f,0xffe0e0,e,e,0);if(j==N-1)strip(D_,C_,1.7f,0xffe0e0,e,e,0);}
      else{u32 r[3]={0x08020c,0x08020c,0x08020c};float f[3]={.9f*q,0,0},g[3]={.9f*q,.9f*q,0};gx_tri3((V3[]){M0,A,D_},r,f,0);gx_tri3((V3[]){M0,M1,D_},r,g,0);gx_tri3((V3[]){M0,B_,C_},r,f,0);gx_tri3((V3[]){M0,M1,C_},r,g,0);strip(M0,M1,7*q+1,0xff3080,q,q,1);
        for(int z=-1;z<2;z++){V3 o=SP_((a+b)/2,z*.55f),t=o;t.y=(70+26*sinf(j*2.1f+z*1.7f))*q*eout(CLAMP(-l/5.f+.2f,0,1));strip(o,t,15,0x140418,.85f*q,0,0);strip(o,(V3){t.x,t.y*.7f,t.z},4,0xe03080,.7f*q,0,1);}}}}
}
/* 黒い衝撃波: 放つ前は、通る帯を赤く示す。放った後は、進む向きへ張り出した黒い三日月の壁 */
static void gale_draw(void){
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_GALE)continue;const int l=h->wind-h->t;const float s=sinf(h->a),c=cosf(h->a);
    if(l>0){const float pr=MIN(h->t/(float)h->wind,1),a=.14f+.32f*pr+(l<14&&(l&3)>1?.18f:0);for(int j=0;j<20;j++){const float r=j*46.f;V3 p0=vadd(h->p,(V3){s,0,c},r),p1=vadd(h->p,(V3){s,0,c},r+46),w={c*h->w,0,-s*h->w};if(hypotf(p1.x,p1.z)>ROUND+20)break;V3 A=vadd(p0,w,-1),B_=vadd(p0,w,1),C_=vadd(p1,w,1),D_=vadd(p1,w,-1);u32 k[3]={0xff4014,0xff4014,0xff4014};float f[3]={a,a,a};gx_tri3((V3[]){A,B_,C_},k,f,0);gx_tri3((V3[]){A,C_,D_},k,f,0);const float e=l<14?.95f:.6f;strip(A,D_,1.7f,0xffe0e0,e,e,0);strip(B_,C_,1.7f,0xffe0e0,e,e,0);if((j+frameno/3)%4==0){strip(vadd(p0,w,-.3f),p1,1.8f,0xffd0d0,.8f,.8f,0);strip(vadd(p0,w,.3f),p1,1.8f,0xffd0d0,.8f,.8f,0);}}continue;} // 走る向きの矢印
    enum{N=20};const float on=MIN(-l/3.f+.35f,1);
    for(int q=3;q>=0;q--){V3 a0={0},a1={0},a2={0};const float bk=q*17,al=(q?.62f-.13f*q:.97f)*on; // 後ろへ流れる影を先に
      for(int j=0;j<=N;j++){const float u=j*2.f/N-1,e=1-u*u,x=u*h->w*(1+.04f*q),z=-u*u*h->w*.62f-bk,Hh=h->r1*(.16f+.84f*powf(e,.6f))*(1-.13f*q)*(.92f+.10f*sinf(j*2.7f+frameno*.9f+q));V3 g={h->p.x+s*z+c*x,0,h->p.z+c*z-s*x},m=vadd(g,(V3){s,0,c},16*e),t=vadd(g,(V3){s,0,c},-22*e);m.y=Hh*.5f;t.y=Hh;const float f=near_fade(m);
        if(j){const u32 dk=q?0x1a0622:0x05010a,ed=q?0x4a1040:0x240830;float b=al*f;gx_tri3((V3[]){a0,g,m},(u32[]){dk,dk,dk},(float[]){b,b,b},0);gx_tri3((V3[]){a0,m,a1},(u32[]){dk,dk,dk},(float[]){b,b,b},0);gx_tri3((V3[]){a1,m,t},(u32[]){dk,dk,ed},(float[]){b,b,b*.75f},0);gx_tri3((V3[]){a1,t,a2},(u32[]){dk,ed,ed},(float[]){b,b*.75f,b*.75f},0);
          if(!q){strip(a2,t,6,0xff2878,.9f*f*on,.9f*f*on,.5f);strip(a2,t,2,0xffd0e8,f*on,f*on,0);strip(a1,m,2.4f,0x801850,.4f*f*on,.4f*f*on,.4f);strip(a0,g,7,0xff2060,.6f*f*on,.6f*f*on,.6f);}}
        a0=g;a1=m;a2=t;}}
    for(int j=0;j<7;j++){const float u=(j-3)/3.4f,e=1-u*u;V3 g={h->p.x+s*(-u*u*h->w*.62f)+c*u*h->w,0,h->p.z+c*(-u*u*h->w*.62f)-s*u*h->w},t=vadd(g,(V3){s,0,c},-34-20*((j*5)%3));t.y=h->r1*(.5f+.75f*e)+12*sinf(frameno*.8f+j*2);g.y=h->r1*.3f*e;strip(g,t,13,0x0c0212,.9f*on*near_fade(t),0,0);strip(g,vadd(t,(V3){0,1,0},-10),1.6f,0x901c58,.45f*on*near_fade(t),0,.5f);} // 黒い炎の舌
    float x,y,z;V3 m=h->p;m.y=h->r1*.4f;if(proj(m,&x,&y,&z)&&z>30)glow(x,y,h->w*1.3f*cam.f/z*near_fade(m),0x901858,(int)(64*on));}
}
/* 黒い大斧の横薙ぎ: 届く扇を赤く示し、振った後は黒い弧が残る */
static float wrap_(float a){a=fmodf(a,2*PI);return a>PI?a-2*PI:a<-PI?a+2*PI:a;}
static void reap_draw(void){
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_REAP)continue;const int l=h->wind-h->t;enum{N=26};const float sp=80*PI/180,R=h->r1;
    #define RP(a_,r_,y_) (V3){h->p.x+sinf(a_)*(r_),y_,h->p.z+cosf(a_)*(r_)}
    if(l>0){const float pr=MIN(h->t/(float)h->wind,1),a=.16f+.34f*pr+(l<16&&(l&3)>1?.18f:0),e=l<16?.95f:.6f;for(int j=0;j<N;j++){float a0=h->a-sp+2*sp*j/N,a1=h->a-sp+2*sp*(j+1)/N;gx_tri3((V3[]){h->p,RP(a0,R,0),RP(a1,R,0)},(u32[]){0xff4014,0xff4014,0xff4014},(float[]){a*.35f,a,a},0);strip(RP(a0,R,0),RP(a1,R,0),1.8f,0xffe0e0,e,e,0);}
      strip(h->p,RP(h->a-sp,R,0),1.7f,0xffe0e0,e,e,0);strip(h->p,RP(h->a+sp,R,0),1.7f,0xffe0e0,e,e,0);}
  }
  /* 刃の通った跡。刃の向きを毎フレーム覚えておき、黒い弧でつなぐ */
  enum{M=12,K=5};static struct{V3 p;float a,k;}tr[M];static u32 last;
  if(last!=frameno){float k=0;for(int i=0;i<NHZ;i++)if(haz[i].k==HZ_REAP){int l=haz[i].wind-haz[i].t;if(l<4&&l>-15)k=1;}for(int i=M-1;i;i--)tr[i]=tr[i-1];tr[0].p=bb.hand;tr[0].a=atan2f(bb.tip.x-bb.hand.x,bb.tip.z-bb.hand.z);tr[0].k=k;last=frameno;}
  for(int i=0;i<M-1;i++){if(tr[i].k<=0||tr[i+1].k<=0)continue;float da=wrap_(tr[i].a-tr[i+1].a);const float b0=1-i/(M-1.f),b1=1-(i+1)/(M-1.f);
    for(int j=0;j<K;j++){const float t0=j/(float)K,t1=(j+1)/(float)K,a0=tr[i].a-da*t0,a1=tr[i].a-da*t1,q0=b0+(b1-b0)*t0,q1=b0+(b1-b0)*t1;const V3 o=tr[i].p;
      #define AP(a_,r_,y_) (V3){o.x+sinf(a_)*(r_),MAX(o.y*.75f+(y_),1),o.z+cosf(a_)*(r_)}
      V3 A=AP(a0,70+50*(1-q0),0),B_=AP(a1,70+50*(1-q1),0),C_=AP(a1,REAP_R,0),D_=AP(a0,REAP_R,0),Cu=AP(a1,REAP_R-26*q1,34*q1),Du=AP(a0,REAP_R-26*q0,34*q0),Cd=AP(a1,REAP_R-26*q1,-34*q1),Dd=AP(a0,REAP_R-26*q0,-34*q0);const float f=near_fade(C_),f0=q0*f,f1=q1*f;const u32 k=0x05010a,e=0x2a0a34;
      #define QD(p_,q_,r_,s_,cp,cq,ap,aq) do{gx_tri3((V3[]){p_,q_,r_},(u32[]){cp,cp,cq},(float[]){(ap)*f0,(ap)*f1,(aq)*f1},0);gx_tri3((V3[]){p_,r_,s_},(u32[]){cp,cq,cq},(float[]){(ap)*f0,(aq)*f1,(aq)*f0},0);}while(0)
      QD(A,B_,C_,D_,e,k,0,.95f);QD(D_,C_,Cu,Du,k,e,.95f,.5f);QD(D_,C_,Cd,Dd,k,e,.95f,.5f);
      strip(D_,C_,6,0xff2878,.9f*f0,.9f*f1,.5f);strip(D_,C_,1.8f,0xffd0e8,f0,f1,0);strip(Du,Cu,2.4f,0xc02070,.8f*f0,.8f*f1,.6f);strip(Dd,Cd,2.4f,0xc02070,.8f*f0,.8f*f1,.6f);}}
}
/* 縁に立つ燭台。カメラに近いものは描かない */
static void lamps_draw(void){
  if(foe!=FO_GROK||B.phase)return;const float pd=hypotf(bp.p.x-cam.x,bp.p.z-cam.z);for(int i=0;i<8;i++){float a=i*PI/4+PI/8,s=sinf(a),c=cosf(a),R=ROUND+40;V3 o={s*R,0,c*R},t={s*R,88,c*R};float al=CLAMP((hypotf(o.x-cam.x,o.z-cam.z)-pd)/50,0,1);if(al<=0)continue;
    strip(o,t,3.4f,0x18101a,al,al,0);strip(o,t,1.0f,0xc08a3c,al,al,0);strip((V3){o.x-c*13,2,o.z+s*13},(V3){o.x+c*13,2,o.z-s*13},4,0x2a1c22,al,al,0);
    for(int k=-1;k<2;k++){V3 b={t.x+c*k*17,k?80:90,t.z-s*k*17},f={b.x,b.y+11,b.z};if(k){strip((V3){t.x,66,t.z},(V3){b.x,72,b.z},2.4f,0xa87430,al,al,0);strip((V3){b.x,72,b.z},b,2.2f,0xa87430,al,al,0);}strip(b,f,3,0xf0e4cc,al,al,0);float x,y,z,q=1+.16f*sinf(frameno*.31f+i*2+k)*sinf(frameno*.17f+k*3);f.y+=5;if(proj(f,&x,&y,&z)&&z>40){float m=cam.f/z;glow(x,y,34*m*q,0xff8428,(int)(190*al));int g=ga;ga=(int)(256*al);ell(x,y,1.9f*m,4.6f*m*q,0xffb040);ell(x,y+1.2f*m,1.1f*m,2.6f*m*q,0xfff4c8);ga=g;}}}
}
/* ---- GPT の竜と光の刃 ---- */
/* 太さの変わる短い管。竜の手足に使う */
static u32 tube_dk=0x9488d0; /* 陰の色 */
static void tube(V3 a,V3 b,float r0,float r1,float al){V3 d={b.x-a.x,b.y-a.y,b.z-a.z};float l=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z)+1e-3f;d.x/=l;d.y/=l;d.z/=l;V3 s=fabsf(d.y)<.9f?(V3){d.z,0,-d.x}:(V3){1,0,0};l=sqrtf(s.x*s.x+s.y*s.y+s.z*s.z)+1e-3f;s.x/=l;s.y/=l;s.z/=l;V3 u={d.y*s.z-d.z*s.y,d.z*s.x-d.x*s.z,d.x*s.y-d.y*s.x};
  V3 p[7],q[7];u32 c[7];for(int i=0;i<7;i++){float A=i*PI/3,x=cosf(A),y=sinf(A);V3 n={s.x*x+u.x*y,s.y*x+u.y*y,s.z*x+u.z*y};p[i]=(V3){a.x+n.x*r0,a.y+n.y*r0,a.z+n.z*r0};q[i]=(V3){b.x+n.x*r1,b.y+n.y*r1,b.z+n.z*r1};c[i]=mix(tube_dk,0xffffff,(int)(CLAMP(.55f+.5f*n.y,0,1)*256));}
  for(int i=0;i<6;i++){gx_tri3((V3[]){p[i],p[i+1],q[i+1]},(u32[]){c[i],c[i+1],c[i+1]},(float[]){al,al,al},0);gx_tri3((V3[]){p[i],q[i+1],q[i]},(u32[]){c[i],c[i+1],c[i]},(float[]){al,al,al},0);}}
typedef struct{float z;int i;}Zi;static int zcmp(const void*a,const void*b){float p=((const Zi*)a)->z,q=((const Zi*)b)->z;return p<q?1:p>q?-1:0;}
static float d2cam(V3 p){float x=p.x-cam.x,y=p.y-cam.y,z=p.z-cam.z;return x*x+y*y+z*z;}
static V3 vadd(V3 a,V3 b,float k){return(V3){a.x+b.x*k,a.y+b.y*k,a.z+b.z*k};}
static V3 vnrm(V3 a){float l=sqrtf(a.x*a.x+a.y*a.y+a.z*a.z)+1e-4f;return(V3){a.x/l,a.y/l,a.z/l};}
static V3 vcrs(V3 a,V3 b){return(V3){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
#define DHK 1.55f /* 竜の頭の大きさ */
static void dragon_draw(void){
  const Dragon*g=&dragon;if(g->k<=0||foe!=FO_GPT)return;const float al=esm(g->k);enum{R=12};static V3 v[DGN][R],nr[DGN][R],up[DGN],sd[DGN],cn[DGN];static float rd[DGN];
  /* 床の印: 昇ってくる魔法陣と、突っ込んでくる帯 */
  if(g->on&&g->mode==0){float a=CLAMP(g->t/10.f,0,1)*CLAMP((43-g->t)/12.f,0,1);const V3 o=g->s[DGN-1];for(int e=0;e<3;e++){float r=(e==0?52:e==1?44:26);for(int j=0;j<32;j++){float a0=j*PI/16,a1=a0+PI/16;strip((V3){o.x+cosf(a0)*r,1,o.z+sinf(a0)*r},(V3){o.x+cosf(a1)*r,1,o.z+sinf(a1)*r},e?1.4f:2.6f,0x8a6cff,a,a,0);}}
    for(int j=0;j<8;j++){float a0=j*PI/4+frameno*.03f,a1=a0+PI*.75f;strip((V3){o.x+cosf(a0)*44,1,o.z+sinf(a0)*44},(V3){o.x+cosf(a1)*44,1,o.z+sinf(a1)*44},1.4f,0xa890ff,a,a,0);}}
  if(g->on&&(g->mode==2||(g->mode==3&&!g->past))){V3 f=vnrm((V3){bp.p.x-g->p.x,0,bp.p.z-g->p.z}),s={f.z,0,-f.x};float L=hypotf(bp.p.x-g->p.x,bp.p.z-g->p.z)+130,q=g->mode==2?g->t/24.f:1,a=(.18f+.30f*q)*(g->cue&&frameno&2?1.35f:1);const float w=30;for(int j=0;j<12;j++){V3 p0=vadd((V3){g->p.x,0,g->p.z},f,L*j/12),p1=vadd(p0,f,L/12);if(hypotf(p1.x,p1.z)>ROUND+20)continue;V3 A=vadd(p0,s,-w),B_=vadd(p0,s,w),C_=vadd(p1,s,w),D_=vadd(p1,s,-w);u32 c[3]={0xff4014,0xff4014,0xff4014};float f_[3]={a,a,a};gx_tri3((V3[]){A,B_,C_},c,f_,0);gx_tri3((V3[]){A,C_,D_},c,f_,0);strip(A,D_,1.6f,0xffffff,q,q,0);strip(B_,C_,1.6f,0xffffff,q,q,0);}}
  /* 胴の輪切り。くねりは見た目だけに足す */
  for(int i=0;i<DGN;i++){V3 a=g->s[MAX(i-1,0)],b=g->s[MIN(i+1,DGN-1)],t=vnrm((V3){a.x-b.x,a.y-b.y,a.z-b.z});if(fabsf(t.y)>.97f)t=vnrm((V3){t.x+.25f,t.y,t.z});sd[i]=vnrm(vcrs((V3){0,1,0},t));up[i]=vcrs(t,sd[i]);float u=i/(DGN-1.f),q=MIN(i/7.f,1);rd[i]=13.5f*powf(1-u,.60f)*(.74f+.26f*q)+.9f;cn[i]=vadd(vadd(g->s[i],sd[i],7*q*sinf(i*.42f-frameno*.17f)),up[i],3*q*cosf(i*.36f-frameno*.13f));
    for(int j=0;j<R;j++){float A=j*2*PI/R,x=cosf(A),y=sinf(A);nr[i][j]=(V3){sd[i].x*x+up[i].x*y,sd[i].y*x+up[i].y*y,sd[i].z*x+up[i].z*y};v[i][j]=vadd(cn[i],nr[i][j],rd[i]);}}
  for(int i=0;i<DGN;i+=5){float x,y,z;if(proj(cn[i],&x,&y,&z)&&z>30)glow(x,y,rd[i]*4.6f*cam.f/z,0xa890ff,(int)(100*al));} // まわりに滲む光
  Zi o[DGN];for(int i=0;i<DGN;i++)o[i]=(Zi){i?(d2cam(cn[i-1])+d2cam(cn[i]))*.5f:d2cam(vadd(g->s[0],sd[0],0)),i};qsort(o,DGN,sizeof*o,zcmp);
  for(int n=0;n<DGN;n++){int i=o[n].i;if(!i)goto head;if(cn[i].y<-14&&cn[i-1].y<-14)continue;
    {u32 c[2][R];float a_[2][R];for(int e=0;e<2;e++)for(int j=0;j<R;j++){V3 p=v[i-1+e][j],m=nr[i-1+e][j],w=vnrm((V3){cam.x-p.x,cam.y-p.y,cam.z-p.z});float d=m.x*w.x+m.y*w.y+m.z*w.z,f=1-MAX(d,0),sc=((i-1+e)&1)?.10f:0;a_[e][j]=d<-.35f?-1:al*(.90f-.25f*f*f);c[e][j]=mix(0xffffff,0x7a68d8,(int)(CLAMP(f*f*.95f+sc+(m.y<0?-m.y*.30f:0),0,1)*256));}
      for(int j=0;j<R;j++){int k=(j+1)%R;if(a_[0][j]<0||a_[0][k]<0||a_[1][j]<0||a_[1][k]<0)continue;gx_tri3((V3[]){v[i-1][j],v[i-1][k],v[i][k]},(u32[]){c[0][j],c[0][k],c[1][k]},(float[]){a_[0][j],a_[0][k],a_[1][k]},0);gx_tri3((V3[]){v[i-1][j],v[i][k],v[i][j]},(u32[]){c[0][j],c[1][k],c[1][j]},(float[]){a_[0][j],a_[1][k],a_[1][j]},0);}}
    {V3 a=vadd(cn[i-1],up[i-1],rd[i-1]*.8f),b=vadd(cn[i],up[i],rd[i]*.8f),t=vadd(vadd(b,up[i],rd[i]*1.15f+4),vnrm((V3){b.x-a.x,b.y-a.y,b.z-a.z}),9+3*sinf(i*.9f-frameno*.3f));gx_tri3((V3[]){a,b,t},(u32[]){0xb4a4f4,0xb4a4f4,0xffffff},(float[]){.95f*al,.95f*al,.55f*al},0);} // 背びれ
    if(i==9||i==23)for(int k=-1;k<2;k+=2){V3 bk=vnrm((V3){cn[i+1].x-cn[i].x,cn[i+1].y-cn[i].y,cn[i+1].z-cn[i].z}),a=vadd(cn[i],sd[i],k*rd[i]*.7f),e=vadd(vadd(vadd(a,sd[i],k*13),up[i],-7),bk,9+3*sinf(frameno*.17f+k+i)),h=vadd(vadd(vadd(e,sd[i],k*3),up[i],-9),bk,-13);tube(a,e,5.4f,3.6f,al);tube(e,h,3.6f,2.6f,al);for(int j=-1;j<2;j++)strip(h,vadd(vadd(vadd(h,sd[i],j*4.5f+k*1.5f),up[i],-5),bk,-8),1.6f,0xf0ecff,al,al*.8f,0);} // 手足と爪
    if(i==DGN-1)for(int k=-2;k<3;k++){V3 bk=vnrm((V3){cn[i].x-cn[i-2].x,cn[i].y-cn[i-2].y,cn[i].z-cn[i-2].z}),e=vadd(vadd(vadd(cn[i],bk,34-4*abs(k)),up[i],k*7+3*sinf(frameno*.2f+k)),sd[i],4*sinf(frameno*.15f+k*2));strip(cn[i],e,5,0xc8bcff,.8f*al,0,0);} // 尾の房
    continue;
  head:{const V3 F=vnrm((V3){g->s[0].x-g->s[2].x+g->v.x*2,g->s[0].y-g->s[2].y+g->v.y*2,g->s[0].z-g->s[2].z+g->v.z*2}),S=vnrm(vcrs((V3){0,1,0},F)),U=vcrs(F,S);const V3 c0=cn[0];
    #define DW(X_,Y_,Z_) vadd(vadd(vadd(c0,S,(X_)*DHK),U,((Y_)-14)*DHK),F,((Z_)+16)*DHK)
    for(int j=0;j<13;j++){float A=-.5f+j*(PI+1)/12,sw=sinf(frameno*.22f+j*1.3f),l=17+5*(j&1);V3 a=DW(cosf(A)*6.5f,14+sinf(A)*6.5f,-8),b=DW(cosf(A)*(11+2*sw),14+sinf(A)*(11+2*sw)+2,-8-l*.6f),e=DW(cosf(A)*(12+3*sw),14+sinf(A)*(12+3*sw)+3*sw,-10-l*1.35f);strip(a,b,7,0xb8a8fa,.85f*al,.75f*al,0);strip(b,e,5.5f,0xd8ccff,.75f*al,0,0);} // たてがみ
    static V3 p[2600];static u32 co[2600];static float a_[2600];static Zi zo[2600];for(int j=0;j<cvn[2];j++){V3 q=cv[2][j].p,m=cv[2][j].n;p[j]=DW(q.x,q.y,q.z);V3 w=vnrm((V3){cam.x-p[j].x,cam.y-p[j].y,cam.z-p[j].z}),N={S.x*m.x+U.x*m.y+F.x*m.z,S.y*m.x+U.y*m.y+F.y*m.z,S.z*m.x+U.z*m.y+F.z*m.z};float d=N.x*w.x+N.y*w.y+N.z*w.z,f=1-MAX(d,0);a_[j]=d<-.35f?-1:al*.95f;co[j]=mix(0xffffff,0x6c5ad0,(int)(CLAMP(f*f*.95f+(N.y<0?-N.y*.42f:0),0,1)*256));}
    int m=0;for(int j=0;j<cqn[2];j++){const u16*t=cq[2][j];if(a_[t[0]]<0||a_[t[1]]<0||a_[t[2]]<0||a_[t[3]]<0)continue;zo[m++]=(Zi){d2cam(p[t[0]])+d2cam(p[t[2]]),j};}qsort(zo,(size_t)m,sizeof*zo,zcmp);
    for(int j=0;j<m;j++){const u16*t=cq[2][zo[j].i];gx_tri3((V3[]){p[t[0]],p[t[1]],p[t[2]]},(u32[]){co[t[0]],co[t[1]],co[t[2]]},(float[]){a_[t[0]],a_[t[1]],a_[t[2]]},0);gx_tri3((V3[]){p[t[0]],p[t[2]],p[t[3]]},(u32[]){co[t[0]],co[t[2]],co[t[3]]},(float[]){a_[t[0]],a_[t[2]],a_[t[3]]},0);}
    for(int k=-1;k<2;k+=2){V3 a=DW(k*3.2f,13,18);for(int j=1;j<9;j++){float q=j/8.f;V3 b=DW(k*(3.2f+15*q),13+5*sinf(q*4-frameno*.16f)*q+4*q,18-30*q*q);strip(a,b,2.0f*(1-q)+.7f,0xe0d8ff,al,al*(1-q*.6f),0);a=b;}
      V3 e=DW(k*6.0f,17.8f,5.5f);float x,y,z;V3 out=vnrm(vadd(vadd(F,S,k*1.2f),U,.3f));if(out.x*(cam.x-e.x)+out.y*(cam.y-e.y)+out.z*(cam.z-e.z)>0&&proj(e,&x,&y,&z)&&z>30){float q=cam.f/z,hot=g->mode==2||(g->mode==3&&!g->past);glow(x,y,(hot?22:11)*q,hot?0xff3040:0x7c4cff,(int)(300*al));ell(x,y,2.6f*q,1.9f*q,hot?0xff2838:0x5a30e0);ell(x,y,1.1f*q,1.5f*q,0xffffff);}}
  }}
}
static float halo_len(V3 h,V3 d){float a=d.x*d.x+d.z*d.z+1e-5f,b=h.x*d.x+h.z*d.z,c=h.x*h.x+h.z*h.z-(ROUND+50)*(ROUND+50),q=(-b+sqrtf(MAX(b*b-a*c,0)))/a;return MIN(q,HALO_L)*halo.k;}
static float near_fade(V3 p){return CLAMP((sqrtf(d2cam(p))-50)/90,0,1);} /* カメラの目の前では消す */
static void halo_draw(void){
  const Halo*g=&halo;if(g->k<=0||foe!=FO_GPT)return;int l=99,r,c=boss_next(&l,&r);enum{N=26};
  if(c==1&&boss_sw()==S_FALL&&g->hold<=0){float s=sinf(g->a),q=cosf(g->a),pr=CLAMP(1-l/50.f,0,1),a=.16f+.34f*pr+(l<17&&(l&3)>1?.18f:0);V3 o={bb.p.x,0,bb.p.z};for(int j=0;j<24;j++){V3 p0=vadd(o,(V3){s,0,q},j*40.f),p1=vadd(o,(V3){s,0,q},(j+1)*40.f),w={q*HALO_W,0,-s*HALO_W};if(hypotf(p1.x,p1.z)>ROUND+20)break;V3 A=vadd(p0,w,-1),B_=vadd(p0,w,1),C_=vadd(p1,w,1),D_=vadd(p1,w,-1);u32 k[3]={0xff4014,0xff4014,0xff4014};float f[3]={a,a,a};gx_tri3((V3[]){A,B_,C_},k,f,0);gx_tri3((V3[]){A,C_,D_},k,f,0);strip(A,D_,1.7f,0xffffff,.9f,.9f,0);strip(B_,C_,1.7f,0xffffff,.9f,.9f,0);}} // 縦: 落ちる帯
  /* 通った跡 */
  for(int i=0;i+1<g->n;i++){float da=g->tr[i].yaw-g->tr[i+1].yaw;da=fmodf(da,2*PI);da=da>PI?da-2*PI:da<-PI?da+2*PI:da;float de=g->tr[i].el-g->tr[i+1].el;if(fabsf(da)+fabsf(de)<.07f||fabsf(da)>1.2f)continue;const int M=3;float f0=1-i/(HTR-1.f);
    for(int m=0;m<M;m++){V3 d[2],h[2];float L[2];for(int e=0;e<2;e++){float u=(m+e)/(float)M;d[e]=halo_dir(g->tr[i].yaw-da*u,g->tr[i].el-de*u);h[e]=(V3){g->tr[i].h.x+(g->tr[i+1].h.x-g->tr[i].h.x)*u,g->tr[i].h.y+(g->tr[i+1].h.y-g->tr[i].h.y)*u,g->tr[i].h.z+(g->tr[i+1].h.z-g->tr[i].h.z)*u};L[e]=halo_len(h[e],d[e]);}
      for(int j=0;j<14;j++){float u0=j/14.f,u1=(j+1)/14.f;u0*=u0;u1*=u1;V3 a=vadd(h[0],d[0],54+(L[0]-54)*u0),b=vadd(h[0],d[0],54+(L[0]-54)*u1),e=vadd(h[1],d[1],54+(L[1]-54)*u0),f=vadd(h[1],d[1],54+(L[1]-54)*u1);a.y=MAX(a.y,1);b.y=MAX(b.y,1);e.y=MAX(e.y,1);f.y=MAX(f.y,1);float a0=.55f*f0*f0*near_fade(a),a1=.55f*f0*f0*near_fade(b);u32 c0=mix(0x9078f0,0xffffff,(int)(f0*150));gx_tri3((V3[]){a,b,f},(u32[]){c0,c0,c0},(float[]){a0,a1,a1},.35f);gx_tri3((V3[]){a,f,e},(u32[]){c0,c0,c0},(float[]){a0,a1,a0},.35f);}}}
  /* 刃: 紫の滲み、白い芯 */
  {V3 d=halo_dir(g->yaw,g->el);float L=halo_len(bb.hand,d),fl=1+.10f*sinf(frameno*.7f);for(int ps=0;ps<3;ps++){float w=(ps==0?15:ps==1?8.5f:3.6f)*fl*(.4f+.6f*g->k),a=ps==0?.45f:ps==1?.80f:1;u32 k=ps==0?0x7c60f0:ps==1?0xc4b4ff:0xffffff;V3 p=vadd(bb.hand,d,50);for(int j=1;j<=N;j++){float u=j/(float)N;V3 q=vadd(bb.hand,d,50+(L-50)*u);q.y=MAX(q.y,2);float tp=u>.90f?(1-u)*10:1,t0=(u-1.f/N)>.90f?(1-u+1.f/N)*10:1;strip(p,q,w*MAX(tp,.15f),k,a*t0*near_fade(p),a*tp*near_fade(q),0);p=q;}}
    float x,y,z;V3 t=vadd(bb.hand,d,54);if(proj(t,&x,&y,&z)&&z>30)glow(x,y,34*cam.f/z*g->k,0xa080ff,240);}
  /* 縦の刃が落ちた線から立つ光の壁 */
  if(g->lit>0){float q=g->lit/22.f,s=sinf(g->a),c_=cosf(g->a);for(int j=0;j<26;j++){V3 a={bb.p.x+s*(24+j*34),0,bb.p.z+c_*(24+j*34)},b={a.x+s*34,0,a.z+c_*34};if(hypotf(b.x,b.z)>ROUND+20)break;float H0=(120+26*sinf(j*2.1f))*eout(MIN((1-q)*4+.15f,1)),f=near_fade(a);V3 A=a,B_=b;A.y=B_.y=H0;u32 k[3]={0xffffff,0xffffff,0x9c84ff},k2[3]={0xffffff,0x9c84ff,0x9c84ff};gx_tri3((V3[]){a,b,B_},k,(float[]){.85f*q*f,.85f*q*f,0},.2f);gx_tri3((V3[]){a,B_,A},k2,(float[]){.85f*q*f,0,0},.2f);strip(a,b,13*q,0xd8ccff,.8f*q*f,.8f*q*f,0);strip(a,b,5*q,0xffffff,q*f,q*f,0);}}
}
/* ---- 舞台の立体。段階ごとに、縁の外へ並ぶ物が変わる ---- */
/* 先の細くなる n 角の柱。見える面だけを、左上からの光で塗る */
static void prism(V3 o,V3 up_,float h,float r0,float r1,int n,float rot,u32 lit,u32 dk,float al){
  V3 u=vnrm(up_),s=vnrm(vcrs(u,fabsf(u.z)<.9f?(V3){0,0,1}:(V3){1,0,0})),t=vcrs(s,u);V3 p[13],q[13];n=MIN(n,12);for(int i=0;i<=n;i++){float a=rot+i*2*PI/n,x=cosf(a),y=sinf(a);V3 d={s.x*x+t.x*y,s.y*x+t.y*y,s.z*x+t.z*y};p[i]=vadd(o,d,r0);q[i]=vadd(vadd(o,u,h),d,r1);}
  for(int i=0;i<n;i++){float a=rot+(i+.5f)*2*PI/n,x=cosf(a),y=sinf(a);V3 d={s.x*x+t.x*y,s.y*x+t.y*y,s.z*x+t.z*y},m=vadd(o,d,r0);d=vnrm(vadd(d,u,(r0-r1)/h));if(d.x*(cam.x-m.x)+d.y*(cam.y-m.y)+d.z*(cam.z-m.z)<=0)continue;float l=CLAMP(.45f+.40f*(d.x*cam.c*-1+d.z*cam.s)+.25f*d.y,0,1);u32 c=mix(dk,lit,(int)(l*256)),b=mix(c,dk,90);gx_tri3((V3[]){p[i],p[i+1],q[i+1]},(u32[]){b,b,c},(float[]){al,al,al},0);gx_tri3((V3[]){p[i],q[i+1],q[i]},(u32[]){b,c,c},(float[]){al,al,al},0);}
  V3 c=vadd(o,u,h);if(r1>1&&u.x*(cam.x-c.x)+u.y*(cam.y-c.y)+u.z*(cam.z-c.z)>0)for(int i=0;i<n;i++)gx_tri3((V3[]){c,q[i],q[i+1]},(u32[]){lit,lit,lit},(float[]){al,al,al},0);
  if(r0>1&&u.x*(cam.x-o.x)+u.y*(cam.y-o.y)+u.z*(cam.z-o.z)<0)for(int i=0;i<n;i++)gx_tri3((V3[]){o,p[i],p[i+1]},(u32[]){dk,dk,dk},(float[]){al,al,al},0);}
static float hsh(int i){float f=sinf(i*127.1f+11.7f)*43758.5f;return f-floorf(f);}
static void ring3(float R,float cy,V3 n,float rot,u32 c,int tick,float al){V3 s=vnrm(vcrs(n,(V3){.3f,0,1})),t=vcrs(s,n),a={0},b={0};const float pd=hypotf(bp.p.x-cam.x,bp.p.z-cam.z);for(int i=0;i<=72;i++){float A=rot+i*PI/36,x=cosf(A),y=sinf(A);V3 d={s.x*x+t.x*y,s.y*x+t.y*y,s.z*x+t.z*y},p=vadd((V3){0,cy,0},d,R),q=vadd((V3){0,cy,0},d,R-24);float f=al*CLAMP((hypotf(p.x-cam.x,p.z-cam.z)-pd)/80,0,1);
    if(i&&f>0&&p.y>2&&a.y>2){const u32 k3[3]={c,c,c};gx_tri3((V3[]){a,p,q},k3,(float[]){.30f*f,.30f*f,.16f*f},.3f);gx_tri3((V3[]){a,q,b},k3,(float[]){.30f*f,.16f*f,.16f*f},.3f);strip(a,p,11,c,.34f*f,.34f*f,1);strip(a,p,3.2f,mix(c,0xffffff,130),f,f,0);strip(b,q,2,c,.9f*f,.9f*f,0);}if(i%tick==0&&f>0&&p.y>2)strip(p,q,i%(tick*3)?1:2.2f,mix(c,0xffffff,90),f,f,0);a=p;b=q;}}
static void props_draw(void){
  const int ph=B.phase;if(foe==FO_CLAUDE||!ph)return;enum{N=16};Zi o[N];V3 at[N];const float pd=hypotf(bp.p.x-cam.x,bp.p.z-cam.z);float x,y,z;
  if(foe==FO_GEMINI&&ph==1){ring3(610,70,vnrm((V3){.46f,.86f,.22f}),frameno*.0016f,0xffd890,3,1);ring3(660,70,vnrm((V3){-.62f,.70f,.35f}),-frameno*.0012f,0x8ab4ff,3,1);ring3(560,70,vnrm((V3){.10f,.95f,-.42f}),frameno*.0021f,0xc09aff,2,.9f);} // 天球儀の輪
  for(int i=0;i<N;i++){float a=(i+.5f)*2*PI/N+(hsh(i)-.5f)*.16f,R=ROUND+44+(ph==2?90*hsh(i+40):24*(i&1));at[i]=(V3){sinf(a)*R,0,cosf(a)*R};o[i]=(Zi){d2cam(at[i]),i};}qsort(o,N,sizeof*o,zcmp);
  for(int k=0;k<N;k++){const int i=o[k].i;V3 p=at[i];const float al=CLAMP((hypotf(p.x-cam.x,p.z-cam.z)-pd)/50,0,1),h=hsh(i),g=hsh(i+20),bo=sinf(frameno*.018f+i*2.1f);if(al<=0)continue;const V3 up={0,1,0};
    if(foe==FO_GEMINI){if(ph==1){p.y=34+9*bo;float L=26+26*h,r=8+5*g;u32 c=i%3==0?0xffe0a0:i%3==1?0xa8c8ff:0xd0a8ff,d=i%3==0?0x7a4a68:0x2c2c86;prism(p,(V3){0,-1,0},L*.8f,r,.6f,6,frameno*.01f+i,c,d,.92f*al);prism(p,up,L*1.3f,r,.6f,6,-frameno*.01f-i,c,d,.92f*al);if(proj((V3){p.x,p.y+8,p.z},&x,&y,&z)&&z>30)glow(x,y,46*cam.f/z,c,(int)(150*al));}
      else{p.y=-14+34*g+8*bo;V3 u=vnrm((V3){.5f*sinf(i*2.3f+frameno*.004f),1,.5f*cosf(i*1.7f+frameno*.005f)});float r=20+26*h;prism(p,u,5,r*.86f,r,5+i%3,i*1.3f+frameno*.003f,0x7a5cd8,0x1c1048,.95f*al);prism(vadd(p,u,-r*.5f),u,r*.5f,1.2f,r*.84f,5+i%3,i*1.3f+frameno*.003f,0x5a38b0,0x140a34,.95f*al);if(i%3==0)prism(vadd(p,u,5),u,30+30*g,6,.5f,6,i,0xe0a8ff,0x5a2cb0,.95f*al);if(proj(p,&x,&y,&z)&&z>30)glow(x,y,r*1.7f*cam.f/z,0x9040ff,(int)(110*al));}} // 砕けて漂う床の欠片
    else if(foe==FO_GPT){if(ph==1){if(i&1){prism(p,up,7,13,13,8,.4f,0xffffff,0x9cb0d8,al);prism((V3){p.x,7,p.z},up,34,6,5,8,.4f,0xffffff,0x98acd6,al);prism((V3){p.x,41,p.z},up,10,5,14,8,.4f,0xffffff,0x9cb0d8,al);strip((V3){p.x,51,p.z},(V3){p.x,62+5*bo,p.z},8,0xbfe4ff,.7f*al,0,.6f);for(int j=0;j<6;j++){float A=j*PI/3+i,q=fmodf(frameno*.022f+j*.17f,1);V3 a={p.x+cosf(A)*14,51,p.z+sinf(A)*14},b={p.x+cosf(A)*(14+5*q),51-38*q,p.z+sinf(A)*(14+5*q)};strip(a,b,1.4f,0xd8f0ff,.8f*al,.2f*al,.4f);}} // 水盤
        else{prism(p,up,10,20,20,4,.8f,0xffffff,0x90a4d0,al);prism((V3){p.x,10,p.z},up,150,9,8,12,0,0xffffff,0x8ea4d4,al);prism((V3){p.x,160,p.z},up,9,9,18,12,0,0xffffff,0xa08850,al);prism((V3){p.x,10,p.z},up,5,13,11,12,0,0xffe8b0,0xa07c3c,al);}} // 細い柱
      else if(i%3){float Hh=26+120*h*h;V3 u=vnrm((V3){.16f*(g-.5f),1,.16f*(h-.5f)});p.y=-30+5*bo;prism(p,u,24,30,24,8,i,0xf6ecff,0x8a76b0,al);p=vadd(p,u,24);prism(p,u,Hh,15,14,12,i,0xfffaf6,0x9a86c0,al);V3 t=vadd(p,u,Hh);prism(t,vnrm((V3){.4f*(h-.5f),1,.4f*(g-.5f)}),9,14,4+6*g,9,i,0xffffff,0xa892c8,al);} // 雲から突き出た折れ柱
      else{p.y=52+60*g+9*bo;V3 u=vnrm((V3){.5f*sinf(i+frameno*.004f),1,.5f*cosf(i*2+frameno*.005f)});float r=13+13*h;prism(p,u,8,r,r*.9f,6,i,0xfffaf4,0xa08cc6,al);prism(vadd(p,u,-r*1.1f),u,r*1.1f,1.5f,r,6,i,0xe4d4f4,0x7c68a8,al);}} // 浮かぶ岩
    else if(ph==1){if(i&1){for(int j=0;j<3;j++){float A=j*2*PI/3+i;strip((V3){p.x+cosf(A)*15,0,p.z+sinf(A)*15},(V3){p.x-cosf(A)*7,46,p.z-sinf(A)*7},3,0x14141f,al,al,0);}prism((V3){p.x,40,p.z},up,13,9,17,8,.4f,0x4a4c66,0x0c0c16,al);for(int j=0;j<5;j++){float q=1+.30f*sinf(frameno*(.23f+.05f*j)+i*2+j*1.7f);V3 a={p.x+(j-2)*4.5f*cam.c,50,p.z-(j-2)*4.5f*cam.s},b={a.x+3*sinf(frameno*.13f+j),50+(30-6*abs(j-2))*q,a.z};strip(a,b,8,0x3f86ff,.75f*al,0,.7f);strip(a,(V3){(a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2},4.5f,0xd8f0ff,.95f*al,.1f*al,.3f);}if(proj((V3){p.x,64,p.z},&x,&y,&z)&&z>40)glow(x,y,62*cam.f/z,0x3a70ff,(int)(200*al));} // 蒼い炎の篝火
        else{strip(p,(V3){p.x,118,p.z},2.6f,0x20202e,al,al,0);V3 a={p.x,114,p.z};for(int j=0;j<8;j++){float q=(j+1)/8.f,wv=sinf(frameno*.07f+i-q*4)*9*q;V3 b={p.x+cam.c*46*q-cam.s*wv,114-6*q+wv*.4f,p.z-cam.s*46*q-cam.c*wv};float w0=38*(1-(q-.125f)*.35f),w1=38*(1-q*.35f);V3 a2={a.x,a.y-w0,a.z},b2={b.x,b.y-w1,b.z};u32 c=mix(0x6a1028,0x24061a,(int)(CLAMP(.5f+.5f*sinf(frameno*.07f+i-q*4+1),0,1)*256));gx_tri3((V3[]){a,b,b2},(u32[]){c,c,c},(float[]){al,al,al},0);gx_tri3((V3[]){a,b2,a2},(u32[]){c,c,c},(float[]){al,al,al},0);a=b;}}} // 風になびく旗
    else{V3 u=vnrm((V3){.55f*(h-.5f),1,.55f*(g-.5f)});if(i%3){float Hh=62+46*h;V3 s=vnrm(vcrs(u,vnrm((V3){p.x,0,p.z})));p.y=-6;prism(p,u,Hh,6.5f,5.5f,4,i,0x7a2c3c,0x12040c,al);V3 c=vadd(vadd(p,u,Hh*.68f),s,-21);prism(c,s,42,5,5,4,.8f,0x7a2c3c,0x12040c,al);} // 傾いた十字
      else{p.y=-8;for(int j=0;j<5;j++){float A=j*1.2566f+i,L=30+44*hsh(i*5+j);V3 a=p;for(int q=1;q<=5;q++){float f=q/5.f;V3 b={p.x+cosf(A+f*1.1f)*L*.7f*f,-8+L*1.5f*sinf(f*2.3f),p.z+sinf(A+f*1.1f)*L*.7f*f};strip(a,b,5.5f*(1-f*.7f),0x1a0610,al,al,0);strip(a,b,1.2f,0x8a2030,.6f*al,.5f*al,0);V3 m={(a.x+b.x)/2,(a.y+b.y)/2,(a.z+b.z)/2};strip(m,(V3){m.x+cosf(A+q*2)*8,m.y+7,m.z+sinf(A+q*2)*8},1.8f,0x4a101c,al,.2f*al,0);a=b;}}}} // 茨
  }}
/* ---- 竜の左腕 (GPT)。左手から伸びる白いオーラが、前腕、手の甲、4本の爪になる ---- */
static void claw_draw(void){
  const Claw*g=&claw;if(g->k<=0||foe!=FO_GPT)return;const float k=esm(g->k),L=CLAW_L*k*(.34f+.66f*esm(CLAMP((g->k-CLAW_K)/(.85f-CLAW_K),0,1)))/* 構えている間は、手首から先だけの短い鉤爪 */,al=.95f*MIN(g->k*2,1);const V3 h=bb.hand2,d=halo_dir(g->yaw,g->el),s=vnrm(vcrs((V3){0,1,0},d)),u=vcrs(d,s);const int slam=g->s==S_SLAM;V3 A=slam?s:u,N=slam?u:s;const float sw=slam?-1:g->s==S_CLAW?1:-1; // A: 爪の並ぶ向き N: 振る向き
  int l=99,r,c=boss_next(&l,&r);if(c==C3_CLAW&&g->hold<=0){float pr=CLAMP(1-l/50.f,0,1),a=.12f+.30f*pr+(l<17&&(l&3)>1?.16f:0),you=atan2f(bp.p.x-bb.p.x,bp.p.z-bb.p.z),sp=slam?.20f:1.0f;const float R=CLAW_L+8;for(int j=0;j<16;j++){float a0=you-sp+2*sp*j/16,a1=you-sp+2*sp*(j+1)/16;V3 o={bb.p.x,0,bb.p.z},p={o.x+sinf(a0)*R,0,o.z+cosf(a0)*R},q={o.x+sinf(a1)*R,0,o.z+cosf(a1)*R};gx_tri3((V3[]){o,p,q},(u32[]){0xff4014,0xff4014,0xff4014},(float[]){a*.3f,a,a},0);strip(p,q,1.7f,0xffffff,.85f,.85f,0);}} // 届く範囲
  /* 爪が裂いた跡: 4本の白い筋 */
  if(g->hold>0)for(int i=0;i+1<g->n;i++){float da=fmodf(g->tr[i].yaw-g->tr[i+1].yaw,2*PI);da=da>PI?da-2*PI:da<-PI?da+2*PI:da;float de=g->tr[i].el-g->tr[i+1].el,f=1-i/7.f;if(fabsf(da)+fabsf(de)<.05f)continue;for(int m=0;m<3;m++)for(int j=0;j<4;j++){V3 p[2];for(int e=0;e<2;e++){float q=(m+e)/3.f;V3 v=halo_dir(g->tr[i].yaw-da*q,g->tr[i].el-de*q);p[e]=vadd(vadd(g->tr[i].h,v,L*(1.02f-.03f*abs(j*2-3))),A,(j-1.5f)*13*k);p[e].y=MAX(p[e].y,2);}strip(p[0],p[1],8*f+1,0x9a80ff,.6f*f,.6f*f,.6f);strip(p[0],p[1],3*f+.5f,0xffffff,f,f,0);}}
  float x,y,z;for(int j=0;j<5;j++){V3 p=vadd(h,d,L*(.15f+.2f*j));if(proj(p,&x,&y,&z)&&z>30)glow(x,y,(26+7*j)*k*cam.f/z,0xa890ff,(int)(130*al));}
  for(int j=0;j<9;j++){float q=fmodf(frameno*.045f+j*.111f,1),A_=j*2.4f+frameno*.05f,w=(9+8*q)*k;V3 p=vadd(vadd(vadd(h,d,L*.62f*q),s,cosf(A_)*w),u,sinf(A_)*w);strip(p,vadd(p,d,-22*k),4.5f,0xe4dcff,.55f*al*(1-q),0,.4f);} // 立ちのぼるオーラ
  const float cur=g->hold>0?.75f:.35f+.10f*sinf(frameno*.2f);V3 p=h;static const float at_[6]={0,.16f,.32f,.46f,.58f,.68f},rd[6]={4.5f,8.5f,12.5f,10.5f,9,13};for(int j=1;j<5;j++){V3 b=vadd(vadd(vadd(h,d,L*at_[j]),N,-sw*7*sinf(at_[j]*4.6f)*k),N,-sw*rd[j]*.8f*k);gx_tri3((V3[]){vadd(b,d,-9*k),vadd(b,d,9*k),vadd(vadd(b,N,-sw*17*k),d,-15*k)},(u32[]){0xc8bcff,0xc8bcff,0xffffff},(float[]){al,al,al},0);}tube_dk=0xc4b8f6;
  for(int j=1;j<6;j++){V3 q=vadd(vadd(h,d,L*at_[j]),N,-sw*7*sinf(at_[j]*4.6f)*k);tube(p,q,rd[j-1]*k,rd[j]*k,al);p=q;} // 腕と、棘
  tube(p,vadd(p,d,L*.10f),13*k,11*k,al);p=vadd(p,d,L*.06f);
  for(int j=0;j<5;j++){int th=j==4;float o=th?-2.6f:j-1.5f;V3 dr=vnrm(vadd(vadd(d,A,o*(th?.42f:.24f)),N,sw*(th?.5f:0))),b=vadd(p,A,o*7*k),e=vadd(b,dr,(th?15:23)*k),f_=vnrm(vadd(dr,N,sw*cur)),m=vadd(e,f_,(th?9:14)*k),t=vadd(m,vnrm(vadd(f_,N,sw*cur*1.3f)),(th?14:21)*k);tube(b,e,5.6f*k,4.6f*k,al);tube(e,m,4.6f*k,4.0f*k,al);tube(m,t,4.2f*k,.4f*k,1);strip(m,t,2.2f*k,0xffffff,al,al,.3f);}
  tube_dk=0x9488d0;for(int j=0;j<7;j++){V3 a=vadd(h,d,L*j/7),b=vadd(h,d,L*(j+1)/7);strip(a,b,(13+4*j)*k,0xf0eaff,.09f*al,.09f*al,.8f);} // 全体を包む白い光
}
/* ---- 口から撃つ光線 ---- */
static void beam_draw(void){
  if(foe!=FO_GPT)return;float x,y,z;
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_BEAM)continue;int l=h->wind-h->t;V3 d={h->s[1].x-h->s[0].x,0,h->s[1].z-h->s[0].z};float L=hypotf(d.x,d.z)+.01f;d=vnrm(d);const V3 s={d.z,0,-d.x};enum{M=14};float hit=l>0?-1:MIN(-l/(float)BM_T,1),fd=l>-BM_T?1:CLAMP(1+(l+BM_T)/14.f,0,1);
    for(int j=0;j<M;j++){float u0=j/(float)M,u1=(j+1)/(float)M;V3 p0=vadd(h->s[0],d,L*u0),p1=vadd(h->s[0],d,L*u1);if(hypotf(p1.x,p1.z)>ROUND+24&&hypotf(p0.x,p0.z)>ROUND+24)continue;V3 A=vadd(p0,s,-h->w),B_=vadd(p0,s,h->w),C_=vadd(p1,s,h->w),D_=vadd(p1,s,-h->w);
      if(u1>hit){float pr=MIN(h->t/(float)h->wind,1),a=.20f+.34f*pr+(l<14&&(l&3)>1?.16f:0);u32 c[3]={0xff4014,0xff4014,0xff4014};float f[3]={a,a,a};gx_tri3((V3[]){A,B_,C_},c,f,0);gx_tri3((V3[]){A,C_,D_},c,f,0);strip(A,D_,1.7f,0xffffff,.9f,.9f,0);strip(B_,C_,1.7f,0xffffff,.9f,.9f,0);if(l>0&&j%3==(int)(frameno/4%3))strip(vadd(p0,s,-10),p1,1.6f,0xffe0d0,.8f,.8f,0),strip(vadd(p0,s,10),p1,1.6f,0xffe0d0,.8f,.8f,0);} // 帯と、走る向きの矢印
      else{float q=fd*CLAMP(1-(hit-u1)*.55f,0,1),Hh=(46+22*sinf(j*2.1f+i))*q*CLAMP((hit-u0)*6,0,1);V3 a=p0,b=p1;a.y=b.y=Hh;float n=near_fade(p0);gx_tri3((V3[]){p0,p1,b},(u32[]){0xffffff,0xffffff,0x9c84ff},(float[]){.8f*q*n,.8f*q*n,0},.3f);gx_tri3((V3[]){p0,b,a},(u32[]){0xffffff,0x9c84ff,0x9c84ff},(float[]){.8f*q*n,0,0},.3f);strip(p0,p1,20*q,0xb8a4ff,.7f*q*n,.7f*q*n,.3f);strip(p0,p1,7*q,0xffffff,q*n,q*n,0);}}
    V3 m=mouth();if(l>0&&l<=14&&proj(m,&x,&y,&z)&&z>30){float q=1-l/14.f,f=cam.f/z;glow(x,y,(12+26*q)*f,0xa080ff,300);ell(x,y,(2+4.5f*q)*f,(2+4.5f*q)*f,0xffffff);for(int j=0;j<6;j++){float A=j*1.05f+frameno*.3f,R=(1-q)*30*f+6*f;spark(x+cosf(A)*R*.5f,y+sinf(A)*R*.5f,x+cosf(A)*R,y+sinf(A)*R,0xe8e0ff,220);}} // 口に集まる光
    if(l<=0&&l>-BM_T){V3 e=beam_at(h),v={e.x-m.x,e.y-m.y,e.z-m.z};float fl=1+.12f*sinf(frameno*1.3f);for(int ps=0;ps<3;ps++){float w=(ps==0?34:ps==1?20:10)*fl;u32 c=ps==0?0x7c60f0:ps==1?0xc8baff:0xffffff;V3 p=m;for(int j=1;j<=10;j++){V3 q=vadd(m,v,j/10.f);strip(p,q,w*(.45f+.55f*j/10),c,(ps?.95f:.5f)*near_fade(p),(ps?.95f:.5f)*near_fade(q),0);p=q;}}
      if(proj(m,&x,&y,&z)&&z>30)glow(x,y,30*cam.f/z,0xc0a8ff,360);if(proj(e,&x,&y,&z)&&z>30){glow(x,y,74*cam.f/z,0xa890ff,420);ell(x,y,21*cam.f/z*fl,8*cam.f/z*fl,0xffffff);}}
  }}
/* 聖堂に漂う光の粒と、白い羽根 */
static void motes_draw(void){if(foe!=FO_GPT)return;for(int i=0;i<34;i++){float a=i*2.39996f,R=sqrtf((i+.5f)/34)*(ROUND+60),t=frameno*.0022f*(1+.3f*(i%3))+i*.37f,y=230*(1-(t-floorf(t)));V3 p={cosf(a)*R+14*sinf(frameno*.013f+i),y,sinf(a)*R+14*cosf(frameno*.011f+i*2)};float x,Y,z;if(!proj(p,&x,&Y,&z)||z<60)continue;float m=cam.f/z,f=CLAMP(MIN(y,230-y)/30,0,1);if(i%4){dot(x,Y,1.1f*m,0xfffaf0,(int)(200*f));continue;}
    float q=frameno*.03f+i;V3 d={cosf(q)*6,2.4f*sinf(q*1.3f),sinf(q)*6};strip(vadd(p,d,-1),p,.8f,0xffffff,.2f*f,.95f*f,0);strip(p,vadd(p,d,1),1.9f,0xffffff,.95f*f,.1f*f,0);}}
/* ---- クロードの太陽の紋章。光で描かれ、燃え上がり、焦げ跡になる ---- */
static void floor_arc(V3 o,float r,float a0,float a1,int n,float w,u32 c,float al,float add){for(int j=0;j<n;j++){float a=a0+(a1-a0)*j/n,b=a0+(a1-a0)*(j+1)/n;strip((V3){o.x+sinf(a)*r,0,o.z+cosf(a)*r},(V3){o.x+sinf(b)*r,0,o.z+cosf(b)*r},w,c,al,al,add);}}
static void floor_disc(V3 o,float r,int n,u32 c0,u32 c1,float a0,float a1,float add){for(int m=0;m<3;m++)for(int j=0;j<n;j++){float a=2*PI*j/n,b=2*PI*(j+1)/n,u=m/3.f,v=(m+1)/3.f;const u32 cu=mix(c0,c1,(int)(u*256)),cv=mix(c0,c1,(int)(v*256));const float au=a0+(a1-a0)*u,av=a0+(a1-a0)*v;
  #define FP(q,k) (V3){o.x+sinf(q)*r*(k),0,o.z+cosf(q)*r*(k)}
  gx_tri3((V3[]){FP(a,u),FP(a,v),FP(b,v)},(u32[]){cu,cv,cv},(float[]){au,av,av},add);if(m)gx_tri3((V3[]){FP(a,u),FP(b,v),FP(b,u)},(u32[]){cu,cv,cu},(float[]){au,av,au},add);}}
static void sun_draw(void){
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_SUN)continue;const int l=h->wind-h->t,age=-l;const float R=h->r1,pr=MIN(h->t/(float)h->wind,1),hot=l>0?0:CLAMP(1-age/(float)SUN_B,0,1),fd=l>0?1:CLAMP((h->life-h->t)/70.f,0,1);const V3 o=h->p;
    const float dr=l>0?esm(MIN(pr*1.5f,1)):1,spin=h->a+(l>0?(1-dr)*1.6f:0);const u32 c=l>0?0xffc040:mix(0x701a06,0xfff0b8,(int)(256*MIN(hot*1.1f,1)));const float al=l>0?.35f+.6f*pr:(.30f+.70f*MIN(hot*2,1))*fd,ad=l>0?.4f:.7f*MIN(hot*2,1);
    if(l>0){float a=.12f+.34f*pr+(l<18&&(l&3)>1?.16f:0);floor_disc(o,R,40,0xff5a14,0xff3010,a*.7f,a,0);floor_arc(o,R,0,2*PI,48,1.7f,0xffffff,.9f,0);}
    else{floor_disc(o,R*1.04f,40,0x120402,0x240a04,.86f*fd,.62f*fd,0);if(hot>0){float a=MIN(hot*1.5f,1)*(.85f+.15f*sinf(frameno*.4f+i));floor_disc(o,R,40,0xffb030,0xff3c08,.62f*a,.34f*a,.6f);floor_arc(o,R,0,2*PI,48,3,0xffd890,a,.4f);}} // 焦げた床の上で、紋章だけが燃え残る
    floor_arc(o,R*.93f,spin,spin+2*PI*dr,(int)(4+40*dr),1.5f,c,al,ad);floor_arc(o,R*.50f,-spin,-spin-2*PI*dr,(int)(4+32*dr),2.2f,c,al,ad);floor_arc(o,R*.42f,spin,spin+2*PI*dr,(int)(4+28*dr),1.f,c,al,ad);
    for(int j=0;j<16;j++){if(j>=16*dr)break;const float a=spin+j*PI/8,b=(j&1?.70f:.90f)*R,w=j&1?.085f:.13f;const V3 p={o.x+sinf(a-w)*R*.53f,0,o.z+cosf(a-w)*R*.53f},q={o.x+sinf(a+w)*R*.53f,0,o.z+cosf(a+w)*R*.53f},t={o.x+sinf(a+(j&1?-.07f:.05f))*b,0,o.z+cosf(a+(j&1?-.07f:.05f))*b};gx_tri3((V3[]){p,q,t},(u32[]){c,c,c},(float[]){al*.55f,al*.55f,al},ad);strip(p,t,1.2f,c,al,al,ad);strip(q,t,1.2f,c,al,al,ad);} // 長短の光芒
    for(int j=0;j<12;j++){if(j>=12*dr)break;const float a=-spin+j*PI/6;const V3 e={o.x+sinf(a)*R*.38f,0,o.z+cosf(a)*R*.38f},m={o.x+sinf(a+.2f)*R*.20f,0,o.z+cosf(a+.2f)*R*.20f},n={o.x+sinf(a-.2f)*R*.20f,0,o.z+cosf(a-.2f)*R*.20f};strip(m,e,1.1f,c,al,al,ad);strip(n,e,1.1f,c,al,al,ad);}floor_disc(o,R*.15f,16,c,c,al*.8f,al*.8f,ad); // 真ん中は向日葵
    if(l<=0&&age<20){float q=age/20.f,Hh=170*eout(MIN(q*2.2f,1));for(int j=0;j<20;j++){float a=j*PI/10,b=a+PI/10;V3 A={o.x+sinf(a)*R*.96f,0,o.z+cosf(a)*R*.96f},B_={o.x+sinf(b)*R*.96f,0,o.z+cosf(b)*R*.96f},C_=A,D_=B_;C_.y=D_.y=Hh;float f=.42f*(1-q)*near_fade(A);gx_tri3((V3[]){A,B_,D_},(u32[]){0xffa030,0xffa030,0xff4a08},(float[]){f,f,0},.5f);gx_tri3((V3[]){A,D_,C_},(u32[]){0xffa030,0xff4a08,0xff4a08},(float[]){f,0,0},.5f);}} // 点火: 縁から光の壁が立つ
    if(hot>0)for(int j=0;j<18;j++){float a=j*2.39996f+i,r=sqrtf((j+.5f)/18)*R*.94f,k=.5f+.5f*sinf(frameno*(.21f+.013f*j)+j*2.1f);V3 b={o.x+cosf(a)*r,0,o.z+sinf(a)*r},t=b;t.y=(14+40*k)*MIN(hot*1.6f,1);t.x+=4*sinf(frameno*.13f+j);float f=near_fade(b)*MIN(hot*2,1);strip(b,t,8,0xff5a10,.75f*f,0,.5f);strip(b,(V3){t.x,t.y*.6f,t.z},3.4f,0xffe080,.9f*f,0,.5f);} // 炎
  }}
/* ---- 舞い降りる橙の花びらと、連なる爆発 ---- */
static void petal_draw(void){
  static const u32 pc[4]={0xff8418,0xffa838,0xff6610,0xffc660};
  for(int i=0;i<NHZ;i++){const Haz*h=&haz[i];if(h->k!=HZ_PETAL)continue;
    for(int n=0;n<PT_N;n++){if(!petal_ok(h,n))continue;const int l=petal_due(h,n);const V3 o=petal_at(h,n);float x,y,z;if(l<-15)continue;
      if(l>0){const float pr=CLAMP(h->t/(float)h->wind,0,1),lit=l<16?1-l/16.f:0,a=.10f+.26f*pr+.22f*lit;floor_disc(o,PT_R,14,0xff6a18,0xff3a10,a*.6f,a,0);floor_arc(o,PT_R,0,2*PI,16,1.2f,mix(0xffb060,0xffffff,(int)(256*lit)),.35f+.6f*MAX(pr*.6f,lit),0);
        const float dn=1-esm(MIN(h->t/36.f,1));for(int q=0;q<7;q++){const float v=q*2.39996f+n*1.7f,A=v+frameno*(.045f+.006f*q)*(q&1?1:-1),r=(9+3.2f*q)*(1+dn*.9f)*(1-.55f*lit),hy=8+5*(q%4)+4*sinf(frameno*.09f+v)+dn*(80+14*q);const V3 p={o.x+sinf(A)*r,hy,o.z+cosf(A)*r};const float f=A+frameno*.05f,tl=sinf(frameno*.11f+v)*.8f;const V3 d={cosf(f)*7.5f,tl*4,-sinf(f)*7.5f},s={sinf(f)*3.6f,2.4f*cosf(tl),cosf(f)*3.6f};const u32 c=mix(pc[(q+n)&3],0xfff4c0,(int)(220*lit));const float k=MIN(h->t/10.f,1);
          gx_tri3((V3[]){vadd(p,d,-1),vadd(p,s,1),vadd(p,d,1)},(u32[]){c,mix(c,0xffffff,70),c},(float[]){k,k,k},lit*.5f);gx_tri3((V3[]){vadd(p,d,-1),vadd(p,d,1),vadd(p,s,-1)},(u32[]){c,c,mix(c,0x902000,70)},(float[]){k,k,k},lit*.5f);}}
      else{const float q=-l/15.f,e=eout(MIN(q*1.8f,1)),f=(1-q)*(1-q);const V3 m={o.x,16+18*e,o.z};if(q<.6f)floor_disc(o,PT_R*(.6f+.5f*e),14,0xffe090,0xff5a10,.9f*f,.2f*f,.5f);
        for(int j=0;j<10;j++){float A=j*.6283f+n*.9f,el=j&1?.95f:.42f,L=(j&1?30:42)*e,wd=(j&1?9:12)*(1-q*.6f);V3 d={sinf(A)*cosf(el),sinf(el),cosf(A)*cosf(el)},s={cosf(A),0,-sinf(A)};V3 b=vadd(m,d,L*.45f),t=vadd(m,d,L);t.y+=8*q;const u32 c0=0xfff0a0,c1=j&1?0xffa028:0xff7414,c2=0xd82c04;const float g0=f*near_fade(o);
          gx_tri3((V3[]){m,vadd(b,s,-wd),t},(u32[]){c0,c1,c2},(float[]){g0,g0*.95f,g0*.45f},.35f);gx_tri3((V3[]){m,t,vadd(b,s,wd)},(u32[]){c0,c2,c1},(float[]){g0,g0*.45f,g0*.95f},.35f);} // 炎が花の形に開く
        if(proj(m,&x,&y,&z)&&z>30){float g=cam.f/z*near_fade(o);glow(x,y,(34+30*e)*g,0xff6a18,(int)(340*f));if(l>-6)glow(x,y,20*g,0xfff0b0,(int)(360*f));}}}
  }}
/* ---- 刃の帯 ---- */
void ribbon_tick(Body*b,int on,u32 c){int m=0;for(int i=0;i<b->rn;i++){b->ra[i]-=.12f;if(b->ra[i]>0){b->rh[m]=b->rh[i];b->rt[m]=b->rt[i];b->ra[m++]=b->ra[i];}}b->rn=m;if(on&&b->rn<12){b->rh[b->rn]=b->hand;b->rt[b->rn]=b->tip;b->ra[b->rn++]=1;b->rc=c;}}
static V3 crv(const V3*p,int n,int i,float t){V3 a=p[MAX(i-1,0)],b=p[i],c=p[i+1],d=p[MIN(i+2,n-1)];float t2=t*t,t3=t2*t;
  #define CR(f) (.5f*(2*b.f+(c.f-a.f)*t+(2*a.f-5*b.f+4*c.f-d.f)*t2+(3*b.f-a.f-3*c.f+d.f)*t3))
  return(V3){CR(x),MAX(CR(y),1),CR(z)};}
static void band(const V3*h,const V3*t,float a,float b,u32 ca,u32 cb,const float*al,float ka,float kb,float add){V3 p[4];for(int i=0;i<2;i++){p[i*2]=(V3){h[i].x+(t[i].x-h[i].x)*a,h[i].y+(t[i].y-h[i].y)*a,h[i].z+(t[i].z-h[i].z)*a};p[i*2+1]=(V3){h[i].x+(t[i].x-h[i].x)*b,h[i].y+(t[i].y-h[i].y)*b,h[i].z+(t[i].z-h[i].z)*b};}
  V3 q[3]={p[0],p[1],p[3]},r[3]={p[0],p[3],p[2]};gx_tri3(q,(u32[]){ca,cb,cb},(float[]){ka*al[0],kb*al[0],kb*al[1]},add);gx_tri3(r,(u32[]){ca,cb,ca},(float[]){ka*al[0],kb*al[1],ka*al[1]},add);}
void ribbon_draw(Body*b){const int N=8;for(int i=0;i+1<b->rn;i++)for(int k=0;k<N;k++){V3 h[2],t[2];float al[2];for(int j=0;j<2;j++){float u=(k+j)/(float)N;h[j]=crv(b->rh,b->rn,i,u);t[j]=crv(b->rt,b->rn,i,u);float g=(i+u)/(b->rn-1);al[j]=(b->ra[i]+(b->ra[i+1]-b->ra[i])*u)*(.25f+.75f*g);}
  band(h,t,.34f,1.02f,b->rc,b->rc,al,0,.50f,1);band(h,t,.70f,1.03f,b->rc,mix(b->rc,0xffffff,150),al,0,.62f,0);band(h,t,.985f,1.03f,0xffffff,0xffffff,al,.55f,.8f,1);}}
/* GPT の杖の先に伸びる刃を、白いオーラで包む */
static void aura(const Body*b,float u){
  if(u<.04f)return;V3 d={b->tip.x-b->hand.x,b->tip.y-b->hand.y,b->tip.z-b->hand.z};float len=.80f+.46f*u,k0=.76f/len;V3 a={b->hand.x+d.x*k0,b->hand.y+d.y*k0,b->hand.z+d.z*k0},e={b->hand.x+d.x*1.05f,b->hand.y+d.y*1.05f,b->hand.z+d.z*1.05f};
  V3 q={a.x-cam.x,a.y-cam.y,a.z-cam.z},s={d.y*q.z-d.z*q.y,d.z*q.x-d.x*q.z,d.x*q.y-d.y*q.x};float l=sqrtf(s.x*s.x+s.y*s.y+s.z*s.z)+1e-4f,fl=1+.10f*sinf(frameno*.6f);
  for(int k=0;k<2;k++){float w=(k?4.6f:8.5f)*u*fl/l,al=(k?.60f:.34f)*u;V3 m={a.x+(e.x-a.x)*.22f,a.y+(e.y-a.y)*.22f,a.z+(e.z-a.z)*.22f};u32 c=k?0xffffff:0xc8b4ff;
    for(int i=-1;i<2;i+=2){V3 o={m.x+s.x*w*i,m.y+s.y*w*i,m.z+s.z*w*i},t1[3]={a,m,o},t2[3]={m,e,o};gx_tri3(t1,(u32[]){c,c,c},(float[]){al*.7f,al,0},1);gx_tri3(t2,(u32[]){c,c,c},(float[]){al,al*.5f,0},1);}}
  if(frameno%3==0&&!hitstop){float r=rr(0,1);part_w(P_SPARK,(V3){a.x+(e.x-a.x)*r,a.y+(e.y-a.y)*r,a.z+(e.z-a.z)*r},(V3){rr(-.4f,.4f),rr(.1f,.7f),rr(-.4f,.4f)},18,0xf4f0ff,1);}}
/* 橙のオーラの剣。剣の形の光を、ひと回り大きい炎の刃で包む */
static void echo_draw(const Echo*e){
  const int t=e->t;const float k=t<0?0:t<=ECHO_T+3?MIN(.45f+.55f*t/(ECHO_T-6.f),1):MAX(1-(t-ECHO_T-3)/9.f,0);if(k<=0)return;
  for(int j=0;j<2;j++){if(j?e->b.wl<.5f:e->b.wr>.5f)continue;const V3 h=j?e->b.hand2:e->b.hand,p=j?e->b.tip2:e->b.tip,d={p.x-h.x,p.y-h.y,p.z-h.z};float x,y,z;
    for(int q=0;q<4;q++){static const float w[4]={30,19,11,4},a[4]={.30f,.60f,.85f,1},l[4]={1.30f,1.24f,1.18f,1.12f};static const u32 c[4]={0xe03c00,0xff6a10,0xff9a30,0xfff0c8};const float fl=1+.12f*sinf(frameno*.7f+q);V3 m=vadd(h,d,.16f),o=vadd(h,d,.72f),n=vadd(h,d,l[q]);strip(m,o,w[q]*fl*(.6f+.4f*k),c[q],a[q]*k,a[q]*k,.25f);for(int i=0;i<4;i++){float u0=i/4.f,u1=(i+1)/4.f;V3 A={o.x+(n.x-o.x)*u0,o.y+(n.y-o.y)*u0,o.z+(n.z-o.z)*u0},C={o.x+(n.x-o.x)*u1,o.y+(n.y-o.y)*u1,o.z+(n.z-o.z)*u1};strip(A,C,w[q]*fl*(.6f+.4f*k)*(1-u0*.85f),c[q],a[q]*k,a[q]*k,.25f);}}
    V3 g=vadd(h,d,.7f);if(proj(g,&x,&y,&z)&&z>30)glow(x,y,52*cam.f/z,0xff6a10,(int)(150*k));}}
void stage_draw(Body*b2,int show){
  static int d0;if(deflects!=d0){if(deflects>d0){bb.rn=MIN(bb.rn,2);b2->rn=0;}d0=deflects;} // 弾かれた剣の帯は、盥の向こうへ残さない
  static u32 last;float dt=hitstop?0:CLAMP((int)(frameno-last),0,4)/60.f;last=frameno;sized();sp_make();T=&scr;ga=256;shade=0;
  if(gstate==G_TITLE){gx_begin();glBindFramebuffer(GL_FRAMEBUFFER,fbm);glViewport(0,0,rw,rh);title_gl();ui_draw();gx_flush();return;}
  {static int sk=-1;int k=foe==FO_GEMINI?B.phase:foe==FO_GROK?8+B.phase:foe==FO_GPT?16+B.phase:-2;if(k>=0){if(sk!=k){if(foe==FO_GROK)bake(&csp,CFS,4096,1024);else if(foe==FO_GPT){if(!cat_ok){cat_ok=1;cat_make();}bake(&wsp,WFS,4096,1024);}else neb_make();}wph=-1;}else if(wph!=B.phase)wall_make();sk=k;}gx_begin();
  float pa=P.r.fl*.85f,ba=B.r.fl*.85f;u32 bt=0xffffff;if(B.st==BS_ATK&&B.danger>30&&frameno&2){ba=MAX(ba,.38f);bt=0xff3020;}
  ch_pose(0,&bp,&P.r,dt);ch_pose(1,&bb,&B.r,dt);Body p=bp,b=bb;if(hitstop&&frameno&1){if(P.r.fl>.3f)p.p.x+=1.6f;else if(B.r.fl>.3f)b.p.x+=1.6f;}int her=B.blink<=0;
  /* 床への映り込み (半分の細かさ) */
  glBindFramebuffer(GL_FRAMEBUFFER,rfb);glViewport(0,0,rw/2,rh/2);glClearColor(0,0,0,0);glDepthMask(1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);ch_draw(0,&p,CM_REFL,0xffffff,pa);if(her)ch_draw(1,&b,CM_REFL,bt,ba);
  glBindFramebuffer(GL_FRAMEBUFFER,fbm);glViewport(0,0,rw,rh);glClear(GL_DEPTH_BUFFER_BIT);
  glUseProgram(sp);glBindVertexArray(svao);glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);
  const GLint*const US=spu[foe][CLAMP(B.phase,0,2)];
  glUniform4f(US[U_C],cam.x,cam.y,cam.z,0);glUniform4f(US[U_D],cam.s,cam.c,cam.f,cam.hor);glUniform2f(US[U_T],cam.ps,cam.pc);glUniform1f(US[U_GT],frameno*.05f);float sh[8]={bp.p.x,bp.p.z,30*you_sz+bp.p.y*.1f,.62f/(1+bp.p.y*.02f),bb.p.x,bb.p.z,32+bb.p.y*.1f,her?.62f/(1+bb.p.y*.02f):0};glUniform4fv(US[U_A],2,sh);
  for(int i=0;i<2;i++){glActiveTexture(GL_TEXTURE3+i);glBindTexture(GL_TEXTURE_2D,nzt[i]);}glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,neb);glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,rft);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,wall);glDrawArrays(GL_TRIANGLES,0,3);
  ch_draw(0,&p,CM_MAIN,0xffffff,pa);if(her)ch_draw(1,&b,CM_MAIN,bt,ba);
  if(axe.on&&foe==FO_GROK){Body g=bb;g.p=axe.p;g.vyaw=axe.spin;g.spin=0;ch_axe(&g,1,1,0);}if(her&&dark_k>0&&!axe.on)ch_axe(&b,0,1+1.75f*dark_k,(int)(256*MIN(dark_k*1.4f,1)));
  for(int i=0;i<NCL;i++)if(clone[i].on){Clone*c=&clone[i];ch_alt=1+i;ch_pose(1,&c->b,&c->r,dt);if((c->twin||c->wire)&&(c->twin==2||c->t>=8||(c->wire&&!c->left&&c->s==1))&&(c->left||c->t<=c->wind+4))ch_draw(1,&c->b,CM_MAIN,0xc890ff,.13f);else if(c->t<8||c->t>c->wind+2)ch_draw(1,&c->b,CM_GHOST,tone(0xffa040),c->t<8?.25f+c->t*.05f:MAX(.6f-(c->t-c->wind)*.045f,.05f));else ch_draw(1,&c->b,CM_MAIN,tone(0xffb050),.42f);ch_alt=0;}
  for(int i=0;i<NEC;i++)if(echo_[i].on){Echo*e=&echo_[i];ch_alt=1+NCL+i;ch_pose(1,&e->b,&e->r,dt);const int t=e->t;ch_sword(&e->b,t<ECHO_T-8?.30f+.45f*t/(ECHO_T-8):t<=ECHO_T+3?1:MAX(1-(t-ECHO_T-3)/9.f,0));ch_alt=0;}
  if(mist_t>0){float q=mist_t/(float)MIST;V3 sd={cosf(mist.vyaw),0,-sinf(mist.vyaw)};for(int i=-1;i<2;i+=2){Body g=mist;g.p.x+=sd.x*i*(1-q)*34;g.p.z+=sd.z*i*(1-q)*34;g.p.y+=(1-q)*8;ch_draw(1,&g,CM_GHOST,i<0?tone(0xffb050):0xe8e0ff,q*.55f);}} // 斬られた残像が、左右に割れて薄れる
  if(P.st==PS_DODGE&&P.t<13)for(int i=1;i<3;i++){Body g=bp;V3 sd={ax.z,0,-ax.x};g.p.x-=(ax.x*P.vx+sd.x*bp.lat)*i*2.3f;g.p.z-=(ax.z*P.vx+sd.z*bp.lat)*i*2.3f;ch_draw(0,&g,CM_GHOST,0x3c78d0,.34f/i);}
  if(her&&mist_t<=0&&((B.st==BS_ATK&&(fabsf(B.vx)>3.2f||(foe==FO_GEMINI&&fabsf(bb.lat)>3)))||B.slipt>0||(foe==FO_GEMINI&&B.st==BS_IDLE&&hypotf(B.vx,bb.lat)>6)))for(int i=1;i<(foe==FO_GEMINI?3:2);i++){Body g=bb;V3 sd={ax.z,0,-ax.x};float k=i*(foe==FO_GEMINI?1.9f:2.5f);g.p.x-=(ax.x*B.vx+sd.x*bb.lat*(foe!=0))*k;g.p.z-=(ax.z*B.vx+sd.z*bb.lat*(foe!=0))*k;ch_draw(1,&g,CM_GHOST,tone(0xd07830),.26f/i);} // 速く動いた跡。ジェミニは長く残る
  gx_depth(1);float x,y,z;if(her)aura(&bb,ch_aura);if(her&&!show&&foe!=FO_GROK&&proj(foe==FO_GPT?bb.tip:bb.dual?bb.tip2:bb.hand2,&x,&y,&z))glow(x,y,(foe==FO_GEMINI?.6f:1)*(B.st==BS_ATK?40:22)*cam.f/z,tone(0xffa840),B.st==BS_ATK?130:46);
  props_draw();star_floor();sun_draw();petal_draw();slam_draw();reap_draw();gale_draw();beam_draw();axe_draw();lamps_draw();fx_draw(0);shots_draw();haz_draw();star_draw();wire_draw();cats_draw();wind_draw();bats_draw();motes_draw();dragon_draw();halo_draw();claw_draw();ribbon_draw(&bb);ribbon_draw(b2);for(int i=0;i<NCL;i++)if(clone[i].on)ribbon_draw(&clone[i].b);for(int i=0;i<NEC;i++)if(echo_[i].on){ribbon_draw(&echo_[i].b);echo_draw(&echo_[i]);}ribbon_draw(&bp);gx_depth(0);
  if(B.st==BS_ATK&&B.flash>0&&proj(bb.tip,&x,&y,&z)){u32 c=boss_red()?0xff4030:0xffe890;float k=B.flash/8.f,q=22*k+6;glow(x,y,46,c==0xffe890?0xffd040:0xff2818,(int)(420*k));spark(x,y,x-q,y,c,256);spark(x,y,x+q,y,c,256);spark(x,y,x,y-q,c,256);spark(x,y,x,y+q,c,256);}
  if(P.st==PS_KILL&&P.t>=20&&P.t<24)recta(0,0,W,H,0xffffff,130);
  if(B.st==BS_PHASE&&B.t>=140&&B.t<176)recta(0,0,W,H,0xfff0d0,B.t<150?(B.t-140)*25:MAX(256-(B.t-150)*10,0));
  if(!show){hud_draw();fx_draw(1);}ui_draw();gx_flush();
}
void gl_read(u32*o){glBindFramebuffer(GL_READ_FRAMEBUFFER,fbm);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbr);glBlitFramebuffer(0,0,rw,rh,0,0,rw,rh,GL_COLOR_BUFFER_BIT,GL_NEAREST);glBindFramebuffer(GL_READ_FRAMEBUFFER,fbr);glReadPixels(0,0,rw,rh,GL_BGRA,GL_UNSIGNED_BYTE,o);}
/* 窓へ写す。16:9 で収まる大きさが、次の1枚の細かさになる */
void gl_present(int w,int h){
  int ow=MIN(w,h*16/9),oh=ow*9/16;glBindFramebuffer(GL_READ_FRAMEBUFFER,fbm);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,fbr);glBlitFramebuffer(0,0,rw,rh,0,0,rw,rh,GL_COLOR_BUFFER_BIT,GL_NEAREST);glBindFramebuffer(GL_READ_FRAMEBUFFER,fbr);glBindFramebuffer(GL_DRAW_FRAMEBUFFER,0);glClearColor(0,0,0,1);glClear(GL_COLOR_BUFFER_BIT);glBlitFramebuffer(0,0,rw,rh,(w-ow)/2,(h-oh)/2,(w-ow)/2+ow,(h-oh)/2+oh,GL_COLOR_BUFFER_BIT,rw==ow?GL_NEAREST:GL_LINEAR);
  if(ow>=W){rw=MIN(ow,sv.lite?1280:1920);rh=rw*9/16;}}
