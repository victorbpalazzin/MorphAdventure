#version 330

in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform sampler2D texture0;
uniform float sceneSeconds;
uniform float menuReveal;

float area(vec2 uv, vec2 center, vec2 radius)
{
    vec2 p = (uv - center) / radius;
    return exp(-dot(p, p) * 2.0);
}

void main()
{
    vec2 uv = fragTexCoord;
    float t = sceneSeconds;

    // Use the original artwork as the source for every moving region.
    float crown = area(uv, vec2(.50, .115), vec2(.41, .20));
    float spiritsLeft = area(uv, vec2(.164, .255), vec2(.16, .22));
    float spiritsRight = area(uv, vec2(.82, .342), vec2(.16, .24));
    float tendrils = area(uv, vec2(.116, .476), vec2(.11, .23))
                   + area(uv, vec2(.895, .480), vec2(.11, .23));
    float anchored = smoothstep(.0, .06, uv.y) * (1.0 - smoothstep(.38, .53, uv.y));

    vec2 motion = crown * vec2(sin(t*1.14 + uv.x*14.0), sin(t*1.33 + uv.x*18.0)) * vec2(.010, .006);
    motion += spiritsLeft * vec2(sin(t*1.55 + uv.y*21.0), cos(t*1.12 + uv.y*16.0)) * vec2(.015, .012);
    motion += spiritsRight * vec2(cos(t*1.33 + uv.y*24.0), sin(t*1.46 + uv.y*20.0)) * vec2(.016, .013);
    motion += tendrils * vec2(sin(t*1.29 + uv.y*28.0), cos(t*1.69 + uv.x*19.0)) * vec2(.012, .010);
    vec3 color = texture(texture0, clamp(uv + anchored*motion, 0.0, 1.0)).rgb;

    // Slow violet light follows the painted spirits and the eyes of Grootspectro.
    float spectralInk = smoothstep(.08, .49, color.b-color.g) * smoothstep(.25, .67, color.b);
    float energy = spiritsLeft * (.29+.21*sin(t*2.15))
                 + spiritsRight * (.30+.20*cos(t*1.91))
                 + .28*tendrils*(.66+.34*sin(t*2.4))
                 + .24*crown*(.61+.39*sin(t*1.44));
    color += anchored * spectralInk * energy * vec3(.39, .13, .60);
    float eyes = area(uv, vec2(.478, .192), vec2(.030, .024))
               + area(uv, vec2(.533, .194), vec2(.030, .024));
    float eyePulse = .26 + .15*sin(t*2.62) + .27*menuReveal;
    color += eyes * eyePulse * vec3(.52, .17, .74);

    // Two independently drifting banks of mist sit around the outside of the art.
    float side = smoothstep(.19, .47, abs(uv.x-.50));
    float shape = sin(uv.x*10.0 - t*.9 + sin(uv.y*10.0 + t*.5));
    float upper = uv.y - .32 - .108*shape - .060*sin(uv.x*22.0+t*.62);
    float lower = uv.y - .68 - .091*sin(uv.x*12.0+t*.62) - .045*sin(uv.x*26.0-t*.72);
    float wisps = .50 + .26*sin(uv.x*23.0 - t*1.66 + uv.y*13.0)
                       + .18*cos(uv.x*51.0 + t*1.28 - uv.y*12.0);
    float mist = exp(-upper*upper*58.0) * wisps + .68*exp(-lower*lower*120.0)*(1.0-wisps);
    float edges = smoothstep(.38, .70, abs(uv.x-.50));
    color *= 1.0 - .30*edges;
    color += side*mist * vec3(.16, .045, .262);
    finalColor = vec4(color, 1.0) * fragColor;
}
