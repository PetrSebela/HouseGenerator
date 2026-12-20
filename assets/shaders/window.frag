#version 460

in struct VertexOut{
    vec3 color;
    vec2 uv;
    vec3 worldPosition;
    vec3 normal;
    vec3 tangent;
    vec3 lightSpacePosition;
} frag;

uniform vec3 camera_pos = vec3(0);

layout(binding=0) uniform samplerCube skybox;

layout(location=0) out vec4 FragColor;
layout(location=1) out vec4 FragNormal;
layout(location=2) out vec4 FragPosition;
layout(location=3) out vec4 PostProcessMask;

// Rewrite of https://bgolus.medium.com/the-best-darn-grid-shader-yet-727f9278b9d8
float grid(vec2 uv, vec2 targetWidth)
{
    vec4 uvDDXY = vec4(dFdx(uv),dFdy(uv));
    vec2 uvDeriv = vec2(length(uvDDXY.xz), length(uvDDXY.yw));
    vec2 drawWidth = clamp(targetWidth, uvDeriv, vec2(0.5,0.5));
    vec2 lineAA = max(uvDeriv, 0.000001) * 1.5;
    vec2 gridUV = abs(fract(uv) * 2.0 - 1.0);

    vec2 grid2 = smoothstep(drawWidth + lineAA, drawWidth - lineAA, gridUV);
    grid2 *= clamp(targetWidth / drawWidth,0,1);
    grid2 = mix(grid2, targetWidth, clamp(uvDeriv * 2.0 - 1.0, 0, 1));
    return mix(grid2.x, 1.0, grid2.y);
}

vec3 RaycastFloor(vec3 point, vec3 direction) {
    float t = dot(-point, vec3(0,1,0)) / dot(vec3(0,1,0), direction);
    return point + t * direction;
}

void main() {
    vec3 view = normalize(frag.worldPosition - camera_pos);
    vec3 reflection = view - 2 * dot(frag.normal, view) * frag.normal;
    vec3 color = texture(skybox, reflection).rgb * 0.5;

    if(reflection.y > 0) {
        FragColor = vec4(color, 1);
    }
    else {
        vec3 hit = RaycastFloor(frag.worldPosition, reflection);
        vec3 baseColor = vec3(210, 200, 200) / 255;

        vec2 majorWidth = vec2(0.0175, 0.0175);
        vec2 majorUV = hit.xz / 10 + vec2(0.5,0.5);
        vec2 minorUV = hit.xz + vec2(0.5,0.5);

        float major = grid(majorUV, majorWidth / 10);
        float minor = grid(minorUV, majorWidth);

        vec3 majorColor = mix(baseColor, vec3(1), major);
        vec3 minorColor = mix(baseColor, vec3(1), minor);

        float centerDistance = distance(hit.xyz, vec3(0,0,0));
        float alpha = 1 - clamp((centerDistance - 100) / 50, 0, 1);

        vec3 grid = max(majorColor, minorColor);

        FragColor = mix(vec4(color,1), vec4(grid * 0.5, 1), alpha);
    }

    FragNormal = vec4(frag.normal, 1);
    FragPosition = vec4(frag.worldPosition, 1);
    PostProcessMask = vec4(1);
}