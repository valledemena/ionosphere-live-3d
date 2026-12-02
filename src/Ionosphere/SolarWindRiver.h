#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>

#include "SolarWindRiverSim.h"

// SolarWindRiver: rio de viento solar del demo web (IonosphereScene.tsx,
// "W-4 #4"), portado como capa propia.
//
// Son 400 particulas (GL_POINTS) que nacen en el lado dia, derivan antisolares
// a v * 60 (exageracion declarada, ver SolarWindRiverSim.h) y se abren
// lateralmente al pasar junto a la magnetopausa Shue-1998, que se evalua con
// el viento solar vivo. Al pasar x = -28 R_E se reciclan.
//
// Escala: 1 unidad = 1 R_E, sin compresion. El rio vive entre 18 y 28 R_E del
// centro, asi que con la camara pegada al globo (3 R_E) no se ve: hay que
// alejarla. El toggle de UI la aleja sola la primera vez.
//
// Dibujo: dos pasadas aditivas con el mismo VAO (nucleo 0.17 R_E / alpha 0.9 +
// halo 0.38 R_E / alpha 0.16), tamano de punto atenuado por distancia como el
// PointsMaterial con sizeAttenuation de three.js. El llamante pone el blend
// aditivo y el depth mask off; esta capa no toca ese estado.
//
// Datos: velocidad, densidad y Bz salen del adaptador de viento solar (nunca
// simulados). Sin muestra valida se conservan los defaults declarados del
// modulo (400 km/s, 5 cm^-3, Bz 0), los mismos que usa MagnetosphereLayer para
// no dibujar una cavidad absurda con Dp = 0.
class SolarWindRiver {
public:
    SolarWindRiver();
    ~SolarWindRiver();

    void init();
    void destroy();

    void setVisible(bool v);
    bool visible() const { return visible_; }
    void setInstanced(bool v);              // DW.23 V3a: flag OFF por defecto
    bool instanced() const { return instanced_; }
    void setTransformFeedback(bool v);      // DW.24 V3b: flag OFF por defecto
    bool transformFeedback() const { return tf_; }
    void setWindStateMode(bool v);          // DW.31 V12: flag OFF por defecto
    bool windStateMode() const { return windStateMode_; }
    // DW.68-P1: captura en cusp, flag OFF por defecto.
    void setCuspEntry(bool v);
    void setFieldAligned(bool v);      // DW.69-P2 OFF por defecto
    void setCuspAuroraMode(bool v);   // DW.70-P3 OFF por defecto
    void setCuspVisualMode(bool v);   // DW.71-P4b OFF por defecto
    bool cuspVisualMode() const { return cuspVisual_; }
    void setCuspFieldLineMode(bool v); // DW.86 OFF por defecto
    bool cuspFieldLineMode() const { return cuspFieldLine_; }
    // Contadores del ULTIMO render: draws GL reales emitidos por esta capa
    // (base + overlay P4b/DW.86). El gate exige declarado==medido.
    int lastFrameDrawCalls() const { return drawCalls_; }
    int visualTrailSegments() const { return trailSegments_; }
    int visualMarkerCount() const { return markerDrawn_; }
    int visualFieldLineSegments() const { return fieldLineSegments_; }
    bool cuspAuroraMode() const { return cuspAurora_; }
    int markerCount() const;
    bool fieldAligned() const { return fieldAligned_; }
    int footprintCount() const;
    bool cuspEntry() const { return cuspEnabled_; }
    void setDipoleAxis(const glm::vec3& m);
    int capturedCount() const;
    const bool* capturedFlags() const;
    static const char* windRegime(float speedKms);

    // Viento vivo. Cada valor no finito se ignora (conserva el ultimo valido).
    void setSolarWind(float speedKms, float densityCm3, float bzNT);
    void setSunDirection(const glm::vec3& sunWorld);

    // Anima el rio y sube las posiciones a GPU. dt en segundos (se acota a
    // 100 ms para que un paron del proceso no teletransporte las particulas).
    void update(float dt);

    // pixelScale = viewportHeight / (2*tan(fov/2)) para el tamano de punto.
    void render(const glm::mat4& view, const glm::mat4& projection, float pixelScale);

    int particleCount() const { return swriver::kCount; }
    float currentSpeed() const { return speedKms_; }
    float currentDensity() const { return densityCm3_; }
    float currentBz() const { return bzNT_; }

private:
    void refreshColors();
    void refreshRotation();
    void upload();
    void initTf();                          // DW.24: recursos de transform feedback
    void stepTf(float dt);
    void refreshTfColors();
    void initVisual();                      // DW.71-P4b: VBO/VAO del overlay
    void destroyVisual();
    void updateVisualBuffers();             // trail/marcador (solo ON, sin RNG)
    void drawVisual(const glm::mat4& view, const glm::mat4& projection,
                    float pixelScale);

    GLuint vao_ = 0;
    GLuint instVao_ = 0;      // DW.23: mismo VBO, divisor 1
    GLuint vbo_ = 0;
    GLuint shader_ = 0;
    GLuint instShader_ = 0;
    bool instanced_ = false;

    // DW.24 V3b: dos buffers de posiciones (marco solar) en ping-pong.
    bool windStateMode_ = false;
    bool cuspEnabled_ = false;
    bool fieldAligned_ = false;
    bool cuspAurora_ = false;
    bool tf_ = false;
    GLuint tfProg_ = 0;
    GLuint tfSimVao_[2] = {0, 0};
    GLuint tfPosBuf_[2] = {0, 0};
    GLuint tfColorBuf_ = 0;
    GLuint tfRenderVao_[2] = {0, 0};
    GLuint tfRenderPoints_ = 0;
    GLuint tfRenderInst_ = 0;
    int tfCur_ = 0;
    unsigned int tfFrame_ = 0;
    float tfColors_[swriver::kCount * 3] = {};

    swriver::RiverSim sim_;
    float verts_[swriver::kCount * 6] = {};   // pos(3) + color(3) mundo

    bool visible_ = false;
    bool colorsDirty_ = true;
    float speedKms_ = 400.0f;   // default declarado (igual que la magnetosfera)
    float densityCm3_ = 5.0f;
    float bzNT_ = 0.0f;
    glm::vec3 sun_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::mat3 rot_ = glm::mat3(1.0f);

    // Clave de color redondeada: no reescribir colores por ruido numerico.
    bool colorKeyValid_ = false;
    float keySpeed_ = 0.0f;
    float keyBz_ = 0.0f;
    float keyDensity_ = 0.0f;

    // DW.71-P4b: capa visual REAL (trail + marcador P3). Solo con flag ON;
    // OFF no la toca (byte-id). Reusa el programa `shader_` (0 shaders nuevos).
    bool cuspVisual_ = false;
    bool cuspFieldLine_ = false;            // DW.86 OFF por defecto
    GLuint trailVao_ = 0, trailVbo_ = 0;    // GL_LINES, 2 vertices/segmento
    GLuint markVao_ = 0, markVbo_ = 0;      // GL_POINTS, 1 vertice/marcador
    GLuint fieldVao_ = 0, fieldVbo_ = 0;    // DW.86 GL_LINES, dipolo param?trico
    float trailPrev_[swriver::kCount * 3] = {};   // posiciones world frame anterior
    float trailData_[swriver::kCount * 2 * 6] = {};  // pos(3)+color(3) x 2
    float markData_[swriver::kCount * 6] = {};       // pos(3)+color(3)
    static constexpr int kFieldLineSegments = 24;
    float fieldData_[swriver::kCount * kFieldLineSegments * 2 * 6] = {}; // pos+color x2
    bool trailSnapshot_ = false;            // primer frame ON: segmento degenerado
    int trailSegments_ = 0;
    int markerDrawn_ = 0;
    int fieldLineSegments_ = 0;             // DW.86
    int drawCalls_ = 0;                     // medido en render()
};
