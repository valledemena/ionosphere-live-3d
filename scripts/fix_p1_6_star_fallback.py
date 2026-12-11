#!/usr/bin/env python3
# P1-6: fallback star shader espeja shaders/star.vert (30d1b21):
# proyeccion rotation-only al far plane + aColor (location 2).
# Tambien incorpora el clamp de alpha de P1-11 en el fallback.
path = 'src/AppLifecycle.cpp'
d = open(path, 'rb').read()

old_v = (
    '            "#version 400 core\\n"\n'
    '            "layout(location=0) in vec3 aPos;\\n"\n'
    '            "layout(location=1) in float aMag;\\n"\n'
    '            "uniform mat4 u_view, u_projection;\\n"\n'
    '            "uniform float u_time;\\n"\n'
    '            "out float vAlpha;\\n"\n'
    '            "void main(){\\n"\n'
    '            "  gl_Position = u_projection * u_view * vec4(aPos * 20.0, 1.0);\\n"\n'
    '            "  vAlpha = 0.3 + 0.7 * (1.0 - aMag / 6.0);\\n"\n'
    '            "  vAlpha *= 0.8 + 0.2 * sin(u_time * 0.5 + aPos.x * 10.0);\\n"\n'
    '            "  gl_PointSize = max(1.0, (3.0 - aMag) * 1.5);\\n"\n'
    '            "}\\n",'
).encode('utf-8')

new_v = (
    '            // P1-6: MIRRORED de shaders/star.vert (30d1b21): proyeccion\n'
    '            // rotation-only al far plane (la esfera aPos*20 quedaba DENTRO\n'
    '            // de la escena al alejar) + aColor (location 2) para el tinte.\n'
    '            "#version 400 core\\n"\n'
    '            "layout(location=0) in vec3 aPos;\\n"\n'
    '            "layout(location=1) in float aMag;\\n"\n'
    '            "layout(location=2) in vec3 aColor;\\n"\n'
    '            "uniform mat4 u_view, u_projection;\\n"\n'
    '            "uniform float u_time;\\n"\n'
    '            "out float vAlpha;\\n"\n'
    '            "out vec3 vColor;\\n"\n'
    '            "void main(){\\n"\n'
    '            "  vec4 vp = u_view * vec4(aPos, 0.0);\\n"\n'
    '            "  gl_Position = u_projection * vp;\\n"\n'
    '            "  gl_Position.z = gl_Position.w * 0.9999;\\n"\n'
    '            "  vAlpha = 0.3 + 0.7 * (1.0 - aMag / 6.0);\\n"\n'
    '            "  vAlpha = max(vAlpha, 0.0);\\n"\n'
    '            "  vAlpha *= 0.8 + 0.2 * sin(u_time * 0.5 + aPos.x * 10.0);\\n"\n'
    '            "  vColor = aColor;\\n"\n'
    '            "  gl_PointSize = max(1.0, (3.0 - aMag) * 1.5);\\n"\n'
    '            "}\\n",'
).encode('utf-8')

assert d.count(old_v) == 1, ('vert', d.count(old_v))
d = d.replace(old_v, new_v)

old_f = (
    '            "#version 400 core\\n"\n'
    '            "in float vAlpha;\\n"\n'
    '            "out vec4 fragColor;\\n"\n'
    '            "void main(){\\n"\n'
    '            "  vec2 c = gl_PointCoord * 2.0 - 1.0;\\n"\n'
    '            "  float d = dot(c, c);\\n"\n'
    '            "  float a = smoothstep(1.0, 0.0, d) * vAlpha;\\n"\n'
    '            "  fragColor = vec4(1.0, 1.0, 0.95, a);\\n"\n'
    '            "}\\n"'
).encode('utf-8')

new_f = (
    '            "#version 400 core\\n"\n'
    '            "in float vAlpha;\\n"\n'
    '            "in vec3 vColor;\\n"\n'
    '            "out vec4 fragColor;\\n"\n'
    '            "void main(){\\n"\n'
    '            "  vec2 c = gl_PointCoord * 2.0 - 1.0;\\n"\n'
    '            "  float d = dot(c, c);\\n"\n'
    '            "  float a = smoothstep(1.0, 0.0, d) * vAlpha;\\n"\n'
    '            "  fragColor = vec4(vColor, a);\\n"\n'
    '            "}\\n"'
).encode('utf-8')

assert d.count(old_f) == 1, ('frag', d.count(old_f))
d = d.replace(old_f, new_f)

open(path, 'wb').write(d)

d2 = open(path, 'rb').read()
print('mojibake:', b'\xc3\x83' in d2 or b'\xc3\x82' in d2)
print('aColor en fallback:', b'aColor' in d2)
print('aPos*20 viejo:', b'aPos * 20.0' in d2)
print('vColor:', b'vColor' in d2)
