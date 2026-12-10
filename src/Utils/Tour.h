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
// Duracion total 120 s (24 paradas x 5 s).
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
};

inline int count() { return 24; }

inline const Stop& stop(int i) {
    static const Stop k[24] = {
        // 1. Tierra y terminador.
        {"earth", "Tierra y terminador",
         "Earth and terminator",
         "La linea dia-noche: la ionosfera despierta con el Sol y decae de noche.",
         "The day-night line: the ionosphere wakes with the Sun and decays at night.",
         5.0f, 0.25f, 0.0f, 3.2f, "showTerminator 1", false, true},
        // 2. Atmosfera y estrellas.
        {"atmosphere", "Atmosfera y estrellas",
         "Atmosphere and stars",
         "Atmosfera aproximada (declarada) y fondo estelar.",
         "Approximate atmosphere (declared) and star background.",
         5.0f, 0.15f, 0.5f, 2.0f, "showAtmosphere 1\nshowStars 1", false, true},
        // 3. Greyline.
        {"greyline", "Greyline",
         "Greyline",
         "Frontera crepuscular: donde la ionosfera cambia de regimen.",
         "Twilight boundary: where the ionosphere changes regime.",
         5.0f, 0.10f, 1.0f, 1.8f, "greylineVisible 1", false, true},
        // 4. Concha TEC.
        {"tec", "Concha TEC",
         "TEC shell",
         "Contenido total de electrones (GloTEC real) sobre el globo.",
         "Total electron content (real GloTEC) over the globe.",
         5.0f, 0.30f, 1.4f, 4.5f, "tecVisible 1", false, true},
        // 5. Columna TEC y corte.
        {"tecslice", "Columna TEC y corte",
         "TEC column and slice",
         "Columna y corte vertical del mismo dato, para leer alturas.",
         "Column and vertical slice of the same data, to read altitudes.",
         5.0f, 0.20f, 1.8f, 3.0f, "tecColVisible 1\nsliceOn 1", false, true},
        // 6. GIRO.
        {"giro", "Ionosondas GIRO",
         "GIRO ionosondes",
         "Estaciones reales que alimentan los modelos foF2/hmF2.",
         "Real stations feeding the foF2/hmF2 models.",
         5.0f, 0.20f, 2.2f, 3.5f, "giroStationsVisible 1", false, true},
        // 7. Anomalia ecuatorial.
        {"equatorial", "Anomalia ecuatorial",
         "Equatorial anomaly",
         "Dos crestas de densidad a +-15 grados del ecuador magnetico.",
         "Two density crests at +-15 degrees of the magnetic equator.",
         5.0f, 0.00f, 2.6f, 2.4f, "tecVisible 1", false, true},
        // 8. Aurora.
        {"aurora", "Ovalo auroral",
         "Auroral oval",
         "El ovulo se aviva con Kp alto y Bz sur (Ovation real).",
         "The oval brightens with high Kp and southward Bz (real Ovation).",
         5.0f, 1.20f, 3.0f, 3.0f, "auroraVisible 1", false, true},
        // 9. Curtains.
        {"curtains", "Cortinas de aurora",
         "Aurora curtains",
         "Geometria 3D del ovalo; se limpia si el dato es invalido.",
         "3D geometry of the oval; cleared when the data is invalid.",
         5.0f, 1.20f, 3.4f, 3.5f, "auroraCurtainsEnabled 1", false, true},
        // 10. Rio de viento solar.
        {"river", "Rio de viento solar",
         "Solar wind river",
         "Particulas desviadas por la magnetopausa Shue (modelo declarado).",
         "Particles deflected by the Shue magnetopause (declared model).",
         5.0f, 0.20f, 0.0f, 8.0f, "swRiverVisible 1", false, true},
        // 11. Magnetopausa.
        {"magnetopause", "Magnetopausa Shue",
         "Shue magnetopause",
         "Cavidad diurna Shue-1998; sin cola real (fuera de alcance).",
         "Shue-1998 dayside cavity; no real tail (out of scope).",
         5.0f, 0.30f, 0.4f, 10.0f, "magnetosphereVisible 1", false, true},
        // 12. Cuspide/funnel (experimental).
        {"funnel", "Cuspide y funnel (experimental)",
         "Cusp and funnel (experimental)",
         "Overlay declarado hacia la boca de la cuspide: geometria, no MHD.",
         "Declared overlay towards the cusp mouth: geometry, not MHD.",
         5.0f, 0.50f, 1.2f, 6.0f, "magnetosphereMouthFunnel 1", false, true},
        // 13. Lineas de campo v2.
        {"fieldlinev2", "Lineas de campo v2 (modelo)",
         "Field lines v2 (model)",
         "Modelo dipolar + B_eff; cerradas naranja, separatriz cian.",
         "Dipole + B_eff model; closed orange, separatrix cyan.",
         5.0f, 0.30f, 0.8f, 10.0f, "magnetosphereFieldLineV2 1\nthickFieldLines 1", false, true},
        // 14. Van Allen.
        {"vanallen", "Cinturones de Van Allen",
         "Van Allen belts",
         "Estructura dipolar ilustrativa de los cinturones.",
         "Illustrative dipolar structure of the belts.",
         5.0f, 0.40f, 1.6f, 6.0f, "vanAllenVisible 1", false, true},
        // 15. Rejillas de referencia.
        {"refshells", "Rejillas de referencia",
         "Reference shells",
         "Cascaras de referencia para situar alturas.",
         "Reference shells to place altitudes.",
         5.0f, 0.30f, 2.0f, 5.0f, "refShellsVisible 1", false, true},
        // 16. Anillo Dst y electrojet.
        {"stormring", "Anillo Dst y electrojet",
         "Dst ring and electrojet",
         "Corriente de anillo y electrojet equatorial (indices reales).",
         "Ring current and equatorial electrojet (real indices).",
         5.0f, 0.30f, 2.4f, 5.0f, "dstRingVisible 1\nelectrojetVisible 1", false, true},
        // 17. Satelites.
        {"satellites", "Catalogo de satelites",
         "Satellite catalogue",
         "TLE reales de CelesTrak orbitando el globo.",
         "Real CelesTrak TLEs orbiting the globe.",
         5.0f, 0.20f, 2.8f, 3.0f, "satellitesVisible 1", false, true},
        // 18. CME.
        {"cme", "Frente de CME",
         "CME front",
         "Frente de eyeccion solar de modelo ENLIL cuando hay evento.",
         "ENLIL solar ejection front when there is an event.",
         5.0f, 0.20f, 3.2f, 15.0f, "cmeLayerVisible 1", false, true},
        // 19. HF.
        {"hf", "Ruta HF",
         "HF path",
         "Ruta de propagacion HF multi-salto (MUF/LUF reales).",
         "Multi-hop HF propagation path (real MUF/LUF).",
         5.0f, 0.20f, 3.6f, 5.0f, "hfTraceVisible 1\ndLayerEnabled 1", false, true},
        // 20. Whistlers y West Ford.
        {"whistlers", "Whistlers y anillo West Ford",
         "Whistlers and West Ford ring",
         "Sprites/whistlers y el anillo de dipolos de 1963.",
         "Sprites/whistlers and the 1963 dipole ring.",
         5.0f, 0.30f, 4.0f, 4.0f, "whistlerVisible 1\nwestFordVisible 1", false, true},
        // 21. Sol y Luna.
        {"sunmoon", "Sol y Luna",
         "Sun and Moon",
         "Textura solar real y cruce de la Luna sobre el disco.",
         "Real solar texture and Moon crossing the disc.",
         5.0f, 0.10f, 4.4f, 3.5f, "sunVisible 1\nmoonCrossingEnabled 1", false, true},
        // 22. Plasma y sondas (heliosfera).
        {"heliosphere", "Plasma y sondas",
         "Plasma and probes",
         "Vista heliosferica con plasma y marcadores de sondas.",
         "Heliospheric view with plasma and probe markers.",
         5.0f, 0.30f, 4.8f, 20.0f, "plasmaEnabled 1\nprobeMarkersEnabled 1\nheliosphereView 1", false, true},
        // 23. Replay temporal.
        {"replay", "Replay temporal",
         "Time replay",
         "Reproductor del historico: el mismo dato en otro instante.",
         "History player: the same data at another instant.",
         5.0f, 0.10f, 5.2f, 3.5f, "heliosphereView 0", true, true},
        // 24. Cierre: apagar todo y volver.
        {"close", "Fin del recorrido",
         "End of the tour",
         "Se apagan las capas del tour. La camara queda a tu disposicion.",
         "Tour layers are switched off. The camera is yours.",
         5.0f, 0.25f, 5.6f, 3.2f,
         "showTerminator 0\nshowAtmosphere 0\nshowStars 0\ngreylineVisible 0\n"
         "tecVisible 0\ntecColVisible 0\nsliceOn 0\ngiroStationsVisible 0\n"
         "auroraVisible 0\nauroraCurtainsEnabled 0\nswRiverVisible 0\n"
         "magnetosphereVisible 0\nmagnetosphereMouthFunnel 0\n"
         "magnetosphereFieldLineV2 0\nthickFieldLines 0\nvanAllenVisible 0\n"
         "refShellsVisible 0\ndstRingVisible 0\nelectrojetVisible 0\n"
         "satellitesVisible 0\ncmeLayerVisible 0\nhfTraceVisible 0\n"
         "dLayerEnabled 0\nwhistlerVisible 0\nwestFordVisible 0\n"
         "sunVisible 0\nmoonCrossingEnabled 0\nplasmaEnabled 0\n"
         "probeMarkersEnabled 0",
         false, true},
    };
    return k[i < 0 ? 0 : (i >= 24 ? 23 : i)];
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
