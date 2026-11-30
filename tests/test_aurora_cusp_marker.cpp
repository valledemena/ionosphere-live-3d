// DW.70-P3: oros marcador ENTRADA MODELO separado + OFF + honestidad.
#include "Utils/AuroraCuspMarker.h"
#include "Ionosphere/SolarWindRiverSim.h"
#include <cstdio>
#include <string>

static int fail = 0;
static void check(const char* w, bool ok) { if (!ok) ++fail; std::printf("  %-72s [%s]\n", w, ok ? "OK" : "FAIL"); }

int main() {
    // pie P2 measurable sintetico
    swt::FootResult fr;
    fr.measurable = true;
    fr.footTierra = glm::dvec3(0.1, 0.2, 1.0);
    fr.geoLatDeg = 55.0; fr.geoLonDeg = 10.0; fr.geoAltKm = 120.0;
    fr.magneticLatDeg = 74.0; fr.L = 6.6; fr.hFootKm = 120.0;

    // C1 estricto
    check("sin captura -> sin marcador", !cuspaurora::markerFromFoot(false, fr, 0).active);
    swt::FootResult bad; bad.measurable = false;
    check("sin pie P2 measurable -> sin marcador", !cuspaurora::markerFromFoot(true, bad, 0).active);
    check("sin capturas sin marcador", !cuspaurora::markerFromFoot(false, bad, 0).active);

    cuspaurora::CuspMarker m = cuspaurora::markerFromFoot(true, fr, 7);
    check("captura + pie P2 -> marcador activo", m.active);
    check("id particula", m.particleId == 7);
    check("pie Tierra + geo + magnetica", m.geoLatDeg == 55.0 && m.magneticLatDeg == 74.0 && m.L == 6.6 && m.hFootKm == 120.0);
    check("geo alt", m.geoAltKm == 120.0);

    // C2 honestidad: no OVATION, no dentro oval, no modula, no medido
    check("no ovationDerived", !m.ovationDerived);
    check("no insideOvalOvation", !m.insideOvalOvation);
    check("no modulatesCurtain (a no)", !m.modulatesCurtain);
    check("no measured (no aurora medida)", !m.measured);
    check("etiqueta entrada modelo", std::string(m.label) == "entrada modelo");
    check("tag modelo parametrico no dato", std::string(m.tag).find("modelo parametrico") != std::string::npos);
    check("kOvationThreshold=8", cuspaurora::kOvationThreshold == 8.0f);

    // C3 no reintroduce precipitacion (solo visual/etiquetado); flag OFF
    swriver::RiverSim sim;
    check("cuspAuroraMode OFF por defecto", !sim.cuspAuroraMode());
    check("markerCount 0 con flag OFF", sim.markerCount() == 0);
    sim.setCuspAuroraMode(true);
    check("cuspAuroraMode ON", sim.cuspAuroraMode());
    // sin capturas/P2 no hay marcadores aunque ON
    check("sin capturas sin marcador (ON)", sim.markerCount() == 0);
    // Condicion1 verificador: P3 exige P2 fieldAligned vigente
    check("cuspAuroraMode ON sin fieldAligned (P2) -> sin marcador", !sim.fieldAligned() && sim.markerCount() == 0);
    sim.setFieldAligned(true);
    check("fieldAligned ON sin captura -> sin marcador", sim.markerCount() == 0);
    sim.setFieldAligned(false);   // apagar P2 limpia pie
    check("apagar P2 (fieldAligned OFF) -> sin marcador", !sim.fieldAligned() && sim.markerCount() == 0);

    // OFF byte-id + P2 independiente + no toca OVATION
    {
        const float dt=1.0f/60.0f, speed=400.0f, bz=-5.0f;
        const float density = 2.0f / (1.6726e-6f * speed * speed);
        swriver::RiverSim a, b;
        a.setCuspEntry(true); b.setCuspEntry(true);
        a.setSunDirection(glm::vec3(1,0,0)); b.setSunDirection(glm::vec3(1,0,0));
        glm::vec3 ax(0.0f,1.0f,0.0f); a.setDipoleAxis(ax); b.setDipoleAxis(ax);
        a.setCuspAuroraMode(false); b.setCuspAuroraMode(true);   // P3 OFF vs ON
        for (int s=0;s<600;++s){ a.step(dt,speed,density,bz); b.step(dt,speed,density,bz); }
        bool same=true;
        for (int i=0;i<swriver::kCount*3;++i) if (a.positions()[i]!=b.positions()[i]) same=false;
        check("P3 ON no cambia el rio (byte-id)", same);
        check("P3 N_cap igual OFF vs ON (sin RNG)", a.capturedCount()==b.capturedCount());
    }
    // determinismo marcador (mismo input -> misma salida)
    {
        cuspaurora::CuspMarker x=cuspaurora::markerFromFoot(true, fr, 7);
        cuspaurora::CuspMarker y=cuspaurora::markerFromFoot(true, fr, 7);
        check("marcador determinista", x.active==y.active && x.geoLatDeg==y.geoLatDeg && x.L==y.L);
    }

    std::printf("\n%d fallos\n", fail);
    return fail == 0 ? 0 : 1;
}
