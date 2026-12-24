// SuperTuxKart Reimagined (GPLv3+): folhas de relva geradas por codigo
in vec3 normal;
in vec3 blade_color;
in float level;

layout(location = 0) out vec4 o_diffuse_color;
layout(location = 1) out vec4 o_normal_color;

#stk_include "utils/encode_normal.frag"

void main(void)
{
    // A raiz fica na sombra das folhas vizinhas
    float shade = mix(0.62, 1.22, level);
#if defined(Advanced_Lighting_Enabled)
    // A cor do vertice ja chega linear (SPMeshBuffer::uploadGLMesh)
    o_diffuse_color = vec4(blade_color * shade, 0.0);
    o_normal_color.xy = EncodeNormal(normalize(normal));
    o_normal_color.zw = vec2(0.0);
#else
    o_diffuse_color = vec4(blade_color * shade, 1.0);
#endif
}
