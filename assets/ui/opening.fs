#version 330

in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;
uniform sampler2D texture0;
uniform float sceneSeconds;
uniform float menuReveal;
vec2 joint(vec2 p, vec2 pivot, vec2 center, vec2 radius, float angle)
{
    vec2 local=(p-center)/radius;
    float influence=1.0-smoothstep(.32,1.11,dot(local,local));
    vec2 arm=p-pivot;
    float a=angle*influence;
    return vec2(cos(a)*arm.x-sin(a)*arm.y,sin(a)*arm.x+cos(a)*arm.y)-arm;
}

vec2 heroPixels(vec2 p,float t)
{
    vec2 move=vec2(0.0);
    if(p.x<680.0){
        // Bird's wing flexes from its shoulder. The feet and head stay planted.
        float wave=sin(t*5.6)+.25*sin(t*9.3);
        move+=joint(p,vec2(624,802),vec2(598,807),vec2(62,33),.24*wave);
        move+=joint(p,vec2(573,811),vec2(551,811),vec2(29,24),.10*sin(t*4.1+.7));
    }else if(p.x<860.0){
        move+=joint(p,vec2(738,804),vec2(716,801),vec2(55,43),.23*sin(t*5.8+.5));
        move+=joint(p,vec2(785,770),vec2(768,756),vec2(29,37),.12*sin(t*4.8+1.6));
    }else if(p.x<1059.0){
        // Both wings fold toward the thorax, then open a touch further asymmetrically.
        float side=p.x<960.0?-1.0:1.0;
        vec2 at=(p-vec2(960.0+side*47.0,770))/vec2(58,88);
        float mask=(1.0-smoothstep(.48,1.18,dot(at,at)))*smoothstep(12.0,26.0,abs(p.x-960.0));
        float fold=.50+.50*sin(t*5.8+.15*side);
        move.x+=side*(5.5+fold*13.5)*mask;
        move.y+=sin(t*5.8+.3*side)*(p.x-960.0)*.16*mask;
    }else if(p.x<1197.0){
        move+=joint(p,vec2(1121,794),vec2(1097,792),vec2(34,47),.14*sin(t*3.3+.9));
        move+=joint(p,vec2(1107,791),vec2(1159,801),vec2(35,17),.085*sin(t*4.2));
    }else if(p.x<1360.0){
        move+=joint(p,vec2(1262,816),vec2(1233,807),vec2(57,29),.22*sin(t*3.7+1.0));
        move+=joint(p,vec2(1295,772),vec2(1295,747),vec2(39,30),.10*sin(t*2.8+.8));
    }else{
        move+=joint(p,vec2(1414,811),vec2(1381,814),vec2(47,30),.20*sin(t*4.3+.7));
        move+=joint(p,vec2(1445,768),vec2(1443,752),vec2(27,29),.11*sin(t*3.5+2.0));
    }
    return p+move;
}

vec3 lid(vec3 color,vec2 p,vec2 eye,vec2 size,vec3 skin,float t,float delay,float cycle)
{
    float phase=mod(t+delay,cycle);
    float blink=smoothstep(0.0,.075,phase)*(1.0-smoothstep(.10,.192,phase));
    vec2 at=(p-eye)/size;
    float shape=1.0-smoothstep(.77,1.14,dot(at,at));
    float arch=.19*at.x*at.x-.04;
    float shut=1.0-smoothstep(.07,.15,abs(at.y-arch));
    vec3 closed=mix(skin,vec3(.17,.105,.27),shut*.9);
    return mix(color,closed,shape*blink);
}

vec3 heroEyes(vec3 color,vec2 p,float t)
{
    if(p.x<680.0)return lid(color,p,vec2(644,788),vec2(14,18),vec3(.98,.823,.35),t,1.45,3.25);
    if(p.x<860.0)return lid(color,p,vec2(816,787),vec2(17,19),vec3(.995,.79,.42),t,2.70,3.70);
    if(p.x<1059.0)return lid(color,p,vec2(960,747),vec2(10,12),vec3(1.0,.87,.61),t,2.57,4.17);
    if(p.x<1197.0)return lid(color,p,vec2(1157,775),vec2(12,15),vec3(.98,.946,.777),t,2.96,4.54);
    if(p.x<1360.0)return lid(color,p,vec2(1315,789),vec2(15,17),vec3(1.0,.83,.49),t,2.22,4.45);
    return lid(color,p,vec2(1470,787),vec2(14,18),vec3(.56,.85,.61),t,1.81,4.51);
}

float risingTongue(vec2 p,vec2 root,float h,float w,float t,float phase)
{
    float height=h*(.87+.13*sin(t*3.4+phase));
    float y=(root.y-p.y)/height;
    if(y<=0.0||y>=1.0)return 0.0;
    float flow=sin(y*7.7-t*6.1+phase)+.48*sin(y*13.3-t*8.7+phase*.55);
    float curl=w*y*(1.12*flow+.5*sin(phase));
    float width=w*(1.03-.91*y);
    float across=abs(p.x-root.x-curl)/width;
    float edge=1.0-smoothstep(.29,1.0,across);
    return edge*smoothstep(0.0,.18,y)*(1.0-smoothstep(.77,1.0,y));
}

vec3 spectralFlames(vec3 color,vec2 p,float t)
{
    float flame=risingTongue(p,vec2(1039,254),152,27,t,1.24)
               +.84*risingTongue(p,vec2(1027,236),131,16,t,4.38)
               +.85*risingTongue(p,vec2(886,481),139,26,t,2.20)
               +.70*risingTongue(p,vec2(902,479),87,12,t,5.58)
               +.90*risingTongue(p,vec2(1176,498),145,27,t,5.02)
               +.62*risingTongue(p,vec2(1191,493),80,15,t,2.06);
    flame+=.32*risingTongue(p,vec2(1036,239),108,8,t*1.16,3.18);
    flame+=.27*risingTongue(p,vec2(887,470),94,9,t*1.12,4.02);
    flame+=.30*risingTongue(p,vec2(1178,486),99,9,t*1.14,1.04);
    float painted=smoothstep(.15,.43,color.b-color.g)*smoothstep(.27,.59,color.b);
    float flicker=.53+.25*sin(p.y*.065+t*8.7)+.22*sin(p.y*.114+t*10.3);
    return color+flame*(.44+.70*painted)*vec3(.57,.23,.88)
                +painted*flame*flicker*vec3(.33,.15,.42);
}
float ghostOval(vec2 p,vec2 center,vec2 size)
{
    vec2 d=(p-center)/size;
    return 1.0-smoothstep(.72,1.0,dot(d,d));
}

float ghostSilhouette(vec2 p,bool right)
{
    if(right) return max(ghostOval(p,vec2(1648,373),vec2(72,77)),
                         ghostOval(p,vec2(1677,435),vec2(100,59)));
    return max(ghostOval(p,vec2(385,272),vec2(67,75)),
               ghostOval(p,vec2(323,346),vec2(100,67)));
}

float ghostInk(vec3 c)
{
    return smoothstep(.16,.43,c.r)*smoothstep(.13,.36,c.b-c.g);
}

float eclipse(vec2 p,vec2 c,vec2 r)
{
    vec2 q=(p-c)/r;
    return (length(q)-1.0)*min(r.x,r.y);
}

float ribbonDistance(vec2 p,vec2 a,vec2 b,vec2 c,vec2 d,
                     float span,out float progress)
{
    float closest=1e5;
    progress=0.0;
    vec2 previous=a;
    for(int i=1;i<=15;i++){
        float u=float(i)/15.0,v=1.0-u;
        vec2 next=v*v*v*a+3.0*u*v*v*b+3.0*u*u*v*c+u*u*u*d;
        vec2 edge=next-previous;
        float f=clamp(dot(p-previous,edge)/max(dot(edge,edge),.001),0.0,1.0);
        float t=(float(i-1)+f)/15.0;
        float radius=.55+span*pow(1.0-t,.77);
        float rim=length(p-previous-edge*f)-radius;
        if(rim<closest){closest=rim;progress=t;}
        previous=next;
    }
    return closest;
}

vec3 floatingGhost(vec3 color,vec2 p,vec2 art,float t,bool right)
{
    vec2 face=right?vec2(1643,366):vec2(398,252);
    if(abs(p.x-face.x)>162.0||p.y<face.y-70.0||p.y>face.y+181.0)return color;

    // Lift the drawing's old purple ink only inside its original silhouette.
    vec3 paper=texture(texture0,vec2(right?1810.0:202.0,p.y)/art).rgb;
    float old=ghostSilhouette(p,right)*ghostInk(color);
    vec3 backdrop=mix(color,paper,smoothstep(.012,.54,old));

    float tau=6.28318530718;
    float beat=t*tau/6.0+(right?2.2:.38);
    float pulse=sin(beat*2.0+.42);
    float side=right?-1.0:1.0;
    vec2 local=(p-face)*vec2(side,1.0);
    // The head pivots around its neck. Movement grows along the tail, not at the root.
    float twist=.56+.13*sin(beat*2.0)+.062*cos(beat*3.0+.32);
    float co=cos(twist),si=sin(twist);
    vec2 pivot=vec2(-7,22);
    vec2 at=local-pivot;
    vec2 head=vec2(co*at.x+si*at.y,-si*at.x+co*at.y)+pivot;
    head*=vec2(1.0+.04*pulse,1.0-.045*pulse);
    float skull=eclipse(head,vec2(0,-3),vec2(26,37));

    float lengthScale=right?.87:1.0;
    vec2 neck=vec2(-9,17);
    vec2 shoulder=vec2(-87+21*sin(beat*2.0-.62),43);
    vec2 wake=vec2(-103+29*sin(beat*2.0-1.75),(121+12*cos(beat*2.0-.24))*lengthScale);
    vec2 tip=vec2(25,149*lengthScale);
    float along;
    float body=ribbonDistance(local,neck,shoulder,wake,tip,22,along);
    float silhouette=min(skull,body);

    float flicker=.52+.48*sin(20.0*along-beat*4.0);
    float swell=.57+.43*sin(15.0*along-beat*2.0+.41);
    float darkSide=smoothstep(-25.0,14.0,head.x);
    vec3 core=mix(vec3(.49,.23,.82),vec3(.86,.59,1.0),darkSide);
    vec3 vapour=mix(vec3(.34,.15,.64),vec3(.72,.41,.99),.34+.44*flicker);
    vec3 ink=mix(vapour,core,1.0-smoothstep(-1.0,6.0,skull));
    float mask=1.0-smoothstep(-1.1,1.45,silhouette);
    float inner=1.0-smoothstep(1.0,4.3,abs(silhouette));
    ink+=inner*vec3(.077,.035,.096);
    float glow=exp(-max(0.0,silhouette)*.139)*(.035+.058*swell);
    backdrop+=glow*vec3(.63,.29,1.0);

    float blinkPhase=fract((beat+(right?.76:1.72))/tau);
    float shut=smoothstep(.49,.503,blinkPhase)*(1.0-smoothstep(.524,.539,blinkPhase));
    float open=mix(1.0,.17,shut);
    float look=1.3*sin(beat*2.0+.17);
    float eyes=min(eclipse(head,vec2(-9+look,-12),vec2(4.8,7.6*open)),
                   eclipse(head,vec2(9+look,-12.5),vec2(5.2,8.5*open)));
    float breath=.82+.18*sin(beat*2.0+.72);
    float mouth=eclipse(head,vec2(-1,7),vec2(6.9,9.0*breath));
    float faceInk=1.0-smoothstep(-.65,1.11,min(eyes,mouth));
    ink=mix(ink,vec3(.15,.075,.30),faceInk*.96);
    float tailOpacity=.96-.42*smoothstep(.38,1.0,along);
    float opacity=max(tailOpacity,1.0-smoothstep(-3.0,2.0,skull));
    return mix(backdrop,ink,mask*opacity);
}

float energyArc(vec2 p,vec2 start,vec2 bend,vec2 end,float width,float t,float phase)
{
    vec2 low=min(min(start,bend),end)-vec2(width*2.0);
    vec2 high=max(max(start,bend),end)+vec2(width*2.0);
    if(any(lessThan(p,low))||any(greaterThan(p,high)))return 0.0;
    float nearest=1e5;
    float progress=0.0;
    vec2 prev=start;
    for(int i=1;i<=9;i++){
        float u=float(i)/9.0,v=1.0-u;
        vec2 next=v*v*start+2.0*u*v*bend+u*u*end;
        vec2 edge=next-prev,d=p-prev;
        float part=clamp(dot(d,edge)/max(dot(edge,edge),1.0),0.0,1.0);
        float distance=length(d-edge*part);
        if(distance<nearest){nearest=distance;progress=(float(i-1)+part)/9.0;}
        prev=next;
    }
    float flow=.19+.81*pow(.5+.5*sin(progress*14.0-t*(3.9+phase*.23)+phase),2.8);
    float tail=smoothstep(0.0,.17,progress)*(1.0-smoothstep(.81,1.0,progress));
    return tail*flow*(1.0-smoothstep(width*.18,width,nearest));
}

vec3 monsterEnergy(vec3 color,vec2 p,float t)
{
    float arc=0.0;
    arc+=energyArc(p,vec2(325,575),vec2(135,548),vec2(262,495),23.0,t,.4);
    arc+=energyArc(p,vec2(1732,653),vec2(1908,620),vec2(1758,571),24.0,t,1.9);
    arc+=energyArc(p,vec2(379,823),vec2(235,801),vec2(235,712),19.0,t,3.1);
    arc+=energyArc(p,vec2(1722,805),vec2(1780,902),vec2(1612,829),20.0,t,4.7);
    arc+=energyArc(p,vec2(640,524),vec2(599,480),vec2(560,514),17.0,t,2.3);
    arc+=energyArc(p,vec2(1443,538),vec2(1394,483),vec2(1327,537),18.0,t,5.1);
    arc+=energyArc(p,vec2(830,476),vec2(700,450),vec2(705,389),15.0,t,1.2);
    arc+=energyArc(p,vec2(1297,455),vec2(1376,422),vec2(1355,378),16.0,t,3.7);
    arc+=energyArc(p,vec2(815,359),vec2(729,320),vec2(782,271),15.0,t,4.3);
    arc+=energyArc(p,vec2(1208,362),vec2(1132,328),vec2(1215,281),17.0,t,2.7);
    float eyes=max(ghostOval(p,vec2(971,298),vec2(28,16)),
                   ghostOval(p,vec2(1081,301),vec2(28,16)));
    float eyePulse=.51+.30*sin(t*4.8)+.19*sin(t*7.1+.8);
    float glow=arc*(.52+.48*ghostInk(color));
    return color+glow*vec3(.47,.18,.69)+eyes*eyePulse*vec3(.27,.085,.37);
}

vec3 ambientInk(vec2 uv,vec2 artSize,float t)
{
    vec2 p=uv*artSize;
    bool heroes=p.y>693.0&&p.y<843.0&&p.x>538.0&&p.x<1513.0;
    vec2 sampleUv=heroes?heroPixels(p,t)/artSize:uv;
    vec3 color=texture(texture0,clamp(sampleUv,0.0,1.0)).rgb;
    if(heroes)color=heroEyes(color,p,t);
    if(p.y>230.0&&p.y<930.0&&p.x>120.0&&p.x<1930.0)color=monsterEnergy(color,p,t);
    if(p.y>88.0&&p.y<501.0&&p.x>831.0&&p.x<1235.0)
        color=mix(color,spectralFlames(color,p,t),.96+.04*menuReveal);
    return color;
}

void main()
{
    vec2 uv=fragTexCoord;
    vec2 artSize=vec2(textureSize(texture0,0));
    vec2 p=uv*artSize;
    float t=sceneSeconds;
    vec3 color=ambientInk(uv,artSize,t);
    if(p.y>195.0&&p.y<510.0){
        if(p.x>186.0&&p.x<510.0)color=floatingGhost(color,p,artSize,t,false);
        if(p.x>1470.0&&p.x<1820.0)color=floatingGhost(color,p,artSize,t,true);
    }
    float edges=smoothstep(.38,.70,abs(uv.x-.50));
    finalColor=vec4(color*(1.0-.30*edges),1.0)*fragColor;
}
