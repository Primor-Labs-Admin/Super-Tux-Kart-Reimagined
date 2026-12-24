uniform sampler2D tex;
uniform float vignette_weight;

out vec4 FragColor;

#stk_include "utils/getCIEXYZ.frag"
#stk_include "utils/getRGBfromCIEXxy.frag"

// Uncharted2 tonemap with Auria's custom coefficients
vec3 toneMap(vec3 c)
{
    return (c * (6.9 * c + .5)) / (c * (5.2 * c + 1.7) + 0.06);
}

// SuperTuxKart Reimagined: sharper edges, softer contrast curve and livelier
// (never oversaturated) colours on top of the original curve.
vec3 reimaginedGrade(vec2 uv, vec3 center)
{
    vec2 px = 1.0 / u_screen;
    vec3 n = toneMap(texture(tex, uv + vec2(0.0, px.y)).rgb);
    vec3 s = toneMap(texture(tex, uv - vec2(0.0, px.y)).rgb);
    vec3 e = toneMap(texture(tex, uv + vec2(px.x, 0.0)).rgb);
    vec3 w = toneMap(texture(tex, uv - vec2(px.x, 0.0)).rgb);
    vec3 lo = min(center, min(min(n, s), min(e, w)));
    vec3 hi = max(center, max(max(n, s), max(e, w)));
    vec3 c = center + (center - (n + s + e + w) * 0.25) * 0.65;
    c = clamp(c, lo - 0.02, hi + 0.02);

    c = clamp(c, 0.0, 1.0);
    c = mix(c, c * c * (3.0 - 2.0 * c), 0.14);
    float luma = dot(c, vec3(0.2126, 0.7152, 0.0722));
    float saturation = max(c.r, max(c.g, c.b)) - min(c.r, min(c.g, c.b));
    return max(mix(vec3(luma), c, 1.0 + 0.16 * (1.0 - saturation)), 0.0);
}

void main()
{
    vec2 uv = gl_FragCoord.xy / u_screen;
    vec4 col = texture(tex, uv);

    vec3 perChannel = toneMap(col.rgb);
    if (u_reimagined.x > 0.5)
        perChannel = reimaginedGrade(uv, perChannel);
    vec2 inside = uv - 0.5;
    float vignette = 1. - dot(inside, inside) * vignette_weight;
    vignette = clamp(pow(vignette, 0.8), 0., 1.);

    FragColor = vec4(perChannel * vignette, col.a);
}
