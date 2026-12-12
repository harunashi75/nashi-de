#version 440
// Nashi Flow : le ciel et ses trois nébuleuses, calculés par la carte
// graphique pour chaque pixel. Les étoiles sont dessinées par StarField, et
// NWallpaper.qml en est la version fixe.

layout(location = 0) in vec2 qt_TexCoord0;
layout(location = 0) out vec4 fragColor;

layout(std140, binding = 0) uniform buf {
    mat4 qt_Matrix;
    float qt_Opacity;
    float itemWidth;
    float itemHeight;
    float time;
    float lookX;
    float lookY;
    bool light;
    // Theme.skyColors
    vec4 topColor;
    vec4 bottomColor;
    vec4 cloud0;
    vec4 cloud1;
    vec4 cloud2;
};

vec3 cloud(vec3 color, vec2 p, vec2 centre, float radius, vec3 tone, float strength)
{
    float near = max(0.0, 1.0 - distance(p, centre) / radius);
    // La nuit, la lumière s'ajoute ; sur ciel clair, elle teinte
    return light ? mix(color, tone, near * strength * 1.6) : color + tone * near * strength;
}

void main()
{
    float w = max(itemWidth, 1.0);
    float h = max(itemHeight, 1.0);
    float s = max(w, h);
    vec2 p = qt_TexCoord0 * vec2(w, h);

    vec3 color = mix(topColor.rgb, bottomColor.rgb, qt_TexCoord0.y);
    color = cloud(color, p, vec2(w * 0.22 - lookX * 30.0 + sin(time * 0.07) * 60.0, h * 0.72 - lookY * 20.0),
                  s * 0.38, cloud0.rgb, 0.13);
    color = cloud(color, p, vec2(w * 0.78 - lookX * 45.0, h * 0.28 + cos(time * 0.05) * 50.0 - lookY * 30.0),
                  s * 0.32, cloud1.rgb, 0.10);
    color = cloud(color, p, vec2(w * 0.55 - lookX * 20.0, h * 0.9 - lookY * 14.0), s * 0.30, cloud2.rgb, 0.09);

    // Grain très fin : pas de bandes dans les dégradés sombres
    color += (fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) - 0.5) / 255.0;

    fragColor = vec4(color, 1.0) * qt_Opacity;
}
