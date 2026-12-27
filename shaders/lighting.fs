#version 330

in vec3 fragPosition;
in vec2 fragTexCoord;
in vec3 fragNormal;

uniform sampler2D texture0;
uniform vec4 colDiffuse;

uniform vec3 lightDir;
uniform vec3 viewPos;

out vec4 finalColor;

void main()
{
    vec4 texelColor = texture(texture0, fragTexCoord);
    vec4 baseColor = texelColor * colDiffuse;

    vec3 N = normalize(fragNormal);
    vec3 L = normalize(lightDir);
    vec3 V = normalize(viewPos - fragPosition);
    vec3 H = normalize(L + V);

    // Top/bottom separation even in shadow
    float hemi = N.y * 0.5 + 0.5;
    vec3 ambient = mix(vec3(0.18), vec3(0.42), hemi);

    // Soft wrapped diffuse so dark facets stay readable
    float diff = max((dot(N, L) + 0.35) / 1.35, 0.0);

    // Metallic specular highlight
    float spec = pow(max(dot(N, H), 0.0), 16.0) * 0.40;

    // Rim light: highlights angled side faces (barrel & cylinder)
    float rim = pow(1.0 - max(dot(N, V), 0.0), 2.5) * 0.25;

    vec3 lit = baseColor.rgb * (ambient + vec3(diff * 0.85)) + vec3(spec + rim);
    finalColor = vec4(lit, baseColor.a);
}