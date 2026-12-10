#pragma once
// TOUR v2 - recorrido guiado declarativo: descubre las capas una a una con su
// camara/modo de visualizacion. PURO (sin GL, sin red, sin estado global): el
// reloj y la aplicacion de efectos los lleva App.
//
// Cada parada declara:
// - camara objetivo {rx, ry, dist} (se interpola suave desde la anterior),
// - `apply`: lineas en SINTAXIS de settings.cfg (mismo vocabulario que el
//   fichero real, aplicadas en memoria por App::applySettingsLines: cero
//   mapeo duplicado),
// - `replay`: activa el modo replay temporal en esa parada,
// - `capture`: guarda un PNG de la parada (evidencia) al llegar a la pose.
//
// Al arrancar (tecla T) se aplica `initialReset()`: TODO apagado, para partir
// de un estado limpio. Orden: primero lo barato (atmosfera, terminador,
// estrellas, auroras), luego ionosfera/volumen, y al final lo pesado:
// satelites y despues rio de viento solar, magnetopausa, funnel y lineas de
// campo (camara alejada).
#include <string>
#include <vector>

namespace tour {

struct Stop {
    const char* id;
    const char* titleEs;
    const char* titleEn;
    const char* textEs;
    const char* textEn;
    float dur;           // segundos
    float rx, ry, dist;  // pose objetivo de camara
    const char* apply;   // lineas settings.cfg separadas por '\n' ("" = nada)
    bool replay;         // activa replay temporal
    bool capture;        // captura PNG de evidencia
    int explodeMode = 0; // 0=nada, 1=rampa 1..5, 2=oscila 1..5 y acaba en 5
    bool spin = false;   // gira el globo mientras se muestra la capa
};

// Apagado de todas las capas del recorrido (inicio y cierre).
#define TOUR_ALL_OFF \
    "showTerminator 0\nshowAtmosphere 0\nshowStars 0\ngreylineVisible 0\n" \
    "tecVisible 0\ntecColVisible 0\nsliceOn 0\ngiroStationsVisible 0\n" \
    "auroraVisible 0\nauroraCurtainsEnabled 0\nswRiverVisible 0\n" \
    "magnetosphereVisible 0\nmagnetosphereMouthFunnel 0\n" \
    "magnetosphereFieldLineV2 0\nthickFieldLines 0\nvanAllenVisible 0\n" \
    "refShellsVisible 0\ndstRingVisible 0\nelectrojetVisible 0\n" \
    "satellitesVisible 0\ncmeLayerVisible 0\nhfTraceVisible 0\n" \
    "dLayerEnabled 0\nwhistlerVisible 0\nwestFordVisible 0\n" \
    "sunVisible 0\nmoonCrossingEnabled 0\nplasmaEnabled 0\n" \
    "probeMarkersEnabled 0\nheliosphereView 0\n" \
    "volumeVisible 0\nisoBands 0\npeakShellVisible 0\nouterShell 0\n" \
    "wsprArcsVisible 0\nfaradayVisible 0\nswArrowsVisible 0\n" \
    "es3dEnabled 0\ntoiEnabled 0\ninstancedParticles 0\nwindStateMode 0\n" \
    "tfSimulation 0\n"

inline const char* initialReset() { return TOUR_ALL_OFF; }

inline std::vector<std::string> splitLines(const char* text) {
    std::vector<std::string> out;
    std::string one;
    for (const char* c = text; c && *c; ++c) {
        if (*c == '\n') {
            if (!one.empty()) out.push_back(one);
            one.clear();
        } else {
            one.push_back(*c);
        }
    }
    if (!one.empty()) out.push_back(one);
    return out;
}

inline int count() { return 25; }

inline const Stop& stop(int i) {
    static const Stop k[25] = {
        // 0. Aurora polo NORTE (contexto barato ya encendido).
        {"aurora_n", "Aurora, polo norte",
         "Aurora, north pole",
         "Contexto minimo (atmosfera, terminador, estrellas, greyline) y el "
         "ovalo auroral visto sobre el polo norte (Ovation real).",
         "Minimal context (atmosphere, terminator, stars, greyline) and the "
         "auroral oval seen over the north pole (real Ovation).",
         4.5f, 1.25f, 0.2f, 2.6f,
         "showAtmosphere 1\nshowTerminator 1\nshowStars 1\ngreylineVisible 1\n"
         "auroraVisible 1", false, true},
        // 1. Aurora polo SUR.
        {"aurora_s", "Aurora, polo sur",
         "Aurora, south pole",
         "El mismo ovalo desde el polo sur: la aurora es simetrica en ambos hemisferios.",
         "The same oval from the south pole: aurora is symmetric in both hemispheres.",
         4.0f, -1.25f, 0.6f, 2.6f, "auroraVisible 1", false, true},
        // 2. Cortinas (ambos polos).
        {"curtains", "Cortinas de aurora",
         "Aurora curtains",
         "Geometria 3D del ovalo; se limpia si el dato es invalido.",
         "3D geometry of the oval; cleared when the data is invalid.",
         4.5f, 0.35f, 1.0f, 3.5f, "auroraCurtainsEnabled 1", false, true},
        // 3. Ambas auroras tras las cortinas (polo norte + sur a la vez).
        {"aurora_both", "Aurora, ambos polos",
         "Aurora, both poles",
         "Los dos ovalos a la vez, despues de las cortinas.",
         "Both ovals at once, after the curtains.",
         4.0f, 0.70f, 1.4f, 4.0f, "auroraVisible 1", false, true},
        // 2. Ruta HF (justo tras las cortinas del ovalo).
        {"hf", "Ruta HF",
         "HF path",
         "Ruta de propagacion HF multi-salto (MUF/LUF reales) y capa D.",
         "Multi-hop HF propagation path (real MUF/LUF) and D layer.",
         5.0f, 0.20f, 0.6f, 5.0f,
         "hfTraceVisible 1\ndLayerEnabled 1\nhfTx EB040\nhfRx CB53N",
         false, true, 1, true},
        // 3. Concha TEC.
        {"tec", "Concha TEC",
         "TEC shell",
         "Contenido total de electrones (GloTEC real) sobre el globo.",
         "Total electron content (real GloTEC) over the globe.",
         5.0f, 0.30f, 0.9f, 4.5f,
         "tecVisible 1\nouterShell 1\nstormSwell 1\nreliefOn 1\nreliefAmp 0.10",
         false, true, 2, true},
        // 4. Densidad volumetrica.
        {"volume", "Densidad volumetrica",
         "Volumetric density",
         "Volumen de densidad ionosferica (modelo declarado) en 3D.",
         "Ionospheric density volume (declared model) in 3D.",
         5.0f, 0.30f, 1.2f, 4.0f, "volumeVisible 1", false, true},
        // 5. Iso-bandas.
        {"isobands", "Iso-bandas",
         "Iso bands",
         "Bandas de nivel sobre el volumen: contornos en vez de nube.",
         "Level bands over the volume: contours instead of a cloud.",
         5.0f, 0.30f, 1.5f, 4.0f, "isoBands 1", false, true, 2, true},
        // 6. Columna y corte.
        {"tecslice", "Columna TEC y corte",
         "TEC column and slice",
         "Columna y corte vertical del mismo dato, para leer alturas.",
         "Column and vertical slice of the same data, to read altitudes.",
         5.0f, 0.55f, -0.35f, 2.2f, "tecColVisible 1\nsliceOn 1", false, true},
        // 7. GIRO.
        {"giro", "Ionosondas GIRO",
         "GIRO ionosondes",
         "Estaciones reales que alimentan los modelos foF2/hmF2.",
         "Real stations feeding the foF2/hmF2 models.",
         5.0f, 0.55f, -0.35f, 2.6f,
         "giroStationsVisible 1\ngiroPointSize 30", false, true},
        // 8. Anomalia ecuatorial.
        {"equatorial", "Anomalia ecuatorial",
         "Equatorial anomaly",
         "Dos crestas de densidad a +-15 grados del ecuador magnetico.",
         "Two density crests at +-15 degrees of the magnetic equator.",
         5.0f, 0.00f, 2.4f, 2.4f, "tecVisible 1", false, true},
        // 9. Van Allen.
        {"refshells", "Rejillas de referencia",
         "Reference shells",
         "Cascaras de referencia para situar alturas.",
         "Reference shells to place altitudes.",
         5.0f, 0.30f, 3.0f, 8.0f, "refShellsVisible 1", false, true},
        // 10. Rejillas de referencia.
        {"vanallen", "Cinturones de Van Allen",
         "Van Allen belts",
         "Estructura dipolar ilustrativa de los cinturones.",
         "Illustrative dipolar structure of the belts.",
         5.0f, 0.40f, 2.7f, 8.0f, "vanAllenVisible 1", false, true},
        // 11. Anillo Dst y electrojet.
        {"stormring", "Anillo Dst y electrojet",
         "Dst ring and electrojet",
         "Corriente de anillo y electrojet equatorial (indices reales).",
         "Ring current and equatorial electrojet (real indices).",
         5.0f, 0.30f, 3.3f, 6.0f, "dstRingVisible 1\nelectrojetVisible 1", false, true},
        // 12. Whistlers y West Ford.
        {"whistlers", "Whistlers y anillo West Ford",
         "Whistlers and West Ford ring",
         "Sprites/whistlers y el anillo de dipolos de 1963.",
         "Sprites/whistlers and the 1963 dipole ring.",
         5.0f, 0.30f, 3.6f, 4.0f, "whistlerVisible 1\nwestFordVisible 1", false, true},
        // 13. Sol y Luna.
        {"sunmoon", "Sol y Luna",
         "Sun and Moon",
         "Textura solar real y cruce de la Luna sobre el disco.",
         "Real solar texture and Moon crossing the disc.",
         5.0f, 0.10f, 3.9f, 3.5f,
         "sunVisible 1\nmoonCrossingEnabled 1\nsunProduct 1", false, true},
        // 14. Plasma y sondas (heliosfera, camara muy alejada).
        {"heliosphere", "Plasma y sondas",
         "Plasma and probes",
         "Vista heliosferica con plasma y marcadores de sondas.",
         "Heliospheric view with plasma and probe markers.",
         5.0f, 0.30f, 4.2f, 25.0f,
         "plasmaEnabled 1\nprobeMarkersEnabled 1\nheliosphereView 1", false, true},
        // 15. Replay temporal.
        {"replay", "Replay temporal",
         "Time replay",
         "Reproductor del historico: el mismo dato en otro instante.",
         "History player: the same data at another instant.",
         5.0f, 0.10f, 4.4f, 4.0f, "heliosphereView 0", true, true},
        // 16. Satelites (recarga fuerte; penultimo bloque).
        {"satellites", "Catalogo de satelites",
         "Satellite catalogue",
         "TLE reales de CelesTrak orbitando el globo. Es la capa que mas "
         "recarga, por eso va al final del bloque ligero.",
         "Real CelesTrak TLEs orbiting the globe. The heaviest layer, hence "
         "at the end of the light block.",
         8.0f, 0.20f, 4.6f, 3.0f, "satellitesVisible 1", false, true},
        // 17. Rio de viento solar (bloque final, camara alejada).
        {"river", "Rio de viento solar",
         "Solar wind river",
         "Particulas desviadas por la magnetopausa Shue (modelo declarado).",
         "Particles deflected by the Shue magnetopause (declared model).",
         6.0f, 0.20f, 0.0f, 8.0f, "swRiverVisible 1", false, true},
        // 18. Magnetopausa.
        {"magnetopause", "Magnetopausa Shue",
         "Shue magnetopause",
         "Cavidad diurna Shue-1998; sin cola real (fuera de alcance).",
         "Shue-1998 dayside cavity; no real tail (out of scope).",
         6.0f, 0.30f, 0.4f, 16.0f, "magnetosphereVisible 1", false, true},
        // 19. Cuspide/funnel (experimental).
        {"funnel", "Cuspide y funnel (experimental)",
         "Cusp and funnel (experimental)",
         "Overlay declarado hacia la boca de la cuspide: geometria, no MHD.",
         "Declared overlay towards the cusp mouth: geometry, not MHD.",
         6.0f, 0.50f, 0.8f, 10.0f, "magnetosphereMouthFunnel 1", false, true},
        // 20. Lineas de campo v2 (vista amplia).
        {"fieldlinev2", "Lineas de campo v2 (modelo)",
         "Field lines v2 (model)",
         "Modelo dipolar + B_eff; cerradas naranja, separatriz cian.",
         "Dipole + B_eff model; closed orange, separatrix cyan.",
         6.0f, 0.30f, 1.2f, 16.0f,
         "magnetosphereFieldLineV2 1\nthickFieldLines 1", false, true},
        // 21. Vista global: gira y se aleja para ver el conjunto.
        {"overview", "Vista global",
         "Global view",
         "La camara gira y se aleja para observar todo el conjunto.",
         "The camera turns and pulls back to see the whole picture.",
         6.0f, 0.60f, 3.0f, 38.0f,
         "magnetosphereFieldLineV2 1\nthickFieldLines 1", false, true},
        // 22. Cierre.
        {"close", "Fin del recorrido",
         "End of the tour",
         "Se apagan las capas del tour. La camara queda a tu disposicion.",
         "Tour layers are switched off. The camera is yours.",
         4.0f, 0.25f, 1.6f, 3.2f, TOUR_ALL_OFF, false, true},
    };
    return k[i < 0 ? 0 : (i >= 25 ? 24 : i)];
}

inline float total() {
    float t = 0.0f;
    for (int i = 0; i < count(); ++i) t += stop(i).dur;
    return t;
}

struct State {
    int index;       // parada activa 0..count-1
    float localT;    // tiempo dentro de la parada
    float rx, ry, dist;  // pose interpolada (suave desde la parada anterior)
    bool done;
};

// Pose inicial (parada -1 implicita: la de arranque de la app).
inline void startPose(float& rx, float& ry, float& dist) {
    rx = 0.0f;
    ry = 0.0f;
    dist = 3.2f;
}

inline float smooth(float u) {
    if (u <= 0.0f) return 0.0f;
    if (u >= 1.0f) return 1.0f;
    return u * u * (3.0f - 2.0f * u);
}

// t -> estado. Interpolacion suave entre la pose de la parada anterior y la
// actual dentro de cada tramo (sin saltos).
inline State eval(float t) {
    float acc = 0.0f;
    float pRx, pRy, pDist;
    startPose(pRx, pRy, pDist);
    if (t <= 0.0f) return {0, 0.0f, pRx, pRy, pDist, false};
    for (int i = 0; i < count(); ++i) {
        const Stop& s = stop(i);
        if (t < acc + s.dur) {
            const float u = smooth((t - acc) / s.dur);
            return {i, t - acc,
                    pRx + (s.rx - pRx) * u,
                    pRy + (s.ry - pRy) * u,
                    pDist + (s.dist - pDist) * u,
                    false};
        }
        acc += s.dur;
        pRx = s.rx;
        pRy = s.ry;
        pDist = s.dist;
    }
    const Stop& last = stop(count() - 1);
    return {count() - 1, last.dur, last.rx, last.ry, last.dist, true};
}

}  // namespace tour
