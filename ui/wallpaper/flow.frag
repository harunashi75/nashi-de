#version 440
// Nashi Flow : fond de nuit, quatre rubans doux et une aura qui respire en
// bas, calculés par la carte graphique pour chaque pixel. NWallpaper.qml en
// est la version fixe.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float itemWidth;
    float itemHeight;
    float time;
    bool light;
};

const float PI = 3.14159265358979;

vec3 rgb(int r, int g, int b) { return vec3(r, g, b) / 255.0; }

void main()
{
    bool day = light;
    float w = max(itemWidth, 1.0);
    float h = max(itemHeight, 1.0);
    vec2 p = qt_TexCoord0 * vec2(w, h);
    float strength = day ? 0.85 : 1.0;

    vec3 color = mix(day ? rgb(248, 247, 255) : rgb(8, 7, 13),
                     day ? rgb(236, 232, 251) : rgb(13, 11, 22), qt_TexCoord0.y);

    vec3 ribbons[4] = day
        ? vec3[4](rgb(183, 168, 255), rgb(160, 140, 240), rgb(197, 181, 245), rgb(140, 116, 255))
        : vec3[4](rgb(110, 88, 200), rgb(140, 116, 255), rgb(197, 181, 255), rgb(150, 120, 225));

    for (int i = 0; i < 4; ++i) {
        float n = float(i);
        float phase = time * 0.65 + n * 1.15;
        float base = h * (0.50 + n * 0.125);
        float turn = p.x / w * PI;
        float a = turn * 2.0 + phase;
        float b = turn * 3.2 - phase * 0.7 + n * 0.4;
        float crest = base + h * (0.095 * sin(a) + 0.04 * sin(b));
        float slope = h / w * PI * (0.19 * cos(a) + 0.128 * cos(b));
        float distance = abs(p.y - crest) / sqrt(1.0 + slope * slope);

        // Traîne qui s'efface sous la crête
        float u = clamp((p.y - (base - h * 0.13)) / (h * 0.43), 0.0, 1.0);
        float fade = u < 0.45 ? mix(0.17, 0.07, u / 0.45) : mix(0.07, 0.0, (u - 0.45) / 0.55);
        float inside = clamp(p.y - crest + 0.5, 0.0, 1.0);
        color = mix(color, ribbons[i], fade * strength * inside);

        // Lumière qui glisse le long de la crête
        float shine = 0.5 + 0.32 * sin(time * 0.4 + n * 1.7);
        float x = p.x / w;
        float edge = x < shine ? mix(0.15, 1.0, x / shine)
                               : mix(1.0, 0.15, (x - shine) / (1.0 - shine));
        edge *= strength;
        vec4 strokes = vec4(34.0, 18.0, 8.0, 1.5);
        vec4 alphas = vec4(0.025, 0.04, 0.06, 0.38);
        for (int s = 0; s < 4; ++s) {
            float cover = clamp(strokes[s] * 0.5 - distance + 0.5, 0.0, 1.0);
            color = mix(color, ribbons[i], cover * alphas[s] * edge);
        }
    }

    // Aura en bas, qui respire
    float breath = 0.5 - 0.5 * cos(time * 2.2);
    vec2 radius = vec2(min(1100.0, w * 1.2) * 0.5, h * 0.32) * (1.0 + 0.08 * breath);
    float r = length((p - vec2(w * 0.5, h * 1.06)) / radius);
    float glow = r < 0.55 ? mix(0.34, 0.09, r / 0.55)
                          : mix(0.09, 0.0, clamp((r - 0.55) / 0.45, 0.0, 1.0));
    color = mix(color, day ? rgb(140, 116, 255) : rgb(197, 181, 255),
                glow * (0.8 + 0.2 * breath) * strength);

    // Grain très fin : pas de bandes dans les dégradés sombres
    color += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 255.0;

    fragColor = vec4(color, 1.0) * qt_Opacity;
}
