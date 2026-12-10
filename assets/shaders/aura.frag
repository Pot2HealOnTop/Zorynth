uniform float time;
uniform vec4 color;
uniform float pulseSpeed;
uniform float noiseAmount;
uniform float cellCount;

const float RingWidth = 0.3;
const float EdgeBumpiness = 0.3;
const float FadeStart = 0.75;

float Hash(vec2 point) {
    return fract(sin(dot(point, vec2(127.1, 311.7))) * 43758.5453);
}

float Noise(vec2 point) {
    vec2 cell = floor(point);
    vec2 offset = fract(point);
    vec2 blend = offset * offset * (3.0 - 2.0 * offset);
    float bottom = mix(Hash(cell), Hash(cell + vec2(1.0, 0.0)), blend.x);
    float top = mix(Hash(cell + vec2(0.0, 1.0)), Hash(cell + vec2(1.0, 1.0)),
                    blend.x);
    return mix(bottom, top, blend.y);
}

void main() {
    vec2 position = (floor(gl_TexCoord[0].xy * cellCount) + 0.5) / cellCount;
    float distanceToCenter = length(position);
    vec2 direction = distanceToCenter > 0.0 ? position / distanceToCenter
                                            : vec2(1.0, 0.0);
    float bump = Noise(direction * 2.5 + vec2(time * 0.4, -time * 0.3));
    float edge = 1.0 - noiseAmount * EdgeBumpiness * bump;
    float progress = distanceToCenter / edge;
    if (progress > 1.0) {
        discard;
    }
    float wave = fract(progress - time * pulseSpeed);
    float ring = smoothstep(0.0, RingWidth, wave) *
                 (1.0 - smoothstep(RingWidth, 2.0 * RingWidth, wave));
    float messiness = Noise(position * 5.0 + vec2(time * 0.8, time * 0.5));
    float fade = 1.0 - smoothstep(FadeStart, 1.0, progress);
    float intensity = 0.35 + 0.65 * ring;
    intensity *= 1.0 - noiseAmount * 0.6 * messiness;
    gl_FragColor = vec4(color.rgb, color.a * intensity * fade);
}
