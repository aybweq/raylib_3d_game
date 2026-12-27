#version 330

in vec3 vertexPosition;
in vec2 vertexTexCoord;
in vec3 vertexNormal;

uniform mat4 mvp;
uniform mat4 matModel;

out vec3 fragPosition;
out vec2 fragTexCoord;
out vec3 fragNormal;

void main()
{
    fragPosition = vec3(matModel * vec4(vertexPosition, 1.0));
    fragTexCoord = vertexTexCoord;

    vec3 n = mat3(transpose(inverse(matModel))) * vertexNormal;
    fragNormal = (length(n) > 0.0001) ? normalize(n) : vec3(0.0, 1.0, 0.0);

    gl_Position = mvp * vec4(vertexPosition, 1.0);
}