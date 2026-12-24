// SuperTuxKart Reimagined (GPLv3+): folhas de relva geradas por codigo
uniform vec3 wind_direction;

layout(location = 0) in vec3 i_position;

#if defined(Converts_10bit_Vector)
layout(location = 1) in vec4 i_normal_orig;
#else
layout(location = 1) in vec4 i_normal;
#endif

layout(location = 2) in vec4 i_color;
// x: altura deste ponto acima da raiz, em metros; y: 0 na raiz, 1 na ponta
layout(location = 3) in vec2 i_uv;

#stk_include "utils/get_world_location.vert"

out vec3 normal;
out vec3 blade_color;
out float level;

void main()
{
#if defined(Converts_10bit_Vector)
    vec4 i_normal = convert10BitVector(i_normal_orig);
#endif
    vec3 pos = i_position;
    // Encolhe com a distancia, para nao surgir de repente
    float dist = length((u_view_matrix * vec4(pos, 1.0)).xyz);
    float shrink = smoothstep(38.0, 60.0, dist);
    pos.y -= i_uv.x * shrink;

    float sway = i_uv.y * i_uv.y * 0.055 * (1.0 - shrink);
    vec3 phase = wind_direction + vec3(pos.x, 0.0, pos.z) * 0.55;
    pos.x += sin(phase.x + phase.z * 0.6) * sway;
    pos.z += cos(phase.z + phase.x * 0.4) * sway * 0.7;

    normal = i_normal.xyz;
    level = i_uv.y;
    blade_color = i_color.zyx;
    gl_Position = u_projection_view_matrix * vec4(pos, 1.0);
}
