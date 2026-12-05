uniform sampler2D texture;
uniform sampler2D palette;
uniform vec2 paletteSize;
uniform float paletteRow;

const int MaxColors = 32;

void main() {
    vec4 color = texture2D(texture, gl_TexCoord[0].xy);
    float sourceV = 0.5 / paletteSize.y;
    float targetV = (paletteRow + 0.5) / paletteSize.y;
    for (int index = 0; index < MaxColors; index++) {
        if (float(index) >= paletteSize.x) {
            break;
        }
        float u = (float(index) + 0.5) / paletteSize.x;
        vec4 source = texture2D(palette, vec2(u, sourceV));
        if (color.a > 0.0 && distance(color.rgb, source.rgb) < 0.01) {
            color = vec4(texture2D(palette, vec2(u, targetV)).rgb, color.a);
            break;
        }
    }
    gl_FragColor = color * gl_Color;
}
