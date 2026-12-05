#version 330

in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform sampler2D texture0;
uniform float victorySeconds;

float zone(vec2 uv, vec2 center, vec2 radius)
{
    vec2 d=(uv-center)/radius;
    return exp(-2.0*dot(d,d));
}

void main()
{
    vec2 uv=fragTexCoord;
    float t=victorySeconds;
    vec3 base=texture(texture0,uv).rgb;
    float canopy=zone(uv,vec2(.12,.065),vec2(.33,.21))
                +zone(uv,vec2(.94,.09),vec2(.26,.20));
    float leaves=zone(uv,vec2(.045,.78),vec2(.18,.28))
                +zone(uv,vec2(.95,.775),vec2(.21,.27));
    float water=zone(uv,vec2(.16,.74),vec2(.29,.20))
               *smoothstep(.09,.43,base.b-base.r)
               *smoothstep(.30,.60,base.g);
    float edge=smoothstep(.001,.035,uv.x)*(1.0-smoothstep(.967,.999,uv.x))
              *smoothstep(.001,.029,uv.y)*(1.0-smoothstep(.968,.998,uv.y));
    vec2 wind=vec2(sin(t*1.45+uv.y*20.0),cos(t*1.82+uv.x*30.0));
    vec2 drift=edge*(canopy*.0028+leaves*.005)*wind;
    drift.x+=water*.0033*sin(uv.y*106.0-t*4.5);
    vec3 color=texture(texture0,clamp(uv+drift,0.0,1.0)).rgb;
    float ripple=sin(uv.y*173.0+t*3.7+uv.x*31.0);
    color+=water*(.026+.025*ripple)*vec3(.48,.80,1.0);
    float light=zone(uv,vec2(.79,.23),vec2(.34,.48));
    color+=light*(.016+.013*sin(t*1.13))*vec3(1.0,.73,.44);
    finalColor=vec4(color,1.0)*fragColor;
}
