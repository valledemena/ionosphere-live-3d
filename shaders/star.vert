#version 400 core
layout(location=0) in vec3 aPos;
layout(location=1) in float aMag;
layout(location=2) in vec3 aColor;

uniform mat4 u_view, u_projection;
uniform float u_time;

out float vAlpha;
out vec3 vColor;

void main() {
    // Fondo real: se ignora la traslacion de la camara (solo rotacion) y se
    // empuja al far plane. Antes era una esfera de radio 20 que, al alejar la
    // camara (hasta 200 R_E), quedaba DENTRO de la escena como una bola.
    vec4 vp = u_view * vec4(aPos, 0.0);
    gl_Position = u_projection * vp;
    gl_Position.z = gl_Position.w * 0.9999;
    vAlpha = 0.3 + 0.7 * (1.0 - aMag / 6.0);
    vAlpha *= 0.8 + 0.2 * sin(u_time * 0.5 + aPos.x * 10.0);
    vColor = aColor;
    gl_PointSize = max(1.0, (3.0 - aMag) * 1.5);
}
