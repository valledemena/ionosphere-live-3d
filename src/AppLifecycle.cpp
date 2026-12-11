// IMP-4b: ciclo de vida GL/ventana de App (init/shutdown), extraido de App.cpp.
#include "AppImpl.h"

// Aplica los flags de settings a las capas (visibilidad, opacidad, modos).
// Idempotente: lo usan el arranque tras loadSettings y el tour v2 al entrar
// en cada parada (los flags cambian sin pasar por la UI).
void App::syncLayerFlags() {
    impl->tecLayer.setVisible(impl->tecVisible);
    impl->tecLayer.setOpacity(impl->tecOpacity);
    applyAltitudes();
    impl->shellLayer.setOpacity(impl->shellOpacity);
    impl->shellLayer.setVisible(impl->outerShell);
    {
        static const char* autoCM[4] = { "viridis", "inferno", "plasma", "turbo" };
        impl->shellLayer.setColormap(autoCM[impl->shellColormap & 3]);
    }    impl->ionosondeLayer.setVisible(impl->giroStationsVisible);
    impl->ionosondeLayer.setMode(impl->giroMode);
    impl->ionosondeLayer.setPointSize(impl->giroPointSize);
    impl->solarWindLayer.setVisible(impl->swArrowsVisible);
    impl->solarWindLayer.setArrowScale(impl->swArrowScale);
    impl->faradayLayer.setVisible(impl->faradayVisible);
    impl->faradayLayer.setScale(impl->faradayScale);
    impl->auroraLayer.setVisible(impl->auroraVisible);
    impl->auroraCurtains.setVisible(impl->auroraCurtainsEnabled);
    impl->auroraLayer.setOpacity(impl->aurOpacity);
    impl->volumeLayer.setVisible(impl->volumeVisible);
    impl->volumeLayer.setOpacityScale(impl->volumeOpacity);
    impl->volumeLayer.setColorMode(impl->volumeMode);
    impl->volumeLayer.setIsoBands(impl->isoBands);
    impl->volumeLayer.setExplode(impl->explodeFactor);
    impl->refShells.setExplode(impl->explodeFactor);
    impl->peakShell.setVisible(impl->peakShellVisible);
    impl->tecColShell.setVisible(impl->tecColVisible);
    impl->sliceLayer.setVisible(impl->sliceOn);
    impl->refShells.setVisible(impl->refShellsVisible);
    impl->geospace.setDstRingVisible(impl->dstRingVisible);
    impl->geospace.setElectrojetVisible(impl->electrojetVisible);
    impl->geospace.setGreylineVisible(impl->greylineVisible);
    impl->magnetosphere.setVisible(impl->magnetosphereVisible);
    impl->swRiver.setVisible(impl->swRiverVisible);
    impl->vanAllen.setVisible(impl->vanAllenVisible);
    impl->westFord.setVisible(impl->westFordVisible);
    impl->wsprArcs.setVisible(impl->wsprVisible);
    impl->cme.setVisible(impl->cmeVisible);
    impl->whistlers.setVisible(impl->whistlerVisible);
    impl->satLayer.setVisible(impl->satVisible);
    applyColorLayer();
    applyRelief();
    applyAltitudes();
    impl->volumeLayer.setExplode(impl->explodeFactor);
    impl->refShells.setExplode(impl->explodeFactor);

}

bool App::init(int width, int height, const char* title) {
    // PRIMERA instrucction del arranque (cache configurable, Paths.h): los
    // adaptadores restauran ficheros de cache en sus init() y mas abajo se
    // crean todos los hilos (histPreload/catalogPreload/irtamBackfill y
    // fetchThread) — ninguno debe correr con otra raiz que la configurada.
    applyCacheDirectory();

    winW = width;
    winH = height;

    if (!glfwInit()) {
        fprintf(stderr, "GLFW init failed\n");
        return false;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // (M0/R6) GLFW_SAMPLES eliminado: el backbuffer por defecto no importa
    // (composite = quad fullscreen; ImGui hace su propio AA). El MSAA real
    // vive desde M1 en el sceneFBO (textura multisample + resolve por blit);
    // el glEnable(GL_MULTISAMPLE) de abajo es su interruptor global.

    window = glfwCreateWindow(winW, winH, title, nullptr, nullptr);
    if (!window) {
        fprintf(stderr, "Window creation failed\n");
        glfwTerminate();
        return false;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        fprintf(stderr, "GLAD init failed\n");
        return false;
    }

    printf("[OK] OpenGL %s\n", glGetString(GL_VERSION));
    printf("[OK] Renderer: %s\n", glGetString(GL_RENDERER));

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_MULTISAMPLE);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 400");

    // Camera
    impl->camera.position = glm::vec3(0.0f, 0.0f, 3.0f);
    impl->camera.target = glm::vec3(0.0f);
    impl->camera.up = glm::vec3(0.0f, 1.0f, 0.0f);
    impl->camera.fov = 45.0f;
    impl->camera.aspect = (float)winW / winH;
    impl->camera.nearP = 0.1f;   // P0-2: render() escala nearP/farP con heliosphereView
    impl->camera.farP = 100.0f;  // (400/0.4 en heliosfera para no clipear a 200 R_E)
    impl->camera.distance = 3.0f;
    impl->camera.rotateX = 0.0f;
    impl->camera.rotateY = 0.0f;

    // Shaders
    if (!impl->earthShader.load("shaders/earth.vert", "shaders/earth.frag")) {
        fprintf(stderr, "Earth shader failed, using fallback\n");
        impl->earthShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "layout(location=1) in vec3 aNormal;\n"
            "layout(location=2) in vec2 aTexCoord;\n"
            "uniform mat4 u_model, u_view, u_projection;\n"
            "out vec3 vNormal; out vec2 vTexCoord; out vec3 vFragPos;\n"
            "void main(){\n"
            "  vNormal = mat3(u_model) * aNormal;\n"
            "  vTexCoord = aTexCoord;\n"
            "  vFragPos = vec3(u_model * vec4(aPos, 1.0));\n"
            "  gl_Position = u_projection * u_view * u_model * vec4(aPos, 1.0);\n"
            "}\n",
            "#version 400 core\n"
            "in vec3 vNormal; in vec2 vTexCoord; in vec3 vFragPos;\n"
            "uniform sampler2D u_texture;\n"
            "uniform vec3 u_sunDir;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec3 n = normalize(vNormal);\n"
            "  float diff = max(dot(n, normalize(u_sunDir)), 0.15);\n"
            "  vec3 col = texture(u_texture, vTexCoord).rgb * diff;\n"
            "  fragColor = vec4(col, 1.0);\n"
            "}\n"
        );
    }

    if (!impl->starShader.load("shaders/star.vert", "shaders/star.frag")) {
        impl->starShader.loadFromSource(
            // P1-6: MIRRORED de shaders/star.vert (30d1b21): proyeccion
            // rotation-only al far plane (la esfera aPos*20 quedaba DENTRO
            // de la escena al alejar) + aColor (location 2) para el tinte.
            "#version 400 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "layout(location=1) in float aMag;\n"
            "layout(location=2) in vec3 aColor;\n"
            "uniform mat4 u_view, u_projection;\n"
            "uniform float u_time;\n"
            "out float vAlpha;\n"
            "out vec3 vColor;\n"
            "void main(){\n"
            "  vec4 vp = u_view * vec4(aPos, 0.0);\n"
            "  gl_Position = u_projection * vp;\n"
            "  gl_Position.z = gl_Position.w * 0.9999;\n"
            "  vAlpha = 0.3 + 0.7 * (1.0 - aMag / 6.0);\n"
            "  vAlpha *= 0.8 + 0.2 * sin(u_time * 0.5 + aPos.x * 10.0);\n"
            "  vColor = aColor;\n"
            "  gl_PointSize = max(1.0, (3.0 - aMag) * 1.5);\n"
            "}\n",
            "#version 400 core\n"
            "in float vAlpha;\n"
            "in vec3 vColor;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec2 c = gl_PointCoord * 2.0 - 1.0;\n"
            "  float d = dot(c, c);\n"
            "  float a = smoothstep(1.0, 0.0, d) * vAlpha;\n"
            "  fragColor = vec4(vColor, a);\n"
            "}\n"
        );
    }

    if (!impl->atmosphereShader.load("shaders/atmosphere.vert", "shaders/atmosphere.frag")) {
        // M6 (P7, patron M1): ESPEJO de shaders/atmosphere.{vert,frag}.
        // m6_edits.py genera estas cadenas DESDE los ficheros despues de
        // escribirlos — sync por construccion, no copia a mano.
        impl->atmosphereShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos*0.5+0.5; gl_Position = vec4(aPos,0.0,1.0); }\n",
            R"(
#version 400 core
// M6 (plan 9.1): single scattering Rayleigh/Mie con sombra dura del
// planeta. REEMPLAZO TOTAL de la cascara Fresnel pow(3) (dos colores
// constantes por sunAlign, sin profundidad optica) — aceptacion 6: es
// reemplazo, no adicion. El fallback loadFromSource de App.cpp es ESPEJO
// de este fichero (patron M1): m6_edits.py genera ambas cadenas desde el
// mismo contenido (sync por construccion, no copia a mano).
// Unidades normalizadas a radio terrestre = 1.0 (constantes del plan 9.1,
// sin convertir).
in vec3 vWorldPos;   // P1: mundo POST-escala — rd exacto

uniform vec3 u_sunDir;
uniform vec3 u_cameraPos;
uniform float u_intensity;   // slider 0.25-2 (plan 9.4, default 1.0)
uniform int u_lutMode;       // 0 = High, 1 = LUT, 2 = physical sky (DW.42)
uniform sampler2D u_lutTex;  // 256x64 GL_RG32F: (odR, odM) punto->sol (Atmosphere::init)

out vec4 fragColor;

// Constantes (UNIDADES R_tierra — no convertir). CRUZADAS con
// Atmosphere.cpp (bake de la LUT) y earth.frag (aerial perspective):
// mantener las tres copias sincronizadas.
const float PLANET_R = 1.0;
const float ATM_R    = 1.0255;               // tope ~162 km; = escala 1.0255f de App.cpp
const float H_R      = 8.5e-3;               // escala Rayleigh (8.5 km)
const float H_M      = 1.2e-2;               // escala Mie (12 km)
const vec3  BETA_R   = vec3(5.8, 13.5, 33.1) * 0.0105;   // m^-1 -> R_tierra
const float BETA_M   = 21.0 * 0.0105;
const float G_MIE    = 0.76;

const float PI = 3.14159265358979;

// P1: AMBOS radicales del rayo-esfera (el plan 9.1 daba el near — t de
// entrada; el far — t de salida de la atmosfera — es el que la marcha
// necesita).
float raySphereNear(vec3 ro, vec3 rd, float r) {
    float b = dot(ro, rd);
    float c = dot(ro, ro) - r * r;
    float h = b * b - c;
    if (h < 0.0) return -1.0;
    return -b - sqrt(h);
}
float raySphereFar(vec3 ro, vec3 rd, float r) {
    float b = dot(ro, rd);
    float c = dot(ro, ro) - r * r;
    float h = b * b - c;
    if (h < 0.0) return -1.0;
    return -b + sqrt(h);
}

// Extincion (plan 9.1): el 1.1 del Mie es calibracion de la demo. Misma
// formula en ambos tramos (sol->muestra y muestra->camara) y tambien tras
// el lookup de la LUT (que guarda od puros).
vec3 extinct(float odR, float odM) {
    return exp(-(BETA_R * odR + vec3(BETA_M * 1.1 * odM)));
}

// Fase Rayleigh (3/16pi)(1 + cos^2) y Mie Henyey-Greenstein (plan 9.1).
float phaseR(float c) { return (3.0 / (16.0 * PI)) * (1.0 + c * c); }
float phaseM(float c) {
    float g2 = G_MIE * G_MIE;
    return (1.0 - g2) / (4.0 * PI * pow(1.0 + g2 - 2.0 * G_MIE * c, 1.5));
}

void main() {
    vec3 sun = normalize(u_sunDir);
    vec3 ro = u_cameraPos;
    vec3 rd = normalize(vWorldPos - u_cameraPos);   // exacto (P1)

    // La camara orbita SIEMPRE fuera de ATM_R (clamp [1.5, 20] R_tierra):
    // tEnter > 0 para todo rayo que toca la cascara (hemisferio trasero,
    // ver Atmosphere::render).
    float tEnter = max(raySphereNear(ro, rd, ATM_R), 0.0);
    float tExit  = raySphereFar(ro, rd, ATM_R);
    if (tExit <= tEnter) { fragColor = vec4(0.0); return; }
    // El disco del planeta lo mata el depth test (Tierra dibujada antes con
    // depth write ON); el clip analitico es defensivo (plan 9.2).
    float tPlanet = raySphereNear(ro, rd, PLANET_R);
    if (tPlanet >= 0.0) tExit = min(tExit, tPlanet);
    if (tExit <= tEnter) { fragColor = vec4(0.0); return; }

    int steps = (u_lutMode == 2) ? 16 : ((u_lutMode == 1) ? 12 : 14);
    float dt = (tExit - tEnter) / float(steps);

    vec3 sumR = vec3(0.0);
    vec3 sumM = vec3(0.0);
    float odR = 0.0, odM = 0.0;   // profundidad optica camara->muestra

    for (int i = 0; i < steps; i++) {
        vec3 p = ro + rd * (tEnter + (float(i) + 0.5) * dt);
        float h = max(length(p) - PLANET_R, 0.0);
        float dR = exp(-h / H_R);
        float dM = exp(-h / H_M);
        odR += dR * dt;
        odM += dM * dt;

        // Sombra dura del planeta (el detalle que vende el atardecer): sin
        // luz directa si el rayo muestra->sol toca el planeta.
        if (raySphereNear(p, sun, PLANET_R) < 0.0) {
            float sunOdR = 0.0, sunOdM = 0.0;
            if (u_lutMode == 1 || u_lutMode == 2) {
                // LUT: mismos ejes que el bake de Atmosphere::init
                // (u = cos del cenit solar, v = altura normalizada).
                vec2 uv = vec2(dot(normalize(p), sun) * 0.5 + 0.5,
                               h / (ATM_R - PLANET_R));
                vec2 od = texture(u_lutTex, uv).rg;
                sunOdR = od.r;
                sunOdM = od.g;
            } else {
                // Marcha al sol: 5 muestras (plan 9.1) hasta salir de ATM_R.
                float tSun = max(raySphereFar(p, sun, ATM_R), 0.0);
                float ds = tSun / 5.0;
                for (int j = 0; j < 5; j++) {
                    vec3 q = p + sun * ((float(j) + 0.5) * ds);
                    float hq = max(length(q) - PLANET_R, 0.0);
                    sunOdR += exp(-hq / H_R) * ds;
                    sunOdM += exp(-hq / H_M) * ds;
                }
            }
            vec3 T = extinct(sunOdR, sunOdM) * extinct(odR, odM);
            sumR += T * (dR * dt);
            sumM += T * (dM * dt);
        }
    }

    float mu = dot(rd, sun);   // coseno del angulo de dispersion
    vec3 col = (sumR * BETA_R * phaseR(mu) + sumM * BETA_M * phaseM(mu))
               * u_intensity * 20.0;   // factor 20 calibrado en la demo (plan 9.1)
    // DW.42 V4: modo 2 = cielo fisico (multi-scatter PARAMETRICO declarado,
    // no Bruneton/Hillaire completo). Anade luz ambiental azul acorde
    // a la luminancia; con u_lutMode 0/1 la salida es byte-identica.
    if (u_lutMode == 2) {
        // Termino declarado (multi-scatter parametrico); subido de
        // (0.06,0.10,0.18) porque no se percibia al activarlo (30d1b21).
        // MIRRORED de shaders/atmosphere.frag:136 (mantener sincronizado).
        col += vec3(0.11, 0.18, 0.32) * dot(col, vec3(0.2126, 0.7152, 0.0722));
    }
    float lum = dot(col, vec3(0.2126, 0.7152, 0.0722));
    fragColor = vec4(col, lum);   // alpha = luminancia (plan 9.1)
}
)"
        );
    }

    if (!impl->bloomShader.load("shaders/bloom.vert", "shaders/bloom.frag")) {
        // M1: fallback en paralelo con shaders/bloom.frag (u_pass + soft-knee).
        impl->bloomShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            "#version 400 core\n"
            "in vec2 vUV;\n"
            "uniform sampler2D u_texture;\n"
            "uniform vec2 u_direction;\n"
            "uniform vec2 u_resolution;\n"
            "uniform float u_threshold;\n"
            "uniform float u_intensity;\n"
            "uniform int u_pass;\n"
            "out vec4 fragColor;\n"
            "vec3 brightPass(vec3 c){\n"
            "  float l = dot(c, vec3(0.2126, 0.7152, 0.0722));\n"
            "  return c * smoothstep(u_threshold, u_threshold + 0.25, l);\n"
            "}\n"
            "void main(){\n"
            "  float wfar[24] = float[](\n"
            "    0.005501586, 0.01100317, 0.01650476, 0.02200634, 0.02750793, 0.03300952,\n"
            "    0.03094642, 0.02888332, 0.02682023, 0.02475713, 0.02269404, 0.02063094,\n"
            "    0.01872067, 0.0168104, 0.01490012, 0.01298985, 0.01107957, 0.0091693,\n"
            "    0.008099543, 0.007029786, 0.005960028, 0.004890271, 0.003820514, 0.002750756);\n"
            "  vec3 result = brightPass(texture(u_texture, vUV).rgb) * 0.227027;\n"
            "  vec2 texel = u_direction / u_resolution;\n"
            "  for(int k=1;k<=24;k++){\n"
            "    result += brightPass(texture(u_texture, vUV + texel * float(k)).rgb) * wfar[k-1];\n"
            "    result += brightPass(texture(u_texture, vUV - texel * float(k)).rgb) * wfar[k-1];\n"
            "  }\n"
            "  vec2 nt1 = texel * 2.1;\n"
            "  vec2 nt2 = texel * 4.2;\n"
            "  result += brightPass(texture(u_texture, vUV + nt1).rgb) * 0.10;\n"
            "  result += brightPass(texture(u_texture, vUV - nt1).rgb) * 0.10;\n"
            "  result += brightPass(texture(u_texture, vUV + nt2).rgb) * 0.06;\n"
            "  result += brightPass(texture(u_texture, vUV - nt2).rgb) * 0.06;\n"
            "  if(u_pass == 1) result *= u_intensity;\n"
            "  fragColor = vec4(result, 1.0);\n"
            "}\n"
        );
    }

    if (!impl->compositeShader.load("shaders/composite.vert", "shaders/composite.frag")) {
        // M1: fallback en paralelo con shaders/composite.frag (ACES + sRGB).
        impl->compositeShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            R"(
#version 400 core
in vec2 vUV;
uniform sampler2D u_scene;
uniform sampler2D u_bloom;
uniform bool u_bloomEnabled;
uniform float u_bloomStrength;
uniform bool u_toneMap;
uniform float u_exposure;
uniform bool u_grade;             // DW.25 V5a: OFF por defecto
uniform float u_grain;
uniform float u_vignette;
uniform float u_ca;
uniform float u_time;
uniform vec2 u_resolution;
uniform bool u_lutEnabled;        // DW.27 V5b: OFF por defecto
uniform sampler3D u_lut3d;
uniform bool u_dofEnabled;        // DW.43 V6: OFF por defecto
uniform float u_dofStrength;      // pixeles, radial
out vec4 fragColor;

vec3 acesFilm(vec3 x) {
    // Aproximacion de Narkowicz, estandar en tiempo real.
    const float a = 2.51, b = 0.03, c = 2.43, d = 0.59, e = 0.14;
    return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

// Misma cadena scene+bloom+ACES+sRGB que el camino base, para que la CA
// se aplique sobre color YA en LDR (nunca antes del tonemap).
vec3 gradeAt(vec2 uv) {
    vec3 col = texture(u_scene, uv).rgb;
    if (u_bloomEnabled) col += texture(u_bloom, uv).rgb * u_bloomStrength;
    if (u_toneMap) {
        col = acesFilm(col * u_exposure);
        col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    }
    return col;
}

void main() {
    vec3 scene = texture(u_scene, vUV).rgb;
    vec3 col = scene;
    if (u_bloomEnabled) {
        vec3 bloom = texture(u_bloom, vUV).rgb;
        // SUMA ADITIVA (no multiplicativa): añade glow real, no escala la escena.
        col += bloom * u_bloomStrength;
    }
    // Tonemapping sobre la SUMA (si se comprimieran por separado, el bloom
    // se saltaria la curva y seguiria quemando). Bypass exacto con u_toneMap.
    if (u_toneMap) {
        col = acesFilm(col * u_exposure);
        // M1: encode sRGB tras ACES. pow LOCAL (NO GL_FRAMEBUFFER_SRGB): el
        // pase categorico 3b y ImGui dibujan DESPUES del composite a pantalla
        // con colores ya pensados en sRGB; el flag global los romperia. Con
        // u_toneMap off el bypass sigue escribiendo lineal (exacto, para A/B).
        col = pow(clamp(col, 0.0, 1.0), vec3(1.0 / 2.2));
    }

    // DW.25 V5a: TODO en LDR, DESPUES del pow sRGB local. Con u_grade=false
    // no se ejecuta nada y la salida es funcionalmente identica al head b273f0e.
    if (u_grade) {
        if (u_ca > 0.0) {
            vec2 off = (vUV - 0.5) * u_ca;
            vec3 cR = gradeAt(vUV + off);
            vec3 cB = gradeAt(vUV - off);
            col.r = cR.r;
            col.b = cB.b;
        }
        if (u_vignette > 0.0) {
            float aspect = u_resolution.x / max(u_resolution.y, 1.0);
            float d = length((vUV - 0.5) * vec2(aspect, 1.0));
            col *= clamp(1.0 - u_vignette * smoothstep(0.35, 0.85, d), 0.0, 1.0);
        }
        if (u_grain > 0.0) {
            float n = fract(sin(dot(vUV * u_resolution + u_time,
                                    vec2(12.9898, 78.233))) * 43758.5453);
            col += (n - 0.5) * u_grain;
        }
        col = clamp(col, 0.0, 1.0);
    }

    // DW.43 V6: DOF APROXIMADO sin textura de profundidad (no existe en
    // el Framebuffer del proyecto) y sin historia de camara (DW.22 la
    // descarta al girar). Desenfoque RADIAL declarado, no depth-of-field
    // fisico; 4 taps, centro nitido. Solo se activa en modo tour/cine.
    if (u_dofEnabled && u_dofStrength > 0.0) {
        vec2 texel = 1.0 / u_resolution;
        vec2 dir = normalize(vUV - 0.5 + vec2(1e-5));
        vec2 off = dir * u_dofStrength * texel;
        vec2 perp = vec2(-off.y, off.x);
        vec3 blur = (texture(u_scene, vUV + off).rgb
                   + texture(u_scene, vUV - off).rgb
                   + texture(u_scene, vUV + perp).rgb
                   + texture(u_scene, vUV - perp).rgb) * 0.25;
        float w = smoothstep(0.2, 0.8, length(vUV - 0.5) * 2.0);
        col = mix(col, clamp(blur, 0.0, 1.0), w);
    }

    // DW.27 V5b: LUT 3D al FINAL de la cadena (ya en LDR). El mapeo a centro
    // de texel hace que la LUT identidad sea exacta: c -> (c*31+0.5)/32.
    if (u_lutEnabled) {
        col = texture(u_lut3d, clamp(col, 0.0, 1.0) * (31.0 / 32.0) + 0.5 / 32.0).rgb;
    }
    fragColor = vec4(col, 1.0);
}
)"
        );
    }

    // DW.27 V5b: shaders de la cascada mip (inline, sin ficheros externos).
    impl->bloomDownShader.loadFromSource(
        "#version 400 core\n"
        "layout(location=0) in vec2 aPos;\n"
        "out vec2 vUV;\n"
        "void main(){ vUV = aPos*0.5+0.5; gl_Position = vec4(aPos,0.0,1.0); }\n",
        "#version 400 core\n"
        "in vec2 vUV;\n"
        "uniform sampler2D u_texture;\n"
        "uniform vec2 u_texel;\n"
        "out vec4 fragColor;\n"
        "void main(){\n"
        "  vec3 c = texture(u_texture, vUV + u_texel*vec2(-0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2(-0.5, 0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5, 0.5)).rgb;\n"
        "  fragColor = vec4(c*0.25, 1.0);\n"
        "}\n");
    impl->bloomUpShader.loadFromSource(
        "#version 400 core\n"
        "layout(location=0) in vec2 aPos;\n"
        "out vec2 vUV;\n"
        "void main(){ vUV = aPos*0.5+0.5; gl_Position = vec4(aPos,0.0,1.0); }\n",
        "#version 400 core\n"
        "in vec2 vUV;\n"
        "uniform sampler2D u_texture;\n"
        "uniform vec2 u_texel;\n"
        "out vec4 fragColor;\n"
        "void main(){\n"
        "  vec3 c = texture(u_texture, vUV + u_texel*vec2(-0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5,-0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2(-0.5, 0.5)).rgb;\n"
        "  c += texture(u_texture, vUV + u_texel*vec2( 0.5, 0.5)).rgb;\n"
        "  fragColor = vec4(c*0.25, 1.0);\n"
        "}\n");

    // DW.27 V5b: textura 3D procedural (identidad por defecto).
    glGenTextures(1, &impl->lut3dTexture);
    glBindTexture(GL_TEXTURE_3D, impl->lut3dTexture);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_3D, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
    glBindTexture(GL_TEXTURE_3D, 0);
    buildLut3dTexture(impl->lut3dTexture, impl->lutContrast,
                      impl->lutSaturation, impl->lutLift);

    // DW.22: shader de acumulacion (fallback inline si faltan los ficheros).
    if (!impl->temporalShader.load("shaders/temporal.vert", "shaders/temporal.frag")) {
        impl->temporalShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            "#version 400 core\n"
            "in vec2 vUV;\n"
            "uniform sampler2D u_current;\n"
            "uniform sampler2D u_history;\n"
            "uniform float u_alpha;\n"
            "uniform vec2 u_texel;\n"
            "out vec4 fragColor;\n"
            "void main(){\n"
            "  vec3 cur = texture(u_current, vUV).rgb;\n"
            "  vec3 hist = texture(u_history, vUV).rgb;\n"
            "  fragColor = vec4(mix(hist, cur, u_alpha), 1.0);\n"
            "}\n");
    }

    if (!impl->godraysShader.load("shaders/godrays.vert", "shaders/godrays.frag")) {
        // M'-2: fallback en paralelo con shaders/godrays.frag (12 taps).
        fprintf(stderr, "Godrays shader failed, using fallback\n");
        impl->godraysShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec2 aPos;\n"
            "out vec2 vUV;\n"
            "void main(){ vUV = aPos * 0.5 + 0.5; gl_Position = vec4(aPos, 0.0, 1.0); }\n",
            "#version 400 core\n"
            "in vec2 vUV;\n"
            "uniform sampler2D u_scene;\n"
            "uniform vec2 u_sunUV;\n"
            "uniform vec3 u_sunColor;\n"
            "uniform float u_gain;\n"
            "uniform float u_decay;\n"
            "uniform float u_radius;\n"
            "uniform float u_falloffK;\n"
            "uniform float u_aspect;\n"
            "uniform mat4 u_invViewProj;\n"
            "uniform vec3 u_camPos;\n"
            "out vec4 fragColor;\n"
            "bool raySphere(vec3 ro, vec3 rd, float r, out float t0, out float t1){\n"
            "  float b = dot(ro, rd);\n"
            "  float c = dot(ro, ro) - r * r;\n"
            "  float disc = b * b - c;\n"
            "  if(disc < 0.0) return false;\n"
            "  float s = sqrt(disc);\n"
            "  t0 = -b - s; t1 = -b + s;\n"
            "  return true;\n"
            "}\n"
            "void main(){\n"
            "  vec3 base = texture(u_scene, vUV).rgb;\n"
            "  vec2 auv = vec2(vUV.x * u_aspect, vUV.y);\n"
            "  vec2 asun = vec2(u_sunUV.x * u_aspect, u_sunUV.y);\n"
            "  vec2 d = asun - auv;\n"
            "  float L = length(d);\n"
            "  float fall = 1.0 / (1.0 + u_falloffK * L);\n"
            "  vec3 rays = vec3(0.0);\n"
            "  if(L > 1e-5){\n"
            "    vec2 dir = d / L;\n"
            "    float stepLen = min(L, u_radius) / 11.0;\n"
            "    for(int i=0;i<12;i++){\n"
            "      vec2 auvTap = auv + dir * (stepLen * float(i));\n"
            "      vec2 tapUV = vec2(auvTap.x / u_aspect, auvTap.y);\n"
            "      vec4 clip = vec4(tapUV * 2.0 - 1.0, 1.0, 1.0);\n"
            "      vec4 world = u_invViewProj * clip;\n"
            "      vec3 tdir = normalize(world.xyz / world.w - u_camPos);\n"
            "      float t0, t1;\n"
            "      float mask = 1.0;\n"
            "      if(raySphere(u_camPos, tdir, 1.0, t0, t1) && t1 > 1e-4) mask = 0.0;\n"
            "      rays += u_sunColor * (pow(u_decay, float(i)) * mask);\n"
            "    }\n"
            "  }\n"
            "  fragColor = vec4(base + u_gain * fall * rays, 1.0);\n"
            "}\n"
        );
    }

    // Globe
    impl->earth.init();
    impl->stars.init();
    impl->atmosphere.init();
    impl->terminator.init();
    // FIX aro blanco: el shader del terminador nunca se cargaba (programa 0 ->
    // el driver dibujaba la linea en fijo = blanca). Cargar siempre + fallback.
    if (!impl->terminatorShader.load("shaders/terminator.vert", "shaders/terminator.frag")) {
        fprintf(stderr, "Terminator shader failed, using fallback\n");
        impl->terminatorShader.loadFromSource(
            "#version 400 core\n"
            "layout(location=0) in vec3 aPos;\n"
            "uniform mat4 u_model, u_view, u_projection;\n"
            "void main(){ gl_Position = u_projection * u_view * u_model * vec4(aPos, 1.0); }\n",
            "#version 400 core\n"
            "out vec4 fragColor;\n"
            "void main(){ fragColor = vec4(0.80, 0.38, 0.12, 0.18); }\n"
        );
    }

    // Ionosphere (capas vacias: el hilo worker las rellena al llegar datos).
    impl->tecLayer.init();
    impl->dataManager.init();
    // Outer shell: misma rejilla, +0.025 de radio, inferno tenue (isosuperficie anidada).
    impl->shellLayer.init();
    impl->shellLayer.setColormap("inferno");
    impl->shellLayer.setAltitude(300.0f / 6371.0f + 0.025f);
    impl->shellLayer.setOpacity(0.45f);
    impl->shellLayer.setVisible(true);
    impl->tecLayer.setVisible(true);           // sincronizar el toggle con el checkbox inicial (App.cpp L524)
    impl->tecLayer.setAltitude(300.0f / 6371.0f);  // arrancar a 300 km (radio ~1.047), no pegado a 1.02
    applyRelief();
    // Cleanup orphan .tmp* files before starting threads.
    teccache::cleanupTmpFiles(paths::cacheRootString(), 0.0);
    // Precarga del historico GloTEC (indice recuperado): ventana 72 h en
    // background para que el replay tenga pasado real al instante.
    {
        App* self = this;
        // M0.2: hilo joinable (shutdown lo espera) + chequeos contra
        // shutdownRequested: cerrar durante la espera nunca bloquea >~1 s aqui.
        impl->histPreloadThread = std::thread([self]() {
            // Esperar al primer TEC vivo (max 180 s) para no competir con el
            // arranque; sin red se omite la precarga (el replay queda en sesion).
            for (int i = 0; i < 180 && !self->impl->liveTecArrived.load()
                             && !self->impl->shutdownRequested.load(); i++)
                std::this_thread::sleep_for(std::chrono::seconds(1));
            if (!self->impl->liveTecArrived.load() || self->impl->shutdownRequested.load())
                return;

            // Initial backfill
            self->impl->histLoading.store(true);
            self->impl->histNetBytes.store(0);   // MB reales de esta pasada
            GloTecAdapter loader;   // instancia propia: sin estado compartido
            loader.setGridSize(72, 72);
            loader.setStopFlag(&self->impl->shutdownRequested);
            // C1b/medido: el indicador muestra los bytes de red REALES de
            // este backfill (los frames de cache no suman).
            loader.setNetBytesSink(&self->impl->histNetBytes);
            std::vector<GloTecFrame> idx;
            if (loader.fetchIndex(idx)) {
                // C1b: la precarga es un backfill planificado (glotbf::run):
                // horizonte = profundidad elegida, ritmo ~1 req/s, paradas por
                // 404/429/5xx y stop flag. Antes era un bucle sin pausa de
                // hasta 432 GET en rafaga.
                std::vector<double> cachedEp;
                {
                    std::lock_guard<std::mutex> tlk(self->impl->tecHistMutex);
                    for (const auto& f : self->impl->tecHist)
                        cachedEp.push_back(f.timestamp);
                }
                const double nowPre = (double)std::time(nullptr);
                const int depth = glotbf::kDepth72h;
                std::vector<glotbf::IndexFrame> pure;
                pure.reserve(idx.size());
                for (const auto& e : idx) pure.push_back({e.url, e.timeUtc});
                const std::vector<glotbf::IndexFrame> todo =
                    glotbf::plan(pure, cachedEp, nowPre, depth);
                self->impl->histDone.store(0);
                self->impl->histTotal.store((int)todo.size());
                GloTecAdapter::BackfillStats st;
                // Mismo mutex que el worker: el backfill grande del arranque
                // no puede entrelazarse con fetchTEC del worker (el worker
                // salta el pase con try_lock mientras esto dura).
                {
                    std::lock_guard<std::mutex> dlk(self->impl->tecDownloadMutex);
                    loader.backfillFrom(idx, cachedEp, nowPre, depth,
                        [self](const GridData& fr, double ts) {
                            self->pushHistoryFrame(fr, ts, false);
                            self->impl->histDone.fetch_add(1);
                        }, nullptr, &st);
                }
                printf("[App] History preload: %d cached + %d fetched (%d planned, depth %d, %.1f MB red)\n",
                       st.cached, st.stored, st.planned, depth,
                       (double)self->impl->histNetBytes.load() / (1024.0 * 1024.0));
            }
            self->impl->histLoading.store(false);

            // Periodic backfill and cleanup.
            while (true) {
                // Espera el proximo ciclo — con PLAZO de 1 h SIEMPRE (commit
                // anterior lo perdio: el ciclo no corria nunca sin cambio de
                // profundidad, y el hueco tras una suspension no se rellenaba).
                // Re-chequeo max 1 s para el cierre; ya no hay notify de
                // profundidad (DW.17: el selector desaparece).
                const bool runCycle = periodicwait::waitNextCycle(
                    3600.0,
                    [self]() { return self->impl->shutdownRequested.load(); },
                    [self]() { return self->impl->tecDepthSlots.load(); },
                    []() {
                        std::this_thread::sleep_for(std::chrono::seconds(1));
                    },
                    []() {
                        // Reloj de PARED (system_clock, no steady): el equipo
                        // suspendido suele no contar tiempo en steady, y el
                        // proposito de este bucle es rellenar los huecos de
                        // suspension — tras un salto del reloj de pared el
                        // plazo expira al instante. NTP hacia atras: solo
                        // espera un poco mas (aceptable).
                        return std::chrono::duration<double>(
                                   std::chrono::system_clock::now()
                                       .time_since_epoch()).count();
                    });
                if (!runCycle)
                    break;
                if (self->impl->shutdownRequested.load())
                    break;

                // Periodic backfill: fill suspension holes in the last
                // `tecDepthSlots` window. Sin contadores de UI (histLoading/
                // histDone quedan quietos para no ensuciar el historial del
                // arranque).
                const int depth = glotbf::kDepth72h;
                // Mismo mutex largo que la precarga inicial: serializa con el
                // worker, que salta el pase con try_lock mientras esto dura.
                std::lock_guard<std::mutex> dlk(self->impl->tecDownloadMutex);
                GloTecAdapter loaderPeriodic;   // instancia propia, sin estado
                loaderPeriodic.setGridSize(72, 72);
                loaderPeriodic.setStopFlag(&self->impl->shutdownRequested);
                // Medido: la cuota de red real tambien se suma en el periodic
                // (el indicador no lo muestra: histLoading sigue false).
                loaderPeriodic.setNetBytesSink(&self->impl->histNetBytes);
                std::vector<GloTecFrame> idxPeriodic;
                if (loaderPeriodic.fetchIndex(idxPeriodic)) {
                    std::vector<double> cachedEp;
                    {
                        std::lock_guard<std::mutex> tlk(self->impl->tecHistMutex);
                        for (const auto& f : self->impl->tecHist)
                            cachedEp.push_back(f.timestamp);
                    }
                    const double nowPer = (double)std::time(nullptr);
                    // Sin plan() aparte: backfillFrom planifica por dentro (y
                    // reporta st.planned); el `todo` de aqui no se usaba
                    // (warning con -Wall) y solo gastaba CPU.
                    GloTecAdapter::BackfillStats st;
                    loaderPeriodic.backfillFrom(idxPeriodic, cachedEp, nowPer, depth,
                        [self](const GridData& fr, double ts) {
                            self->pushHistoryFrame(fr, ts, false);
                        }, nullptr, &st);
                    if (st.stored > 0) {
                        printf("[App] Periodic backfill: stored %d frames (planned %d, depth %d)\n",
                               st.stored, st.planned, depth);
                    }
                }

                // Cleanup .tmp* files in the cache directory
                teccache::cleanupTmpFiles(paths::cacheRootString(), 300.0);
            }
        });
    }

    // GIRO ionosondas (Fase 3): el catalogo tambien va en background para no
    // congelar el arranque (30 s de timeout en el peor caso).
    impl->giro.init();   // solo curl_global_init + printf (sin red)
    impl->ionosondeLayer.init();
    impl->hfTrace.init();   // M8: shader hftrace (archivo + fallback) + VAO/VBO
    impl->ionosondeLayer.setVisible(true);
    impl->ionosondeLayer.setHeightOffset(320.0f / 6371.0f);
    impl->ionosondeLayer.setPointSize(11.0f);
    {
        App* self = this;
        // M0.2: hilo joinable (shutdown lo espera); el pre-chequeo evita
        // EMPEZAR un fetch durante el cierre (un fetch en vuelo se espera,
        // acotado por el timeout interno de curl).
        impl->catalogPreloadThread = std::thread([self]() {
            // Release-prep: reintento visible (antes 1x silencioso al arranque).
            for (int a = 0; a < 3 && !self->impl->shutdownRequested.load(); a++) {
                if (self->impl->giro.fetchCatalog()) {
                    self->impl->catalogReady.store(true);
                    break;
                }
                printf("[GiroAdapter] catalog attempt %d/3 failed\n", a + 1);
                for (int s = 0; s < 5 && !self->impl->shutdownRequested.load(); s++)
                    std::this_thread::sleep_for(std::chrono::seconds(1));
            }
            self->impl->catalogDone.store(true);   // M4R-A: catalogo intentado (exito o fallo)
        });
    }

    // M-IRTAM-F2 (P4, F2-R2): backfill gambit-coeffs en background (foF2+hmF2).
    // Hilo propio joinable (molde M0.2): el pase worker va a 300 s y el
    // backfill frio necesita ritmo de gate (1 req/15 s ~= 48 min UNA vez).
    // Steady: rechequeo cada 300 s (nace ~1 slot/ciclo, natural <= 2).
    // P1b (flip aditivo, F2-R2 cond. 1-2): si el cache P2 tiene buckets
    // frescos foF2+hmF2 con TOV COMUN, se evalua a malla 46x45 y se publica
    // valid=true; si no, valid=false (comportamiento P4 honesto intacto).
    // Sin cirugia de tipos ni wiring: solo relleno + valid.
    {
        App* self = this;
        impl->irtamBackfillThread = std::thread([self]() {
            irtamfetch::IrtamCoeffAdapter irt;  // instancia propia del hilo; cache = raiz global (Paths.h)
            irt.init();  // solo curl_global_init + printf (sin red)
            auto publish = [&]() {
                auto b = std::make_shared<irtamfetch::IrtamBundle>();
                b->dataEpoch = irt.freshestTov();
                b->valid = false;  // P4: sin dato no se dibuja (F2-R2)
                b->error = irt.getErrorMessage();
                // P1b: intento de flip aditivo (mismo TOV en ambos params).
                do {
                    const irtamccache::ScanResult sc =
                        irtamccache::loadCached(paths::cacheRootString());
                    if (sc.buckets.empty()) break;
                    // TOV comun mas fresca: interseccion foF2 x hmF2.
                    double tovF = 0.0, tovH = 0.0;
                    const irtamccache::Bucket* bF = nullptr;
                    const irtamccache::Bucket* bH = nullptr;
                    for (const auto& bk : sc.buckets) {
                        if (bk.param == "fof2" && bk.tovEpoch > tovF) {
                            tovF = bk.tovEpoch;
                            bF = &bk;
                        } else if (bk.param == "hmf2" && bk.tovEpoch > tovH) {
                            tovH = bk.tovEpoch;
                            bH = &bk;
                        }
                    }
                    if (!bF || !bH || tovF <= 0.0 || tovF != tovH) break;
                    irtamcoeff::Message mf, mh;
                    std::string err;
                    if (!irtamcoeff::parseMessage(
                            std::string(bF->bytes.begin(), bF->bytes.end()),
                            mf, err) ||
                        !irtamcoeff::isStandardBasis(mf.header))
                        break;
                    if (!irtamcoeff::parseMessage(
                            std::string(bH->bytes.begin(), bH->bytes.end()),
                            mh, err) ||
                        !irtamcoeff::isStandardBasis(mh.header))
                        break;
                    const double tov = mf.header.tovEpoch;
                    const long long day = (long long)std::floor(tov / 86400.0);
                    const double sod = tov - (double)day * 86400.0;
                    const float tovHour = (float)(sod / 3600.0);
                    const double ryear = irtameval::decimalYearForTov(tov);
                    std::vector<float> gF, gH;
                    if (!irtameval::evalGrid(mf.coeffs, ryear, tovHour,
                                             tovHour, gF))
                        break;
                    if (!irtameval::evalGrid(mh.coeffs, ryear, tovHour,
                                             tovHour, gH))
                        break;
                    b->foF2.width = irtameval::kGridW;
                    b->foF2.height = irtameval::kGridH;
                    b->foF2.values = std::move(gF);
                    b->foF2.timestamp = tov;
                    b->foF2.valid = true;
                    b->hmF2.width = irtameval::kGridW;
                    b->hmF2.height = irtameval::kGridH;
                    b->hmF2.values = std::move(gH);
                    b->hmF2.timestamp = tov;
                    b->hmF2.valid = true;
                    b->dataEpoch = tov;
                    b->valid = true;
                    b->error.clear();
                } while (false);
                // F2-B0B1-R1 Q2 (gate por parejas, aditivo): par B0xB1 con el
                // mismo shape. TOV-comun propio (tovB0 == tovB1); si falla o
                // desincroniza, b0/b1 quedan ausentes y el bundle PUBLICA
                // igual con el par F/H (valid/dataEpoch: solo F/H, Q1).
                // El bloque F/H de arriba ni se toca.
                do {
                    const double tovBB = irtamccache::commonTovEpoch(
                        irtamccache::loadCached(paths::cacheRootString()).buckets, "b0", "b1");
                    if (tovBB <= 0.0) break;
                    const irtamccache::ScanResult scB =
                        irtamccache::loadCached(paths::cacheRootString());
                    const irtamccache::Bucket* b0 = nullptr;
                    const irtamccache::Bucket* b1 = nullptr;
                    for (const auto& bk : scB.buckets) {
                        if (bk.param == "b0" && bk.tovEpoch == tovBB) b0 = &bk;
                        if (bk.param == "b1" && bk.tovEpoch == tovBB) b1 = &bk;
                    }
                    if (!b0 || !b1) break;
                    irtamcoeff::Message m0, m1;
                    std::string errB;
                    if (!irtamcoeff::parseMessage(
                            std::string(b0->bytes.begin(), b0->bytes.end()),
                            m0, errB) ||
                        !irtamcoeff::parseMessage(
                            std::string(b1->bytes.begin(), b1->bytes.end()),
                            m1, errB))
                        break;
                    const double ryearB =
                        irtameval::decimalYearForTov(tovBB);
                    const long long dayB =
                        (long long)std::floor(tovBB / 86400.0);
                    const float tovHourB =
                        (float)((tovBB - (double)dayB * 86400.0) / 3600.0);
                    GridData g0, g1;
                    // evalPairGrids exige basis standard + mismo TOV (Q2).
                    if (!irtameval::evalPairGrids(m0, m1, ryearB, tovHourB,
                                                 tovHourB, g0, g1))
                        break;
                    b->b0 = std::move(g0);
                    b->b1 = std::move(g1);
                } while (false);
                { std::lock_guard<std::mutex> lk(self->impl->bundleMutex); self->impl->irtam = b; }
                // M-prov-matrix: fila IRTAM gambit (1 fila del hilo irtam).
                provstatus::Snapshot sn;
                sn.id = provstatus::PROV_IRTAM;
                sn.hasData = b->valid;
                sn.dataEpoch = b->dataEpoch;
                sn.data = b->valid ? irtamstate::formatTovShort(b->dataEpoch) : "";
                sn.error = b->error;
                { std::lock_guard<std::mutex> lk(self->impl->bundleMutex); self->impl->provBoard[provstatus::PROV_IRTAM] = sn; }
            };
            auto sleepIntr = [&](int ms100) {
                for (int i = 0; i < ms100 && !self->impl->shutdownRequested.load(); i++)
                    std::this_thread::sleep_for(std::chrono::milliseconds(100));
            };
            publish();
            for (;;) {
                if (self->impl->shutdownRequested.load()) break;
                const double now = (double)std::time(nullptr);
                const std::vector<irtamfetch::FetchTarget> targets =
                    irt.planBackfill(now);
                if (targets.empty()) { sleepIntr(3000); continue; }  // steady: 300 s
                if (irt.fetchOnce(targets.front())) publish();
                else {
                    publish();
                    sleepIntr(50);  // gate o fallo: reintento en ~5 s (sin burst, C1)
                }
            }
        });
    }
    // M-irtam-replay-024 (ruling R2 PERF): worker asincrono dueño del
    // muestreo IRTAM al epoch (precedentes irtamBackfillThread P4 / sdoKick
    // M11). El render NUNCA muestrea: postea peticion idempotente y consume
    // la ultima muestra lista (handoff corto). En miss se pinta lo anterior.
    {
        App* self = this;
        impl->irtamSampleThread = std::thread([self]() {
            for (;;) {
                int pk = -1;
                long long slot = -1;
                double epoch = 0.0;
                {
                    std::lock_guard<std::mutex> lk(self->impl->irtamSampleMutex);
                    if (self->impl->shutdownRequested.load()) break;
                    if (!self->impl->irtamSampleReq_.pending) {
                        self->impl->irtamSampleBusy.store(false);
                    } else {
                        pk = self->impl->irtamSampleReq_.pairKind;
                        slot = self->impl->irtamSampleReq_.epochSlot;
                        epoch = self->impl->irtamSampleReq_.epoch;
                        self->impl->irtamSampleReq_.pending = false;
                        self->impl->irtamSampleBusy.store(true);
                    }
                }
                if (pk < 0) {
                    std::this_thread::sleep_for(
                        std::chrono::milliseconds(50));
                    continue;
                }
                // M-irtam-replay-028: el worker entrega el BRACKET (endpoints);
                // el render interpola por cursor (simetria TEC).
                if (self->sampleIrtamBracketWorker(pk, epoch, slot)) {
                    std::lock_guard<std::mutex> lk(self->impl->irtamSampleMutex);
                    self->impl->irtamSampleBusy.store(false);
                } else {
                    // Fallo del par: se conserva la muestra anterior
                    // (ausente honesto, heredado Q2-B0B1).
                    std::lock_guard<std::mutex> lk(self->impl->irtamSampleMutex);
                    self->impl->irtamSampleBusy.store(false);
                }
            }
        });
    }
    impl->dias.init();
    impl->dias.fetchAsync((double)std::time(nullptr));  // complemento EU en background
    impl->kc2g.init();   // M4R-A: failover (solo curl_global_init + printf)

    // Viento solar (Fase 4): capa de flechas 3D (datos via worker).
    impl->solarWindLayer.init();
    impl->solarWindLayer.setHeightOffset(0.02f);     // justo sobre la superficie
    impl->solarWindLayer.setArrowScale(1.0f);

    // Propagacion HF + Faraday (Fase 5): capa de vectores 3D (datos via worker).
    impl->faradayLayer.init();
    impl->faradayLayer.setHeightOffset(0.03f);
    impl->faradayLayer.setScale(1.0f);

    // Volumen Ne(h) real (raymarching; se rellena en update cada ~5 s).
    impl->volumeLayer.init();
    impl->volumeLayer.setColormap("viridis");
    impl->volumeLayer.setOpacityScale(1.0f);
    impl->volumeLayer.setVisible(false);
    // Cascaras derivadas (Fase 2/3): arrancan ocultas, se rellenan con el volumen.
    impl->peakShell.init();
    impl->peakShell.setColormap("plasma");
    impl->peakShell.setAltitude(0.0f);   // manda la geometria (hm real)
    impl->peakShell.setOpacity(0.9f);
    impl->peakShell.setVisible(false);
    impl->tecColShell.init();
    impl->tecColShell.setColormap("viridis");
    impl->tecColShell.setAltitude(0.0f);   // geometria plana a 300 km
    impl->tecColShell.setOpacity(0.7f);
    impl->tecColShell.setVisible(false);
    // Cortina QTH-DX (se rellena al haber volumen + pin + hover).
    impl->sliceLayer.init();
    impl->sliceLayer.setVisible(false);

    // Anillos de referencia E/F1/F2 (ocultos por defecto).
    impl->refShells.init();
    impl->refShells.setVisible(false);

    // Capas geospace del port web (ocultas por defecto).
    impl->geospace.init();
    impl->geospace.setDstRingVisible(false);
    impl->geospace.setElectrojetVisible(false);
    impl->geospace.setGreylineVisible(false);

    // Lote 2 del port web (ocultas por defecto).
    impl->magnetosphere.init();
    impl->magnetosphere.setVisible(false);
    impl->magnetosphere.setThickLines(impl->thickFieldLines);
    impl->magnetosphere.setFieldLineV2(impl->magnetosphereFieldLineV2);
    impl->magnetosphere.setMouthFunnel(impl->magnetosphereMouthFunnel);
    impl->swRiver.init();
    impl->swRiver.setVisible(false);
    impl->swRiver.setInstanced(impl->instancedParticles);
    impl->swRiver.setTransformFeedback(impl->tfSimulation);
    impl->swRiver.setWindStateMode(impl->windStateMode);
    impl->vanAllen.init();
    impl->vanAllen.setVisible(false);
    impl->westFord.init();
    impl->westFord.setVisible(false);

    // Lote 3: adaptadores de red + capas (ocultas por defecto). La raiz del
    // cache ya esta fijada (primera instruccion de init, arriba).
    impl->wsprAdapter.init();
    impl->cmeAdapter.init();
    impl->stormAdapter.init();
    // Lote 4: adaptador de imagenes solares (restaura cache si existe) y de
    // fulguraciones DONKI (sin cache hasta el primer fetch).
    impl->flareAdapter.init();
    impl->rbeAdapter.init();   // Lote 5C: catalogo RBE (cache si existe)
    impl->aeAdapter.init();    // Lote 5A: AE real de Kyoto (cache si existe)
    impl->solImages.init();
    // Lote 5: Voyager (Horizons) con cache de 6 h si existe.
    impl->voyagerAdapter.init();
    // Lote 4A: catalogo TLE (cache en disco si existe) + capa de satelites.
    impl->satAdapter.init();
    impl->satLayer.init();
    impl->wsprArcs.init();
    impl->wsprArcs.setVisible(false);
    impl->cme.init();
    impl->cme.setVisible(false);
    impl->whistlers.init();
    impl->whistlers.setVisible(false);

    // Ovalo auroral (NOAA Ovation): overlay verde (datos via worker).
    impl->auroraLayer.init();
    impl->auroraCurtains.init();
    impl->auroraCurtains.setVisible(impl->auroraCurtainsEnabled);
    impl->lowerLayers.init();
    impl->midLayers.init();
    impl->helio.init();
    impl->helioProbes.init();
    impl->auroraLayer.setColormap("aurora");
    impl->auroraLayer.setAltitude(110.0f / 6371.0f);  // ~110 km, bajo la capa TEC
    impl->auroraLayer.setOpacity(0.85f);
    impl->auroraLayer.setVisible(true);

    // Perfil directo del Ebre (FTP SAO, EB040) en background: no bloquea el
    // arranque aunque el firewall corte el canal de datos FTP.
    impl->ebro.init();
    impl->ebro.fetchAsync((double)std::time(nullptr));

    // Hilo worker de red: indices + TEC + viento + aurora + propagacion.
    // El arranque ya no espera a la red (pantalla de carga con progreso).
    impl->volThread = std::thread(&App::volumeWorker, this);
    impl->fetchThread = std::thread(&App::fetchWorker, this);

    // Framebuffers (M1: la escena con MSAA persistible; bloom sin MSAA:
    // post-proceso sobre quads, no hay geometria que se aliese).
    const int msaaUsedAtInit = impl->msaaSamples;
    impl->sceneFBO.init(winW, winH, impl->msaaSamples);
    impl->bloomFBO[0].init(winW / 2, winH / 2);
    impl->bloomFBO[1].init(winW / 2, winH / 2);
    for (int i = 0; i < 3; ++i) {
        const int div = 4 << i;   // 1/4, 1/8, 1/16
        impl->bloomMipFBO[i].init(std::max(1, winW / div), std::max(1, winH / div));
    }
    impl->compFBO.init(winW, winH);   // M'-2: composite con god rays ON
    impl->histFBO[0].init(winW, winH);  // DW.22: historia temporal
    impl->histFBO[1].init(winW, winH);

    // Fullscreen quad for post-processing (bloom, composite)
    float quadVerts[] = {
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
         1.0f,  1.0f,  1.0f, 1.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,
    };
    glGenVertexArrays(1, &impl->quadVAO);
    glGenBuffers(1, &impl->quadVBO);
    glBindVertexArray(impl->quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, impl->quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVerts), quadVerts, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Set scroll callback once (respeta la UI: sobre paneles, la rueda es de ImGui).
    glfwSetWindowUserPointer(window, this);
    glfwSetScrollCallback(window, [](GLFWwindow* w, double xoffset, double sy) {
        ImGui_ImplGlfw_ScrollCallback(w, xoffset, sy);   // la rueda llega a ImGui (scroll UI)
        auto* self = static_cast<App*>(glfwGetWindowUserPointer(w));
        if (!self) return;
        if (ImGui::GetIO().WantCaptureMouse) return;  // encima de la UI: no zoom
        self->impl->camera.distance -= (float)sy * 0.2f;
    });

    impl->updateSunDirection((double)std::time(nullptr));

    // Persistencia GUI: aplicar settings.cfg si existe (visibilidades,
    // variables, sliders, camara) y refrescar las capas en consecuencia.
    loadSettings();
    // E3: base del autosave (no reescribir al arrancar si nada cambia).
    impl->lastSavedSettings = serializeSettings();
    restoreTecCache();  // M10: anillo + bundle desde disco antes del worker
    restoreKc2gCache();  // FASE B (P2): historia kc2g desde disco antes del worker
    // M1: settings.cfg puede pedir otro MSAA (la carga corre tras el primer
    // init de FBOs): un recreate unico si difiere del usado arriba.
    if (impl->msaaSamples != msaaUsedAtInit)
        recreateRenderTargets(winW, winH);
    syncLayerFlags();
    printf("[OK] All initialized\n");
    return true;
}

// M0.1: recrear los recursos GL dependientes del tamaño. Se llama desde el
// bucle de frames (resize diferido) y desde la UI de render (cambio de MSAA):
// siempre en hilo principal con contexto actual. M1: recrea tambien los
// targets MSAA/resolve del sceneFBO — sigue siendo el UNICO punto de recreacion.

void App::shutdown() {
    if (!impl) return;
    saveSettings();
    impl->shutdownRequested.store(true);
    { std::lock_guard<std::mutex> lk(impl->volMutex);
      impl->volStop = true; }
    impl->volCv.notify_all();
    if (impl->volThread.joinable()) impl->volThread.join();
    if (impl->fetchThread.joinable()) impl->fetchThread.join();
    // M0.2: esperar las precargas ANTES de destruir impl (leen impl).
    if (impl->histPreloadThread.joinable()) impl->histPreloadThread.join();
    if (impl->catalogPreloadThread.joinable()) impl->catalogPreloadThread.join();
    if (impl->irtamBackfillThread.joinable()) impl->irtamBackfillThread.join();  // M-IRTAM-F2 (P4)
    if (impl->irtamSampleThread.joinable()) impl->irtamSampleThread.join();  // M-irtam-replay-024 (M0.2)
    // A1: destruir recursos GL con contexto vivo (antes de glfwTerminate).
    impl->tecLayer.destroy();
    impl->volumeLayer.destroy();
    impl->peakShell.destroy();
    impl->tecColShell.destroy();
    impl->sliceLayer.destroy();
    impl->shellLayer.destroy();
    impl->ionosondeLayer.destroy();
    impl->solarWindLayer.destroy();
    impl->faradayLayer.destroy();
    impl->refShells.destroy();
    impl->geospace.destroy();
    impl->magnetosphere.destroy();
    impl->vanAllen.destroy();
    impl->westFord.destroy();
    impl->wsprArcs.destroy();
    impl->cme.destroy();
    impl->whistlers.destroy();
    impl->satLayer.destroy();
    impl->auroraLayer.destroy();
    impl->auroraCurtains.destroy();
    impl->swRiver.destroy();
    impl->helio.destroy();
    impl->helioProbes.destroy();
    impl->hfTrace.destroy();
    impl->solarPanel.shutdown();   // Lote 4B: texturas propias, contexto vivo

    if (impl->quadVAO) { glDeleteVertexArrays(1, &impl->quadVAO); impl->quadVAO = 0; }
    if (impl->quadVBO) { glDeleteBuffers(1, &impl->quadVBO); impl->quadVBO = 0; }
    impl->sceneFBO.destroy();
    impl->limbFBO.destroy();
    for (auto& fb : impl->bloomFBO) fb.destroy();
    for (auto& fb : impl->bloomMipFBO) fb.destroy();
    impl->compFBO.destroy();
    for (auto& fb : impl->histFBO) fb.destroy();

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    if (window) { glfwDestroyWindow(window); window = nullptr; }
    glfwTerminate();

    delete impl;
    impl = nullptr;
}
