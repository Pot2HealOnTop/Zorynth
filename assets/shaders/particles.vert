uniform float time;
uniform float lifetime;
uniform float drag;
uniform vec4 color;
uniform vec4 colors[4];
uniform int colorCount;
uniform float jitter;
uniform float jitterFrequency;

const float MillisecondsPerSecond = 1000.0;
const vec3 BirthTimeByteWeights = vec3(65536.0, 256.0, 1.0);
const float TwoPi = 6.2831853;
const float SecondAxisFrequencyRatio = 1.37;

float DecodeBirthTime() {
    vec3 bytes = floor(gl_Color.rgb * 255.0 + 0.5);
    return dot(bytes, BirthTimeByteWeights) / MillisecondsPerSecond;
}

float ComputeTravelTime(float age) {
    if (drag <= 0.0) {
        return age;
    }
    return (1.0 - exp(-drag * age)) / drag;
}

float ParticleSeed(float birthTime) {
    vec2 velocity = gl_MultiTexCoord0.xy;
    return fract(sin(dot(velocity, vec2(12.9898, 78.233)) + birthTime * 7.13) *
                 43758.5453);
}

vec2 ComputeJitter(float age, float seed) {
    if (jitter <= 0.0) {
        return vec2(0.0);
    }
    float phase = age * jitterFrequency * TwoPi + seed * TwoPi;
    return jitter * vec2(sin(phase),
                         cos(phase * SecondAxisFrequencyRatio + seed * 11.0));
}

vec4 ParticleColor() {
    if (colorCount <= 0) {
        return color;
    }
    int index = int(floor(gl_Color.a * 255.0 + 0.5));
    if (index == 1) {
        return colors[1];
    }
    if (index == 2) {
        return colors[2];
    }
    if (index == 3) {
        return colors[3];
    }
    return colors[0];
}

void main() {
    float birthTime = DecodeBirthTime();
    float age = time - birthTime;
    vec2 position = gl_Vertex.xy + gl_MultiTexCoord0.xy * ComputeTravelTime(age) +
                    ComputeJitter(age, ParticleSeed(birthTime));
    gl_Position = gl_ModelViewProjectionMatrix * vec4(position, 0.0, 1.0);
    float remaining = clamp(1.0 - age / lifetime, 0.0, 1.0);
    vec4 particleColor = ParticleColor();
    gl_FrontColor = vec4(particleColor.rgb,
                         particleColor.a * remaining * remaining);
}
