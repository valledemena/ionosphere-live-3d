#pragma once
#include "Data/ShueMath.h"
#include "Utils/SolarWindCusp.h"
#include "Utils/SolarWindTransport.h"
#include "Utils/AuroraCuspMarker.h"
#include "Utils/CuspVisual.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Rio de viento solar: las 400 particulas del demo web (IonosphereScene.tsx,
// bloque "W-4 #4"), sin OpenGL para poder testearlas.
//
// Marco de trabajo: SOLAR, +x hacia el Sol, 1 unidad = 1 R_E. El llamante rota
// el resultado a espacio de mundo con la direccion solar viva.
//
// Reglas (portadas tal cual, incluida la exageracion declarada):
//   nacimiento   x = 18 - rand*43          -> x en (-25, 18]
//                (y,z) = sqrt(rand)*12 repartidos en un circulo
//   deriva       x -= (v / 6371) * 60 * dt
//   obstaculo    si r < r_Shue(theta)*0.98 se escala (y,z) por ese factor
//   reciclado    si x < -28 vuelve a nacer en x = 18
//
// El factor x60 es una EXAGERACION VISUAL declarada en la web (a 400 km/s el
// flujo real cruzaria 43 R_E en 11 min). La fisica esta en la superficie de
// Shue (shuemath), que es la que decide cuanto se desvia el flujo; el color si
// es fisico (velocidad, Bz y densidad reales).
//
// El clamp escala SOLO (y,z), no x: la particula conserva su posicion a lo
// largo del flujo y se abre lateralmente alrededor de la cavidad. Es el
// comportamiento de la web, no un error de port.
//
// Determinismo: PRNG mulberry32 con semilla fija (la web usa Math.random). Con
// la misma secuencia de dt y viento el rio es reproducible.
namespace swriver {

constexpr int kCount = 400;
constexpr float kSpawnX = 18.0f;        // boca del rio, lado dia
constexpr float kSpawnSpan = 43.0f;     // x = 18 - rand*43
constexpr float kSpawnRadius = 12.0f;   // radio maximo del chorro al nacer
constexpr float kRecycleX = -28.0f;     // se recicla al pasar la cola
constexpr float kExaggeration = 60.0f;  // x60 declarado (ver cabecera)
constexpr float kKmPerEarthRadius = 6371.0f;
constexpr float kClearance = 0.98f;     // 98% del radio de Shue
constexpr uint32_t kSeed = 0x5EED1963u;

constexpr float kPi = 3.14159265358979323846f;

// LCG determinista mulberry32, identico al de la demo web (y al de
// WestFordRing): aritmetica de 32 bits con envolvente, salida en [0,1).
struct Mulberry32 {
    uint32_t a = kSeed;

    float next() {
        a += 0x6d2b79f5u;
        uint32_t t = a;
        t = (t ^ (t >> 15)) * (t | 1u);
        t ^= t + (t ^ (t >> 7)) * (t | 61u);
        return (float)((t ^ (t >> 14)) / 4294967296.0);
    }
};

// Desplazamiento por frame en R_E (v[km/s] -> R_E/s * dt * 60 declarado).
inline float stepLength(float dt, float speedKms) {
    if (!(dt > 0.0f) || !(speedKms > 0.0f)) return 0.0f;
    return (speedKms / kKmPerEarthRadius) * kExaggeration * dt;
}

// Factor de empuje radial (>1 si la particula esta dentro de la cavidad) que se
// aplica a (y,z). 1 = ya esta fuera, no se toca. theta se mide desde +x (sol),
// igual que en la web.
inline float obstaclePush(float x, float y, float z, float bzNT, float dpNPa) {
    const float r = std::sqrt(x * x + y * y + z * z);
    if (!(r > 1e-6f) || !std::isfinite(r)) return 1.0f;
    const float c = std::min(1.0f, std::max(-1.0f, x / r));
    const float theta = std::acos(c);
    const float rmp = shuemath::radius(theta, bzNT, dpNPa) * kClearance;
    if (!std::isfinite(rmp) || !(rmp > 0.0f)) return 1.0f;
    if (!(r < rmp)) return 1.0f;
    const float push = rmp / r;
    return std::isfinite(push) ? push : 1.0f;
}

class RiverSim {
public:
    RiverSim() { reset(kSeed); }

    // Reinicia las 400 particulas con la distribucion inicial de la web.
    void reset(uint32_t seed = kSeed) {
        rng_.a = seed;
        for (int i = 0; i < kCount; ++i) { respawn(i); captured_[i] = false; tested_[i] = false;
            testedMlat_[i] = 0.0f; testedMlt_[i] = 0.0f; testedInWindow_[i] = false;
            testedMouthDN_[i] = -1.0f; testedMouthDS_[i] = -1.0f;
            hasEntrySm_[i] = false; entrySm_[i] = glm::dvec3(0.0);
            footMeas_[i] = false; footRes_[i] = swt::FootResult{}; }
    }

    // Avanza el rio. dt en segundos (el llamante lo acota), viento en sus
    // unidades habituales (km/s, cm^-3, nT). dt <= 0 no mueve nada.
    // DW.68-P1: setters solo afectan si cuspEnabled_ esta activo.
    void setCuspEntry(bool on) {
        cuspEnabled_ = on;
        if (!on) {  // V-H1: OFF debe restaurar estado limpio (byte-id tras toggle)
            for (int i = 0; i < kCount; ++i) {
                captured_[i] = false;
                tested_[i] = false;
                testedMlat_[i] = 0.0f;
                testedMlt_[i] = 0.0f;
                testedInWindow_[i] = false;
                testedMouthDN_[i] = -1.0f; testedMouthDS_[i] = -1.0f;
                hasEntrySm_[i] = false; entrySm_[i] = glm::dvec3(0.0);
                footMeas_[i] = false;
                footRes_[i] = swt::FootResult{};
            }
        }
    }
    bool cuspEntry() const { return cuspEnabled_; }
    void setSunDirection(const glm::vec3& s) { sunDir_ = glm::normalize(s); }
    // A-F5: rotación sim->world (Tierra). Partículas en sim-space; marcos mag en Tierra.
    void setRotation(const glm::mat3& r) { rot_ = r; }
    void setDipoleAxis(const glm::vec3& m) { axis_ = glm::normalize(m); }
    int capturedCount() const {
        int n = 0;
        for (int i = 0; i < kCount; ++i) if (captured_[i]) ++n;
        return n;
    }
    const bool* capturedFlags() const { return captured_; }

    // DW.73-P1b: inWindow sobre pie REAL (observabilidad; no cambia captura).
    // Coordenadas magneticas de la particula en el momento del test, y si
    // cayo en la ventana declarada. Determinista; OFF (sin cuspEntry) -> 0.
    int testedCount() const {
        int n = 0; for (int i = 0; i < kCount; ++i) if (tested_[i]) ++n; return n;
    }
    int inWindowCount() const {
        int n = 0; for (int i = 0; i < kCount; ++i) if (tested_[i] && testedInWindow_[i]) ++n; return n;
    }
    float particleMlat(int i) const { return (i>=0 && i<kCount && tested_[i]) ? testedMlat_[i] : 0.0f; }
    float particleMlt(int i) const { return (i>=0 && i<kCount && tested_[i]) ? testedMlt_[i] : 0.0f; }
    bool particleInWindow(int i) const { return (i>=0 && i<kCount && tested_[i]) ? testedInWindow_[i] : false; }
    const float* testedMlats() const { return testedMlat_; }
    const float* testedMlts() const { return testedMlt_; }
    const bool* testedInWindows() const { return testedInWindow_; }
    // DW.74-DC-P1 obs: distancia 3D mundo a boca N/S declarada (R0*footDir), -1 si no testeada/no valida.
    float testedMouthDistN(int i) const { return (i>=0 && i<kCount && tested_[i]) ? testedMouthDN_[i] : -1.0f; }
    float testedMouthDistS(int i) const { return (i>=0 && i<kCount && tested_[i]) ? testedMouthDS_[i] : -1.0f; }

    // DW.69-P2: transporte campo-alineado. Flag OFF por defecto; OFF no
    // cambia el rio ni la RNG (byte-id). Con ON solo se calculan pies
    // aurorales para las capturadas (no se mueve el rio; no se reabre P1).
    void setFieldAligned(bool on) {
        fieldAligned_ = on;
        if (!on) {  // P2 apagado: no pie vigente; P3 no puede contar marcador
            for (int i = 0; i < kCount; ++i) { footMeas_[i] = false; footRes_[i] = swt::FootResult{}; }
        }
    }
    bool fieldAligned() const { return fieldAligned_; }
    int footprintCount() const {
        int n = 0;
        for (int i = 0; i < kCount; ++i) if (footMeas_[i]) ++n;
        return n;
    }
    bool footprintMeasurable(int i) const { return i >= 0 && i < kCount && footMeas_[i]; }
    const glm::vec3* footprints() const { return foot_; }
    const swt::FootResult& footResult(int i) const { static const swt::FootResult kEmpty{}; return (i>=0&&i<kCount)?footRes_[i]:kEmpty; }

    // DW.71-P4: presentacion visual opcional. Flag OFF por defecto; no
    // dibuja; no cambia el rio ni la RNG; no PASS visual; no toca OVATION.
    void setCuspVisualMode(bool on) { cuspVisual_ = on; }
    bool cuspVisualMode() const { return cuspVisual_; }
    // DW.86: trayectoria curva dipolar param?trica (modelo), no cin?tica.
    void setCuspFieldLineMode(bool on) { cuspFieldLine_ = on; }
    bool cuspFieldLineMode() const { return cuspFieldLine_; }
    void setCuspMouthCaptureMode(bool on) { cuspMouthCapture_ = on; }
    bool cuspMouthCaptureMode() const { return cuspMouthCapture_; }
    void setCuspMouthGuidanceMode(bool on) { cuspMouthGuidance_ = on; }
    bool cuspMouthGuidanceMode() const { return cuspMouthGuidance_; }
    bool hasEntrySm(int i) const { return i>=0 && i<kCount && hasEntrySm_[i]; }
    glm::dvec3 entrySm(int i) const { return (i>=0 && i<kCount) ? entrySm_[i] : glm::dvec3(0.0); }
    cuspvisual::VisualPlan visualPlan(int i) const {
        if (!cuspVisual_ || i < 0 || i >= kCount)
            return cuspvisual::VisualPlan{};
        const bool p2 = fieldAligned_ && footMeas_[i] && footRes_[i].measurable;
        const bool p3 = cuspAurora_ && p2;
        return cuspvisual::planFor(cuspVisual_, captured_[i], p2, p3, i);
    }

    // DW.70-P3: marcador ENTRADA MODELO separado. Flag OFF por defecto;
    // OFF no llama P3; ON solo emite marcadores; NO toca OVATION/curtain;
    // NO dibuja; sin RNG; sin pie P2 measurable no marcador.
    void setCuspAuroraMode(bool on) { cuspAurora_ = on; }
    bool cuspAuroraMode() const { return cuspAurora_; }
    int markerCount() const {
        if (!cuspAurora_ || !fieldAligned_) return 0;   // P3 exige P1 + pie P2 vigente
        int n = 0;
        for (int i = 0; i < kCount; ++i)
            if (footMeas_[i] && cuspaurora::markerFromFoot(captured_[i], footRes_[i], i).active) ++n;
        return n;
    }
    cuspaurora::CuspMarker marker(int i) const {
        if (!cuspAurora_ || !fieldAligned_ || i < 0 || i >= kCount || !footMeas_[i])
            return cuspaurora::CuspMarker{};
        return cuspaurora::markerFromFoot(captured_[i], footRes_[i], i);
    }

    // DW.86: puntos Tierra para l?nea de campo dipolar (modelo param?trico).
    // Vac?o si flag OFF, no medible, o entrada inv?lida.
    std::vector<glm::vec3> fieldLineTierra(int i, int segments = 24) const {
        std::vector<glm::vec3> out;
        if (!cuspFieldLine_ || !cuspEnabled_ || i < 0 || i >= kCount) return out;
        if (!captured_[i] || !footRes_[i].measurable) return out;
        const cusp::MagFrame mf = cusp::magneticFrame(axis_);
        const swt::Frame f = swt::smFrameTierra(
            glm::dvec3(mf.m.x, mf.m.y, mf.m.z),
            glm::dvec3(sunDir_.x, sunDir_.y, sunDir_.z));
        glm::dvec3 pSm;
        if (cuspMouthCapture_ && hasEntrySm_[i]) {
            pSm = entrySm_[i];
        } else {
            const float* p = &pos_[i * 3];
            const glm::dvec3 pWorld = glm::dvec3(rot_ * glm::vec3(p[0], p[1], p[2]));
            pSm = swt::toFrame(f, pWorld);
        }
        swt::FieldLineSample fl = swt::sampleDipoleFieldLine(pSm, footRes_[i].footSm, footRes_[i].L, segments);
        if (!fl.measurable) return out;
        out.reserve(fl.pointsSm.size());
        for (const auto& sm : fl.pointsSm) {
            const glm::dvec3 tw = swt::fromFrame(f, sm);
            out.push_back(glm::vec3((float)tw.x, (float)tw.y, (float)tw.z));
        }
        return out;
    }

    void step(float dt, float speedKms, float densityCm3, float bzNT) {
        const float dist = stepLength(dt, speedKms);
        if (dist <= 0.0f) return;
        const float dp = shuemath::dynamicPressure(densityCm3, speedKms);
        // Camino OFF: identical al bundle eb6a7d6 (sin RNG extra).
        const bool doCusp = cuspEnabled_ && cusp::shueValid(bzNT, dp);
        const cusp::MagFrame frame = doCusp ? cusp::magneticFrame(axis_) : cusp::MagFrame{};
        for (int i = 0; i < kCount; ++i) {
            float* p = &pos_[i * 3];
            p[0] -= dist;
            const float push = obstaclePush(p[0], p[1], p[2], bzNT, dp);
            if (push > 1.0f) {
                p[1] *= push;
                p[2] *= push;
            }
            // DW.74-DD-P2: guiado declarado hacia boca (no MHD), solo ON, c?scara diurna.
            if (cuspMouthGuidance_ && doCusp) {
                const float rr = std::sqrt(p[0]*p[0]+p[1]*p[1]+p[2]*p[2]);
                if (rr > 1e-6f && p[0] > 0.0f) {
                    const float theta = std::acos(std::max(-1.0f, std::min(1.0f, p[0] / rr)));
                    const float rS = shuemath::radius(theta, bzNT, dp);
                    if (std::isfinite(rS) && rS > 0.0f && rr >= rS * 0.98f && rr <= rS * 1.30f) {
                        const float r0m = shuemath::r0(bzNT, dp);
                        if (std::isfinite(r0m) && r0m > 0.0f) {
                            const glm::vec3 mNw = cusp::footPoint(cusp::cuspCenterMlat(bzNT), frame, sunDir_) * r0m;
                            const glm::vec3 mSw = cusp::footPoint(-cusp::cuspCenterMlat(bzNT), frame, sunDir_) * r0m;
                            const glm::mat3 invRot = glm::transpose(rot_);
                            const glm::vec3 mN = invRot * mNw;
                            const glm::vec3 mS = invRot * mSw;
                            const glm::vec3 pp(p[0], p[1], p[2]);
                            const glm::vec3 dN = mN - pp;
                            const glm::vec3 dS = mS - pp;
                            const glm::vec3 dT = (glm::dot(dN,dN) <= glm::dot(dS,dS)) ? dN : dS;
                            const float dL = glm::length(dT);
                            if (dL > 1e-6f) {
                                const float kGuide = 0.35f; // RE/s declarado, no MHD
                                const float stepG = std::min(kGuide * dt, 0.05f);
                                const glm::vec3 g = (dT / dL) * stepG;
                                p[1] += g.y;
                                p[2] += g.z;
                                // leve ajuste x hacia magnetopausa, clampado
                                p[0] += std::max(-0.02f, std::min(0.02f, g.x));
                            }
                        }
                    }
                }
            }
            if (doCusp && !tested_[i] && push > 1.0f) {
                tested_[i] = true;
                // Pie declarado (base de la captura). DW.74-DB: marco/sun vivos.
                float mlat = 0.0f, mlt = 0.0f;
                const glm::vec3 foot = cusp::footPoint(cusp::cuspCenterMlat(bzNT), frame, sunDir_);
                cusp::magneticCoords(foot, frame, sunDir_, mlat, mlt);
                const float half = cusp::cuspWindowMltHours(bzNT) * 0.5f;
                const bool inWindow = (mlt >= 12.0f - half - cusp::kMltTolH) &&
                                      (mlt <= 12.0f + half + cusp::kMltTolH) &&
                                      (std::fabs(mlat - cusp::cuspCenterMlat(bzNT)) <= cusp::kMlatHalf);
                // DW.73-P1b: registro por particula REAL (observabilidad).
                // A-F5: part?cula en sim-space -> Tierra/world antes de marco mag.
                glm::vec3 pn = rot_ * glm::vec3(p[0], p[1], p[2]);
                const float rpn = glm::length(pn);
                float pMlat = 0.0f, pMlt = 0.0f;
                if (rpn > 1e-6f) {
                    const glm::vec3 ph = glm::normalize(pn);
                    pMlat = glm::degrees(std::asin(glm::clamp(glm::dot(ph, frame.m), -1.0f, 1.0f)));
                    const float sunA = std::atan2(glm::dot(sunDir_, frame.v), glm::dot(sunDir_, frame.u));
                    const float pA = std::atan2(glm::dot(ph, frame.v), glm::dot(ph, frame.u));
                    float t = (pA - sunA) * 12.0f / 3.14159265358979323846f + 12.0f;
                    t = std::fmod(t, 24.0f); if (t < 0.0f) t += 24.0f;
                    pMlt = t;
                }
                testedMlat_[i] = pMlat;
                testedMlt_[i] = pMlt;
                testedInWindow_[i] = (pMlt >= 12.0f - half - cusp::kMltTolH) &&
                               (pMlt <= 12.0f + half + cusp::kMltTolH) &&
                               (std::fabs(pMlat - cusp::cuspCenterMlat(bzNT)) <= cusp::kMlatHalf);
                // DW.74-DC-P1 obs: boca declarada = footDir(Lambda_c, MLT12)*r0 (aprox geom, no medida).
                const float r0m = shuemath::r0(bzNT, dp);
                float dN = -1.0f, dS = -1.0f;
                if (std::isfinite(r0m) && r0m > 0.0f) {
                    const glm::vec3 mN = cusp::footPoint(cusp::cuspCenterMlat(bzNT), frame, sunDir_) * r0m;
                    const glm::vec3 mS = cusp::footPoint(-cusp::cuspCenterMlat(bzNT), frame, sunDir_) * r0m;
                    dN = glm::length(pn - mN);
                    dS = glm::length(pn - mS);
                }
                testedMouthDN_[i] = dN;
                testedMouthDS_[i] = dS;
                // Captura: OFF = ventana MLT/MLAT + kFcap (legacy, byte-id). ON = kernel geom w(d).
                if (cuspMouthCapture_) {
                    constexpr float kMouthR = 5.0f;      // RE, declarado (obs DC-P1 PR1: near<5RE=38)
                    constexpr float kMouthFcap = 1.0f;   // declarado, no fisico
                    const float d = std::min(dN >= 0.0f ? dN : 1e9f, dS >= 0.0f ? dS : 1e9f);
                    if (d <= kMouthR) {
                        const float w = std::max(0.0f, 1.0f - d / kMouthR);
                        if (rng_.next() < w * kMouthFcap) {
                            captured_[i] = true;
                            // DW.74-DC-P1 PR3: guardar pEntrySm en captura mouth (declarado).
                            const swt::Frame fsm = swt::smFrameTierra(
                                glm::dvec3(frame.m.x, frame.m.y, frame.m.z),
                                glm::dvec3(sunDir_.x, sunDir_.y, sunDir_.z));
                            entrySm_[i] = swt::toFrame(fsm, glm::dvec3(pn.x, pn.y, pn.z));
                            hasEntrySm_[i] = true;
                        }
                    }
                } else {
                    if (inWindow && rng_.next() < cusp::kFcap) captured_[i] = true;
                }
            }
            if (p[0] < kRecycleX) { respawn(i); captured_[i] = false; tested_[i] = false;
                       testedMlat_[i] = 0.0f; testedMlt_[i] = 0.0f; testedInWindow_[i] = false;
                       testedMouthDN_[i] = -1.0f; testedMouthDS_[i] = -1.0f;
                       hasEntrySm_[i] = false; entrySm_[i] = glm::dvec3(0.0);
                       footMeas_[i] = false; footRes_[i] = swt::FootResult{}; }
        }
        if (fieldAligned_ && cuspEnabled_) computeFootprints(speedKms);
    }

    // DW.69-P2: pie auroral por transporte campo-alineado (SM dipolo grado1).
    // No altera posiciones del rio; no usa kExaggeration; sin RNG extra.
    void computeFootprints(float speedKms) {
        const cusp::MagFrame mf = cusp::magneticFrame(axis_);
        const swt::Frame f = swt::smFrameTierra(
            glm::dvec3(mf.m.x, mf.m.y, mf.m.z),
            glm::dvec3(sunDir_.x, sunDir_.y, sunDir_.z));
        for (int i = 0; i < kCount; ++i) {
            footMeas_[i] = false; footRes_[i] = swt::FootResult{};
            if (!captured_[i]) continue;
            glm::dvec3 pSm;
            if (cuspMouthCapture_ && hasEntrySm_[i]) {
                // DW.74-DC-P1 PR3: transporte desde pEntrySm (declarado, D6: dipolo puro ~85? posible).
                pSm = entrySm_[i];
            } else {
                const float* p = &pos_[i * 3];
                // A-F5: sim-space -> world/Tierra antes de toFrame(SM).
                const glm::dvec3 pWorld = glm::dvec3(rot_ * glm::vec3(p[0], p[1], p[2]));
                pSm = swt::toFrame(f, pWorld);
            }
            // velocidad real; la exageracion visual x60 del rio no se usa en P2.
            // C3 verificador: v_entry real = speedKms; fixture pure-test=400;
            // no se reclama end-to-end sin pre-registro; energia conservada declarada.
            const double vKmS = (speedKms > 0.0f) ? speedKms : swt::kVEntryKmS;
            glm::dvec3 v(0.0, 0.0, vKmS);
            swt::FootResult fr = swt::transportToFoot(pSm, v, swt::kHFootKm, &f);
            if (fr.measurable) {
                foot_[i] = glm::vec3((float)fr.footTierra.x,
                                     (float)fr.footTierra.y,
                                     (float)fr.footTierra.z);
                footMeas_[i] = true;
            }
            footRes_[i] = fr;
        }
    }

    const float* positions() const { return pos_; }
    static constexpr int count() { return kCount; }

    // Solo para tests: coloca una particula a mano.
    void setParticle(int i, float x, float y, float z) {
        if (i < 0 || i >= kCount) return;
        pos_[i * 3] = x;
        pos_[i * 3 + 1] = y;
        pos_[i * 3 + 2] = z;
    }

private:
    void respawn(int i) {
        float* p = &pos_[i * 3];
        p[0] = kSpawnX - rng_.next() * kSpawnSpan;
        const float a = rng_.next() * 2.0f * kPi;
        const float rr = std::sqrt(rng_.next()) * kSpawnRadius;
        p[1] = std::cos(a) * rr;
        p[2] = std::sin(a) * rr;
    }

    float pos_[kCount * 3] = {};
    bool captured_[kCount] = {};
    bool tested_[kCount] = {};
    // DW.73-P1b: registro por particula (observabilidad; no cambia captura).
    float testedMlat_[kCount] = {};
    float testedMlt_[kCount] = {};
    bool testedInWindow_[kCount] = {};
    float testedMouthDN_[kCount];  // DW.74-DC-P1 obs, -1 no testeada
    float testedMouthDS_[kCount];
    Mulberry32 rng_;
    bool cuspEnabled_ = false;
    glm::vec3 sunDir_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::mat3 rot_ = glm::mat3(1.0f);   // A-F5: sim->world
    glm::vec3 axis_ = glm::vec3(0.0f, 1.0f, 0.0f);
    // DW.69-P2
    bool fieldAligned_ = false;
    glm::vec3 foot_[kCount] = {};
    bool footMeas_[kCount] = {};
    swt::FootResult footRes_[kCount];
    bool cuspAurora_ = false;
    bool cuspVisual_ = false;
    bool cuspFieldLine_ = false;  // DW.86 OFF by default
    bool cuspMouthCapture_ = false; // DW.74-DC-P1 PR2 OFF by default
    bool cuspMouthGuidance_ = false; // DW.74-DD-P2 PR1 OFF by default
    bool hasEntrySm_[kCount] = {};  // DW.74-DC-P1 PR3
    glm::dvec3 entrySm_[kCount] = {};
};

}  // namespace swriver
