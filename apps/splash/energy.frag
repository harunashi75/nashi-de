#version 440

// Le souffle d'Airi : trois rubans de filaments qui ondulent et respirent,
// des liserés qui tournent, un voile de points et deux étincelles. Les
// couleurs viennent d'elle : lavande (l'accent choisi), violet (son corps),
// cyan (ses yeux). La boucle est sans couture : chaque onde fait un nombre
// entier de tours par boucle.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float time;     // 0 à 1 : une boucle
    float turn;     // 0 à 1 : un tour des étincelles
    float mode;     // 0 : tout ; 1 : l'anneau seul ; 2 : une étincelle seule
    float pixel;    // taille d'un pixel, l'image allant de -1 à 1
    vec4 accent;
    vec4 deep;
    vec4 spark;
};

const float TAU = 6.28318530718;

float wave(float a, float count, float amplitude, float turns, float offset)
{
    return amplitude * sin(count * a + TAU * turns * time + count + offset);
}

// Distance en pixels entre le point et un rayon
float away(float r, float radius)
{
    return abs(r - radius) / pixel;
}

vec3 ribbon(float r, float a, float base, vec3 color, vec4 waves, float spread, float twist, float turns)
{
    float light = 0.0;
    float breath = 1.0 + 0.022 * sin(TAU * time);
    for (int i = 0; i < 14; ++i) {
        float side = float(i) / 13.0 * 2.0 - 1.0;
        float radius = base
            + wave(a, waves.x, waves.y, turns, side * 0.55)
            + wave(a, waves.z, waves.w, -turns, side * 0.55)
            + side * spread * sin(twist * a + TAU * turns * time + side);
        float d = away(r, radius * breath);
        light += 0.34 * exp(-d * d * 1.1) + 0.022 / (1.0 + d * d * 0.05);
    }
    return color * light;
}

// Deux arcs vifs opposés, qui font un demi-tour par boucle
vec3 edge(float r, float a, float base, vec3 color, vec4 waves, float turns, float start)
{
    float head = TAU * (start + turns * time * 0.5);
    float along = pow(max(0.0, cos(2.0 * (a - head))), 3.0);
    float breath = 1.0 + 0.022 * sin(TAU * time);
    float radius = (base + wave(a, waves.x, waves.y, turns, 0.0) + wave(a, waves.z, waves.w, -turns, 0.0)) * breath;
    float d = away(r, radius);
    float width = 0.8 + 1.8 * along;
    return color * along * (exp(-d * d / (width * width)) + 0.28 / (1.0 + d * d * 0.02));
}

// Une étincelle : un cœur blanc, un halo et une traînée
vec3 glint(vec2 offset, float strength)
{
    vec2 q = offset / pixel;
    float d2 = dot(q, q);
    float c = cos(-0.35), s = sin(-0.35);
    vec2 t = vec2(c * q.x - s * q.y, s * q.x + c * q.y);
    float streak = exp(-t.y * t.y * 0.6) * exp(-abs(t.x) / 34.0);
    float halo = 0.45 * exp(-d2 / 420.0) + 0.14 * exp(-d2 / 2600.0);
    return (vec3(1.0) * exp(-d2 / 14.0) * 1.4 + spark.rgb * (halo + 0.7 * streak)) * strength;
}

void main()
{
    vec2 p = qt_TexCoord0 * 2.0 - 1.0;
    float r = length(p);
    float a = atan(p.y, p.x);
    vec3 light = vec3(0.0);

    if (mode > 1.5) {
        light = glint(p, 1.0);
    } else {
        light += ribbon(r, a, 0.615, mix(deep.rgb, vec3(0.9, 0.3, 1.0), 0.45),
                        vec4(5.0, 0.033, 8.0, 0.015), 0.055, 7.0, 1.0) * 0.85;
        light += ribbon(r, a, 0.690, accent.rgb * 0.75 + deep.rgb * 0.25,
                        vec4(6.0, 0.037, 3.0, 0.022), 0.070, 9.0, -1.0) * 0.8;
        light += ribbon(r, a, 0.765, mix(deep.rgb, vec3(0.2, 0.55, 1.0), 0.6),
                        vec4(4.0, 0.040, 9.0, 0.015), 0.062, 6.0, -1.0) * 0.85;

        light += edge(r, a, 0.590, mix(accent.rgb, vec3(0.95, 0.35, 1.0), 0.6), vec4(5.0, 0.037, 8.0, 0.015), 1.0, 0.30) * 0.8;
        light += edge(r, a, 0.655, vec3(0.92, 0.94, 1.0), vec4(6.0, 0.037, 3.0, 0.022), -1.0, 0.08) * 0.75;
        light += edge(r, a, 0.800, spark.rgb, vec4(4.0, 0.044, 9.0, 0.015), 1.0, 0.55) * 0.8;

        // Le voile de points
        float step = TAU / 150.0;
        for (int row = 0; row < 4; ++row) {
            float shift = 0.5 * float(row);
            float at = (floor(a / step - shift) + 0.5 + shift) * step;
            float radius = (0.820 + 0.034 * float(row)
                + wave(at, 4.0, 0.033, 1.0, shift) + wave(at, 7.0, 0.014, -1.0, shift))
                * (1.0 + 0.022 * sin(TAU * time));
            float d = length(p - radius * vec2(cos(at), sin(at))) / pixel;
            light += mix(deep.rgb, spark.rgb, 0.35) * smoothstep(1.9, 0.5, d) * (0.75 - 0.16 * float(row));
        }

        if (mode < 0.5) {
            // La lueur à l'intérieur, et les étincelles en sens contraires
            light += deep.rgb * (0.16 * smoothstep(0.66, 0.0, r)
                + 0.17 * smoothstep(0.25, 0.6, r) * smoothstep(0.70, 0.58, r));
            float first = TAU * turn - 1.4;
            float second = 1.25 - TAU * turn;
            light += glint(p - 0.70 * vec2(cos(first), sin(first)), 0.85);
            light += glint(p - 0.66 * vec2(cos(second), sin(second)), 0.7);
        }
    }

    // Les lumières s'additionnent sans jamais brûler ; le bord reste net
    vec3 color = (1.0 - exp(-light * 1.25)) * smoothstep(1.0, 0.84, max(abs(p.x), abs(p.y)));
    float alpha = max(color.r, max(color.g, color.b));
    fragColor = vec4(color, alpha) * qt_Opacity;
}
