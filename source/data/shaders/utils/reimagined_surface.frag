// SuperTuxKart Reimagined (GPLv3+)
// Relevo e detalhe proximo tirados da propria textura do jogo.
// Inclua depois de utils/sp_texture_sampling.frag.

float reimaginedLuma(vec3 c)
{
    return dot(c, vec3(0.299, 0.587, 0.114));
}

// Partes de kart chegam com hue_change negativo e ficam como no original.
bool reimaginedSurface(float hue_change)
{
    return u_reimagined.x > 0.5 && hue_change == 0.0;
}

// Grao fino da textura em uma escala menor. So conta o que ela tem de miudo:
// faixas pintadas e outros desenhos grandes nao podem se repetir no chao.
float reimaginedGrain(vec2 uv, float average)
{
    float fine = reimaginedLuma(sampleTextureLayer0(uv).rgb);
    float wide = reimaginedLuma(texture(tex_layer_0, uv, 3.0).rgb);
    float drawing = abs(wide - average) / average;
    return clamp((fine - wide) / average, -0.3, 0.3)
        * (1.0 - smoothstep(0.12, 0.35, drawing));
}

// So perto da camera, para o chao nao parecer borrado. A cor media nao muda.
vec3 reimaginedDetail(vec3 color, vec2 uv, float dist)
{
    float fade = 1.0 - smoothstep(6.0, 26.0, dist);
    if (fade <= 0.0)
        return color;
    float average =
        max(reimaginedLuma(textureLod(tex_layer_0, uv, 7.0).rgb), 0.01);
    float grain = reimaginedGrain(uv * 4.7 + 0.37, average)
                + reimaginedGrain(uv.yx * 11.3 + 0.11, average) * 0.8;
    return color * (1.0 + grain * fade);
}

// A variacao de brilho da textura vira altura; a normal acompanha a rampa.
vec3 reimaginedRelief(vec3 n, vec3 pos, vec2 uv, float dist)
{
    float fade = 1.0 - smoothstep(18.0, 55.0, dist);
    if (fade <= 0.0)
        return n;
    vec3 dpx = dFdx(pos);
    vec3 dpy = dFdy(pos);
    vec2 dtx = dFdx(uv);
    vec2 dty = dFdy(uv);
    vec3 r1 = cross(dpy, n);
    vec3 r2 = cross(n, dpx);
    float det = dot(dpx, r1);
    if (abs(det) < 1e-9)
        return n;

    // Passo de um texel, ou de um pixel quando a textura esta longe
    vec2 texel = 1.0 / vec2(textureSize(tex_layer_0, 0));
    vec2 e = max(texel * 1.5, abs(dtx) + abs(dty));
    float hu = reimaginedLuma(sampleTextureLayer0(uv + vec2(e.x, 0.0)).rgb)
             - reimaginedLuma(sampleTextureLayer0(uv - vec2(e.x, 0.0)).rgb);
    float hv = reimaginedLuma(sampleTextureLayer0(uv + vec2(0.0, e.y)).rgb)
             - reimaginedLuma(sampleTextureLayer0(uv - vec2(0.0, e.y)).rgb);
    vec2 slope = vec2(hu, hv) / (2.0 * e);
    float hx = dot(slope, dtx);
    float hy = dot(slope, dty);
    vec3 grad = (r1 * hx + r2 * hy) / det * 0.09;
    float len = length(grad);
    grad *= min(len, 0.75) / max(len, 1e-5);
    return normalize(n - grad * fade);
}
