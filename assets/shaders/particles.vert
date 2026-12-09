uniform float time;
uniform float lifetime;
uniform float drag;
uniform vec4 color;

const float MillisecondsPerSecond = 1000.0;
const vec3 BirthTimeByteWeights = vec3(65536.0, 256.0, 1.0);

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

void main() {
    float age = time - DecodeBirthTime();
    vec2 position = gl_Vertex.xy + gl_MultiTexCoord0.xy * ComputeTravelTime(age);
    gl_Position = gl_ModelViewProjectionMatrix * vec4(position, 0.0, 1.0);
    float remaining = clamp(1.0 - age / lifetime, 0.0, 1.0);
    gl_FrontColor = vec4(color.rgb, color.a * remaining * remaining);
}
