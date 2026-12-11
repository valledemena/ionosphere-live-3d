cmake_minimum_required(VERSION 3.20)
project(ionosphere-live-3d LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
# C1b: Release por defecto para evitar -O0 en builds limpias.
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
    set_property(CACHE CMAKE_BUILD_TYPE PROPERTY STRINGS "Debug" "Release" "MinSizeRel" "RelWithDebInfo")
endif()

# MSYS2 UCRT64 paths (solo Windows; Linux/CI usa paquetes del sistema.
# NOTA: glm no esta vendido en libs/ — en Windows llega desde el paquete
# mingw de MSYS2 y en Linux desde el include path del sistema.)
if(WIN32)
    set(CMAKE_PREFIX_PATH "C:/msys64/ucrt64")
endif()

# ── Dependencies ──────────────────────────────────────────────────────
find_package(glfw3 3.4 REQUIRED)
find_package(CURL REQUIRED)

# ── GLAD (vendored, generated for GL 4.0 core) ──────────────────────
add_library(glad STATIC libs/glad/src/glad.c)
target_include_directories(glad PUBLIC libs/glad/include)

# ── Dear ImGui (vendored) ────────────────────────────────────────────
add_library(imgui STATIC
    libs/imgui/imgui.cpp
    libs/imgui/imgui_draw.cpp
    libs/imgui/imgui_tables.cpp
    libs/imgui/imgui_widgets.cpp
    libs/imgui/imgui_demo.cpp
    libs/imgui/backends/imgui_impl_glfw.cpp
    libs/imgui/backends/imgui_impl_opengl3.cpp
)
target_include_directories(imgui PUBLIC libs/imgui libs/imgui/backends)
target_compile_definitions(imgui PUBLIC IMGUI_IMPL_OPENGL_LOADER_GLAD)
# imgui_impl_glfw.cpp incluye <GLFW/glfw3.h>: el target de glfw trae el
# include dir. Sin esto, en Linux (glfw fuera de /usr) no compila.
target_link_libraries(imgui PUBLIC glfw)

# ── Sources ──────────────────────────────────────────────────────────
set(SOURCES
    src/main.cpp
    src/App.cpp
    src/AppSettings.cpp  # IMP-4a: settings I/O extraido de App.cpp
    src/AppLifecycle.cpp  # IMP-4b: init/shutdown extraidos de App.cpp
    src/AppLoop.cpp  # IMP-4c: bucle principal/update extraidos de App.cpp
    src/AppRender.cpp  # M-14: render() extraido de App.cpp
    src/Render/Renderer.cpp
    src/Render/Camera.cpp
    src/Render/Shader.cpp
    src/Render/Framebuffer.cpp
    src/Globe/Earth.cpp
    src/Globe/Atmosphere.cpp
    src/Globe/Terminator.cpp
    src/Globe/Stars.cpp
    src/Ionosphere/GridLayer.cpp
    src/Ionosphere/VolumeRenderer.cpp
    src/Ionosphere/IonosondeLayer.cpp
    src/Ionosphere/SolarWindLayer.cpp
    src/Ionosphere/FaradayLayer.cpp
    src/Ionosphere/RefShells.cpp
    src/Ionosphere/GeospaceOverlays.cpp
    src/Ionosphere/MagnetosphereLayer.cpp
    src/Ionosphere/SolarWindRiver.cpp  # rio de viento solar (particulas del demo web)
    src/Ionosphere/AuroraCurtains.cpp  # DW.28 V7: cortinas de aurora 100-250 km
    src/Ionosphere/LowerIonoLayers.cpp  # DW.29 V10a: D-layer + Es 3D
    src/Ionosphere/MidIonoLayers.cpp    # DW.30 V10b: plasmasfera + anomalia + TOI
    src/Ionosphere/HeliosphereView.cpp  # DW.33 V11a: espirales Parker
    src/Ionosphere/HeliosphereProbes.cpp  # DW.34 V11b: sondas + Luna
    src/Ionosphere/VanAllenBelts.cpp
    src/Ionosphere/WestFordRing.cpp
    src/Data/WsprAdapter.cpp
    src/Data/CmeAdapter.cpp
    src/Data/StormAdapter.cpp
    src/Data/FlareAdapter.cpp  # Lote 4C: fulguraciones DONKI (red, sin GL)
    src/Data/SolImageAdapter.cpp  # Lote 4B: LASCO C2 / D-RAP (red + stb decode)
    src/Data/TleAdapter.cpp  # Lote 4A: catalogo TLE CelesTrak/SatNOGS (red)
    src/Data/FetchGate.cpp  # C2a: puerta de red (puro: cache/backoff/bloqueo)
    src/Data/FetchState.cpp  # C2a: sidecar del estado de la puerta (puro)
    src/Utils/Paths.cpp  # C2a: directorio de datos de usuario (absoluto)
    src/Data/OrbitProp.cpp  # Lote 4A: TLE + J2 secular + ECEF (puro)
    src/Data/ParkerMath.cpp  # Lote 5D: espiral de Parker (puro, sin GL/red)
    src/UI/ParkerPanel.cpp  # Lote 5D: ventana Parker spiral (draw list)
    src/Data/VoyagerAdapter.cpp  # Lote 5B: Voyager 1/2 via JPL Horizons (red)
    src/UI/VoyagerPanel.cpp  # Lote 5B: ventana Voyager
    src/Data/RbeAdapter.cpp  # Lote 5C: catalogo RBE de DONKI (red)
    src/Data/AeAdapter.cpp  # Lote 5A: AE real de Kyoto WDC (red)
    src/Ionosphere/SatellitesLayer.cpp  # Lote 4A: puntos + anillos orbitales
    src/Ionosphere/WsprArcs.cpp
    src/Ionosphere/CmeLayer.cpp
    src/Ionosphere/WhistlerLayer.cpp
    src/Ionosphere/SliceLayer.cpp
    src/Ionosphere/HFTraceLayer.cpp
    src/Data/DataManager.cpp
    src/Data/EsaAdapter.cpp
    src/Data/GloTecAdapter.cpp
    src/Data/GiroAdapter.cpp
    src/Data/Kc2gAdapter.cpp
    src/Data/NoaaAdapter.cpp
    src/Data/SolarIndicesAdapter.cpp
    src/Data/SolarWindAdapter.cpp
    src/Data/RadioPropagationAdapter.cpp
    src/Data/AuroraAdapter.cpp
    src/Data/EbroAdapter.cpp
    src/Data/XrayAdapter.cpp
    src/Data/DiasAdapter.cpp
    src/Data/TecCache.cpp  # M10: cache TEC en disco (puro, sin curl/GL)
    src/Data/GloTecBackfill.cpp  # C1b: plan del backfill GloTEC (puro, sin curl/GL)
    src/Data/Kc2gCache.cpp  # FASE B (P2): cache kc2g en disco (puro, sin curl/GL)
    src/Data/IrtamCache.cpp  # M-IRTAM (F1): cache IRTAM en disco (puro, sin curl/GL)
    src/Data/IrtamCoeffParse.cpp  # M-IRTAM-F2 (P1a): parse gambit-coeffs (puro, sin curl/GL)
    src/Data/IrtamCoeffCache.cpp  # M-IRTAM-F2 (P2): cache numerica (puro, sin curl/GL)
    src/Data/LgdcPacing.cpp  # M-IRTAM-F2 (P3): gate lgdc compartido (puro, sin curl/GL)
    src/Data/LgdcTrace.cpp  # Ciclo traza: log stderr con timestamp (solo-log, sin curl/GL)
    src/Data/ProviderStatus.cpp  # M-prov-matrix (048): estado por proveedor (puro, sin curl/GL)
    src/Data/IrtamCoeffAdapter.cpp  # M-IRTAM-F2 (P4): adaptador gambit (curl/gate; URL vive aqui)
    src/Data/IrtamGridEval.cpp  # M-IRTAM-F2 (P1b): eval Jones-Gallet 46x45 (puro, sin curl/GL)
    src/Data/IrtamState.cpp  # M-IRTAM-F2 (P5): estados honestos + replay (puro, sin curl/GL)
    src/Data/SdoImageAdapter.cpp  # M11: imagenes SDO (stb decode en worker)
    src/UI/SidePanel.cpp
    src/UI/TimelineBar.cpp
    src/UI/StationPanel.cpp
    src/UI/SunPanel.cpp  # M11: ventana Sun
    src/UI/GeospacePanel.cpp  # Lote 3: panel de datos WSPR / ENLIL / NWS
    src/UI/SolarImagesPanel.cpp  # Lote 4B: ventana Solar imagery (texturas GL)
    src/Utils/CoordinateSystem.cpp
    src/Utils/SolarPosition.cpp
    src/Utils/Exporter.cpp  # S-1: exportacion PNG+CSV (logica pura + stb write)
    src/Utils/Igrf.cpp  # M'-1: IGRF-14 grado 8 (puro, sin GL/red)
)

# ── Executable ───────────────────────────────────────────────────────
add_executable(ionosphere-live-3d ${SOURCES})

target_include_directories(ionosphere-live-3d PRIVATE
    libs/glad/include
    libs/glm
    libs/stb
    libs/imgui
    libs/imgui/backends
    src
)

target_link_libraries(ionosphere-live-3d PRIVATE
    glad
    imgui
    glfw
    CURL::libcurl
)
if(WIN32)
    target_link_libraries(ionosphere-live-3d PRIVATE opengl32)
else()
    # Linux: glad resuelve TODOS los entry points de GL en runtime via
    # glfwGetProcAddress -> no hace falta enlazar libGL.
    # Threads::Threads para std::thread.
    find_package(Threads REQUIRED)
    target_link_libraries(ionosphere-live-3d PRIVATE Threads::Threads)
endif()

# ── Copy shaders to build dir ───────────────────────────────────────
add_custom_command(TARGET ionosphere-live-3d POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/shaders $<TARGET_FILE_DIR:ionosphere-live-3d>/shaders
    COMMAND ${CMAKE_COMMAND} -E copy_directory
    ${CMAKE_SOURCE_DIR}/textures $<TARGET_FILE_DIR:ionosphere-live-3d>/textures
)
# M0.3: data/ es estado en runtime (no trackeado en git, no va en los
# ZIP) -> copiar SOLO si existe, o el POST_BUILD revienta en checkout limpio.
if(EXISTS "${CMAKE_SOURCE_DIR}/data")
    add_custom_command(TARGET ionosphere-live-3d POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/data $<TARGET_FILE_DIR:ionosphere-live-3d>/data
    )
endif()

# Tests (logica pura: sin GL/GLFW/red — corren en cualquier CI).
# Condicion 5 de la revision MUSE. M4: test_getbest_parse con fixture real
# (multichar EB040 capturado en vivo); M5: test_model_foF2 (clima+haversine);
# M7: test_d_region (absorcion D + LUF-SID); M8: test_hf_circuit
# (circuito HF: geodesia/slerp/bandState/MUF-FOT inline en HFTraceLayer.h);
# M4R-A: test_kc2g_parse (failover kc2g: parser puro + time-filter +
# fixture real de prop.kc2g.com; segunda implementacion = generador Python).

enable_testing()
# M4 (7.1): parser multichar de getbest — llama a PRODUCCION
# (GiroAdapter::parseGetbest real sobre fixture real), no replica.
add_executable(test_getbest_parse tests/test_getbest_parse.cpp)
target_include_directories(test_getbest_parse PRIVATE src)
target_sources(test_getbest_parse PRIVATE src/Data/GiroAdapter.cpp src/Data/LgdcPacing.cpp src/Data/LgdcTrace.cpp)  # M-IRTAM-F2 (P3): GiroAdapter registra en el gate (+ traza solo-log)
target_link_libraries(test_getbest_parse PRIVATE CURL::libcurl)
if(NOT WIN32)
    # Linux: GiroAdapter.cpp usa std::thread -> pthread. En MSYS2 (winpthreads)
    # lo enlaza el driver de g++ solo; en Windows Threads::Threads no existe.
    target_link_libraries(test_getbest_parse PRIVATE Threads::Threads)
endif()
add_test(NAME getbest_parse COMMAND test_getbest_parse)
# M4R-A (FASE A): parser kc2g del failover — llama a PRODUCCION
# (Kc2gAdapter::parseStations/gridUsable/panelUsable/toSample sobre
# fixture real capturado en vivo), no replica. LayerProfile.h (check del
# sello sanitizeB0/B1) via IonosondeLayer.h: glad/glm solo cabeceras
# (patron model_foF2). std::thread -> pthread en Linux (patron getbest).
add_executable(test_kc2g_parse tests/test_kc2g_parse.cpp)
target_include_directories(test_kc2g_parse PRIVATE src libs/glad/include)
target_sources(test_kc2g_parse PRIVATE src/Data/Kc2gAdapter.cpp src/Data/Kc2gCache.cpp src/Utils/Paths.cpp)
target_link_libraries(test_kc2g_parse PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_kc2g_parse PRIVATE Threads::Threads)
endif()
add_test(NAME kc2g_parse COMMAND test_kc2g_parse)
# M5 (plan 8.2/8.3): modelo climatologico + haversine — llama a
# PRODUCCION (inline de LayerProfile.h + densityDir de DensityVolume.h
# + SolarPosition real para el check de convencion subsolar), no replica.
add_executable(test_model_foF2 tests/test_model_foF2.cpp)
# glad: transitivo via LayerProfile.h -> IonosondeLayer.h (solo cabeceras,
# sin contexto GL - el link no cambia).
target_include_directories(test_model_foF2 PRIVATE src libs/glad/include)
target_sources(test_model_foF2 PRIVATE src/Utils/SolarPosition.cpp)
add_test(NAME model_foF2 COMMAND test_model_foF2)
add_executable(test_layer_winner tests/test_layer_winner.cpp)
target_include_directories(test_layer_winner PRIVATE src libs/glad/include)
add_test(NAME layer_winner COMMAND test_layer_winner)
# Ruling 190: fix del freeze — (a) memo f2Floor por columna (DensityVolume.h
# usa glm via buildDensityVolume) + (b) guard de clave (puro, patron winner).
add_executable(test_volume_memo tests/test_volume_memo.cpp)
target_include_directories(test_volume_memo PRIVATE src libs/glad/include libs/glm)
add_test(NAME volume_memo COMMAND test_volume_memo)
add_executable(test_volume_tec_floor tests/test_volume_tec_floor.cpp)
target_include_directories(test_volume_tec_floor PRIVATE src libs/glad/include libs/glm)
add_test(NAME volume_tec_floor COMMAND test_volume_tec_floor)
add_executable(test_radio_grid_distance tests/test_radio_grid_distance.cpp src/Data/RadioPropagationAdapter.cpp src/Utils/Igrf.cpp)
target_include_directories(test_radio_grid_distance PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_radio_grid_distance PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_radio_grid_distance PRIVATE Threads::Threads)
endif()
add_test(NAME radio_grid_distance COMMAND test_radio_grid_distance)
add_executable(test_layer_winner_floor tests/test_layer_winner_floor.cpp)
target_include_directories(test_layer_winner_floor PRIVATE src libs/glad/include libs/glm)
add_test(NAME layer_winner_floor COMMAND test_layer_winner_floor)
add_executable(test_aurora_parse tests/test_aurora_parse.cpp src/Data/AuroraAdapter.cpp)
target_include_directories(test_aurora_parse PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_aurora_parse PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_aurora_parse PRIVATE Threads::Threads)
endif()
add_test(NAME aurora_parse COMMAND test_aurora_parse)
add_executable(test_idw_zero_valid tests/test_idw_zero_valid.cpp src/Data/RadioPropagationAdapter.cpp src/Utils/Igrf.cpp)
target_include_directories(test_idw_zero_valid PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_idw_zero_valid PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_idw_zero_valid PRIVATE Threads::Threads)
endif()
add_test(NAME idw_zero_valid COMMAND test_idw_zero_valid)
add_executable(test_idw_residual_modip_nan tests/test_idw_residual_modip_nan.cpp src/Utils/Igrf.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_idw_residual_modip_nan PRIVATE src libs/glad/include libs/glm)
if(NOT WIN32)
    target_link_libraries(test_idw_residual_modip_nan PRIVATE Threads::Threads)
endif()
add_test(NAME idw_residual_modip_nan COMMAND test_idw_residual_modip_nan)
add_executable(test_coord_sys_zero tests/test_coord_sys_zero.cpp src/Utils/CoordinateSystem.cpp)
target_include_directories(test_coord_sys_zero PRIVATE src libs/glad/include libs/glm)
add_test(NAME coord_sys_zero COMMAND test_coord_sys_zero)
add_executable(test_tec_history_plan tests/test_tec_history_plan.cpp)
target_include_directories(test_tec_history_plan PRIVATE src)
add_test(NAME tec_history_plan COMMAND test_tec_history_plan)
add_executable(test_volume_guard tests/test_volume_guard.cpp)
target_include_directories(test_volume_guard PRIVATE src)
add_test(NAME volume_guard COMMAND test_volume_guard)
add_executable(test_exporter tests/test_exporter.cpp src/Utils/Exporter.cpp)
target_include_directories(test_exporter PRIVATE src libs/glad/include libs/stb)
add_test(NAME exporter COMMAND test_exporter)
add_executable(test_volume_shadow tests/test_volume_shadow.cpp)
target_include_directories(test_volume_shadow PRIVATE src)
add_test(NAME volume_shadow COMMAND test_volume_shadow)
add_executable(test_volume_jitter tests/test_volume_jitter.cpp)
target_include_directories(test_volume_jitter PRIVATE src)
add_test(NAME volume_jitter COMMAND test_volume_jitter)
add_executable(test_tour tests/test_tour.cpp)
target_include_directories(test_tour PRIVATE src)
add_test(NAME tour COMMAND test_tour)
add_executable(test_alerts tests/test_alerts.cpp)
target_include_directories(test_alerts PRIVATE src)
add_test(NAME alerts COMMAND test_alerts)
# M'-1 (ruling 142 sec.4): Faraday IGRF real - llama a PRODUCCION
# (namespace igrf + RadioPropagationAdapter::resolveTecSI/medianOf/
# stationOmegaRad), no replica. El adapter usa curl: enlaza CURL::libcurl.
add_executable(test_igrf tests/test_igrf.cpp src/Utils/Igrf.cpp src/Data/RadioPropagationAdapter.cpp)
target_include_directories(test_igrf PRIVATE src libs/glad/include)
target_link_libraries(test_igrf PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_igrf PRIVATE Threads::Threads)
endif()
add_test(NAME igrf COMMAND test_igrf)
# M'-2 (ruling 142 sec.5): god rays screen-space - llama a PRODUCCION
# (namespace godrays, espejo CPU del pase), no replica.
add_executable(test_godrays tests/test_godrays.cpp)
target_include_directories(test_godrays PRIVATE src libs/glm)
add_test(NAME godrays COMMAND test_godrays)
# M7 (plan 10): absorcion D Sauer-Wilkinson + termino SID del LUF — llama a
# PRODUCCION (deriveLUF/flareAbsorption/dRegionAbsorptionDb de
# RadioPropagationAdapter), no replica. Sin std::thread: solo CURL.
add_executable(test_d_region tests/test_d_region.cpp)
target_include_directories(test_d_region PRIVATE src)
target_sources(test_d_region PRIVATE src/Data/RadioPropagationAdapter.cpp src/Utils/Igrf.cpp)  # M'-1: adapter usa igrf::
target_link_libraries(test_d_region PRIVATE CURL::libcurl)
add_test(NAME d_region COMMAND test_d_region)
# Espejo C++ H1-261 (ruling 266 sec.4): TU de epoca solar.
add_executable(test_solar_epoch tests/test_solar_epoch.cpp src/Utils/SolarPosition.cpp)
target_include_directories(test_solar_epoch PRIVATE src libs/glad/include libs/glm)
add_test(NAME solar_epoch COMMAND test_solar_epoch)
# M8 (plan 11): circuito HF — llama a PRODUCCION (namespace hfc inline en
# HFTraceLayer.h sobre HfMath.h), no replica. glm/glad: solo cabeceras
# via HFTraceLayer.h (patron model_foF2), sin link y sin std::thread.
add_executable(test_hf_circuit tests/test_hf_circuit.cpp)
target_include_directories(test_hf_circuit PRIVATE src libs/glad/include libs/glm)
add_test(NAME hf_circuit COMMAND test_hf_circuit)
add_executable(test_hop_geometry tests/test_hop_geometry.cpp)
target_include_directories(test_hop_geometry PRIVATE src)
add_test(NAME hop_geometry COMMAND test_hop_geometry)
add_executable(test_m2_sun tests/test_m2_sun.cpp src/Utils/SolarPosition.cpp)
target_include_directories(test_m2_sun PRIVATE src)
add_test(NAME m2_sun COMMAND test_m2_sun)
# M10 (cache TEC en disco): logica pura, sin GL/curl. Llama a PRODUCCION
# (namespace teccache en src/Data/TecCache), no replica.
add_executable(test_tec_cache tests/test_tec_cache.cpp src/Data/TecCache.cpp)
target_include_directories(test_tec_cache PRIVATE src)
add_test(NAME tec_cache COMMAND test_tec_cache)

# IMP-3: helper de escritura atomica compartida (header-only).
add_executable(test_atomic_write tests/test_atomic_write.cpp)
target_include_directories(test_atomic_write PRIVATE src)
add_test(NAME atomic_write COMMAND test_atomic_write)

# M-13: fuzzing ligero determinista de parsers (sin red/GL).
add_executable(test_parser_fuzz tests/test_parser_fuzz.cpp
    src/Data/FetchState.cpp src/Data/TecCache.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_parser_fuzz PRIVATE src)
add_test(NAME parser_fuzz COMMAND test_parser_fuzz)

# M-10c: esquema tipado (parcial) de settings.cfg (puro).
add_executable(test_settings_schema tests/test_settings_schema.cpp)
target_include_directories(test_settings_schema PRIVATE src)
add_test(NAME settings_schema COMMAND test_settings_schema)

# M-8: golden image GL con tolerancia declarada (GL>=4.0 o skip 77).
add_executable(test_golden_gl
  tests/test_golden_gl.cpp
  src/Ionosphere/MagnetosphereLayer.cpp
  src/Data/IrtamGridEval.cpp
  src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_golden_gl PRIVATE src libs/glad/include libs/glm)
target_compile_definitions(test_golden_gl PRIVATE GOLDEN_DIR="${CMAKE_SOURCE_DIR}/tests/golden")
target_link_libraries(test_golden_gl PRIVATE glfw glad)
if(WIN32)
  target_link_libraries(test_golden_gl PRIVATE opengl32)
endif()
add_test(NAME golden_gl COMMAND test_golden_gl)
# 77 = NO MEDIBLE (sin GL>=4.0 o sin golden): ctest lo reporta SKIP, nunca PASS.
set_tests_properties(golden_gl PROPERTIES SKIP_RETURN_CODE 77)
# C1b (backfill GloTEC): plan con reloj y transporte inyectados. Llama a
# PRODUCCION (namespace glotbf en src/Data/GloTecBackfill), no replica.
add_executable(test_glo_backfill tests/test_glo_backfill.cpp src/Data/GloTecBackfill.cpp)
target_include_directories(test_glo_backfill PRIVATE src)
add_test(NAME glo_backfill COMMAND test_glo_backfill)
# PeriodicWait: el PLAZO de 1 h de la espera entre ciclos del backfill
# periodico (la funcion de produccion que usa App::histPreloadThread; sin
# test, el plazo desaparecio en a80ec06 y el ciclo no corria nunca).
add_executable(test_periodic_wait tests/test_periodic_wait.cpp)
target_include_directories(test_periodic_wait PRIVATE src)
add_test(NAME periodic_wait COMMAND test_periodic_wait)
# FetchState: blocked_by (own/host/none) ida/vuelta + sidecar antiguo + valor
# invalido (tolerante) para el panel por grupo.
add_executable(test_fetchstate_blockedby tests/test_fetchstate_blockedby.cpp src/Data/FetchState.cpp)
target_include_directories(test_fetchstate_blockedby PRIVATE src)
add_test(NAME fetchstate_blockedby COMMAND test_fetchstate_blockedby)
# Panel por grupo (TLE): formatter puro de la fila del panel por grupo, con
# reloj inyectado. Solo standard library + Utils/TleGroupStatus.h.
add_executable(test_tle_group_panel tests/test_tle_group_panel.cpp)
target_include_directories(test_tle_group_panel PRIVATE src)
add_test(NAME tle_group_panel COMMAND test_tle_group_panel)
# Cache configurable (C-paths): raiz "cache" del cfg (Paths.h) + parser
# "cacheDir" de settings.cfg. Llama a PRODUCCION (paths + teccache), no
# replica; el estado global de la raiz se restaura al final.
add_executable(test_cache_dir tests/test_cache_dir.cpp src/Utils/Paths.cpp src/Data/TecCache.cpp)
target_include_directories(test_cache_dir PRIVATE src libs/glad/include libs/glm libs/stb)
target_sources(test_cache_dir PRIVATE
    src/Data/GloTecAdapter.cpp
    src/Data/GloTecBackfill.cpp
    src/Data/SolImageAdapter.cpp
    src/Data/IrtamCoeffAdapter.cpp
    src/Data/IrtamCoeffCache.cpp
    src/Data/IrtamCoeffParse.cpp
    src/Data/LgdcPacing.cpp
    src/Data/LgdcTrace.cpp
    tests/stb_image_impl.cpp)
target_link_libraries(test_cache_dir PRIVATE CURL::libcurl)
if(EMSCRIPTEN)
    target_link_libraries(test_cache_dir PRIVATE Threads::Threads)
endif()
add_test(NAME cache_dir COMMAND test_cache_dir)
# M11 (SDO): matematica del disco + λs. Llama a PRODUCCION (sundisk +
# SolarPosition::getApparentEclipticLonDeg), no replica.
add_executable(test_sdo_projection tests/test_sdo_projection.cpp src/Utils/SolarPosition.cpp)
target_include_directories(test_sdo_projection PRIVATE src libs/glm)
add_test(NAME sdo_projection COMMAND test_sdo_projection)
# M11 (SDO): parseo sunspot_report con fixture real en vivo — llama a
# PRODUCCION (SolarIndicesAdapter::parseSunspotReport), no replica.
# std::thread -> pthread en Linux (patron getbest/kc2g).
add_executable(test_sdo_adapter tests/test_sdo_adapter.cpp)
target_include_directories(test_sdo_adapter PRIVATE src)
target_sources(test_sdo_adapter PRIVATE src/Data/SolarIndicesAdapter.cpp)
target_link_libraries(test_sdo_adapter PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_sdo_adapter PRIVATE Threads::Threads)
endif()
add_test(NAME sdo_adapter COMMAND test_sdo_adapter)
# FASE B (P1): historia kc2g por acumulacion — llama a PRODUCCION
# (Kc2gAdapter::accumulateBatch/sampleHistoryAt), no replica.
add_executable(test_kc2g_history tests/test_kc2g_history.cpp)
target_include_directories(test_kc2g_history PRIVATE src)
target_sources(test_kc2g_history PRIVATE src/Data/Kc2gAdapter.cpp src/Data/Kc2gCache.cpp src/Utils/Paths.cpp)
target_link_libraries(test_kc2g_history PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_kc2g_history PRIVATE Threads::Threads)
endif()
add_test(NAME kc2g_history COMMAND test_kc2g_history)
# FASE B (P2): cache kc2g en disco — llama a PRODUCCION
# (namespace kc2gcache en src/Data/Kc2gCache), no replica.
add_executable(test_kc2g_cache tests/test_kc2g_cache.cpp src/Data/Kc2gCache.cpp)
target_include_directories(test_kc2g_cache PRIVATE src)
add_test(NAME kc2g_cache COMMAND test_kc2g_cache)
# M-IRTAM (F1): cache IRTAM en disco — llama a PRODUCCION
# (namespace irtamcache en src/Data/IrtamCache), no replica.
add_executable(test_irtam_cache tests/test_irtam_cache.cpp src/Data/IrtamCache.cpp)
target_include_directories(test_irtam_cache PRIVATE src)
add_test(NAME irtam_cache COMMAND test_irtam_cache)
# M-IRTAM-F2 (P1a): parse gambit-coeffs — llama a PRODUCCION
# (namespace irtamcoeff en src/Data/IrtamCoeffParse), no replica.
add_executable(test_irtam_coeff_parse tests/test_irtam_coeff_parse.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_irtam_coeff_parse PRIVATE src)
add_test(NAME irtam_coeff_parse COMMAND test_irtam_coeff_parse)
# M-IRTAM-F2 (P2): cache numerica — llama a PRODUCCION
# (namespace irtamccache en src/Data/IrtamCoeffCache), no replica.
add_executable(test_irtamc_cache tests/test_irtamc_cache.cpp src/Data/IrtamCoeffCache.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_irtamc_cache PRIVATE src)
add_test(NAME irtamc_cache COMMAND test_irtamc_cache)
# M-IRTAM-F2 (P3): gate lgdc compartido — llama a PRODUCCION
# (namespace lgdcpacing en src/Data/LgdcPacing), no replica.
add_executable(test_irtamc_gate tests/test_irtamc_gate.cpp src/Data/LgdcPacing.cpp)
target_include_directories(test_irtamc_gate PRIVATE src)
add_test(NAME irtamc_gate COMMAND test_irtamc_gate)
# M-IRTAM-F2 (P4): planificacion del backfill — llama a PRODUCCION
# (namespace irtamfetch en src/Data/IrtamCoeffAdapter), no replica.
# El adapter usa curl (twin getbest_parse): enlaza CURL::libcurl.
add_executable(test_irtam_adapter tests/test_irtam_adapter.cpp src/Data/IrtamCoeffAdapter.cpp src/Data/IrtamCoeffCache.cpp src/Data/IrtamCoeffParse.cpp src/Data/LgdcPacing.cpp src/Data/LgdcTrace.cpp src/Utils/Paths.cpp)
target_include_directories(test_irtam_adapter PRIVATE src libs/glad/include)  # GridData via GridLayer.h: glad solo cabeceras (patron kc2g_parse)
target_link_libraries(test_irtam_adapter PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_irtam_adapter PRIVATE Threads::Threads)
endif()
add_test(NAME irtam_adapter COMMAND test_irtam_adapter)
# M-IRTAM-F2 (P1b): evaluacion Jones-Gallet — llama a PRODUCCION
# (namespace irtameval en src/Data/IrtamGridEval), no replica.
add_executable(test_irtam_grid_eval tests/test_irtam_grid_eval.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_irtam_grid_eval PRIVATE src libs/glad/include)  # GridData via GridLayer.h (patron kc2g_parse)
add_test(NAME irtam_grid_eval COMMAND test_irtam_grid_eval)
# M-IRTAM-F2 (P5): estados honestos + replay — llama a PRODUCCION
# (namespace irtamstate en src/Data/IrtamState), no replica.
add_executable(test_irtam_state tests/test_irtam_state.cpp src/Data/IrtamState.cpp)
target_include_directories(test_irtam_state PRIVATE src)
add_test(NAME irtam_state COMMAND test_irtam_state)
# Ciclo traza: formato + sumidero — llama a PRODUCCION (lgdctrace), no replica.
add_executable(test_lgdc_trace tests/test_lgdc_trace.cpp src/Data/LgdcTrace.cpp)
target_include_directories(test_lgdc_trace PRIVATE src)
add_test(NAME lgdc_trace COMMAND test_lgdc_trace)
# M-prov-matrix (048): matriz de estado — llama a PRODUCCION (provstatus), no replica.
add_executable(test_provider_status tests/test_provider_status.cpp src/Data/ProviderStatus.cpp)
target_include_directories(test_provider_status PRIVATE src)
add_test(NAME provider_status COMMAND test_provider_status)
# Lote 4C: parser de fulguraciones DONKI — llama a PRODUCCION
# (FlareAdapter::parseFlares / flrRank), no replica.
add_executable(test_flare_parse tests/test_flare_parse.cpp)
target_include_directories(test_flare_parse PRIVATE src)
target_sources(test_flare_parse PRIVATE src/Data/FlareAdapter.cpp src/Utils/Paths.cpp)
target_link_libraries(test_flare_parse PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_flare_parse PRIVATE Threads::Threads)
endif()
add_test(NAME flare_parse COMMAND test_flare_parse)
# Lote 4B: imagenes solares LASCO/D-RAP — llama a PRODUCCION
# (SolImageAdapter: urlFor/decodeImage/cache), no replica.
add_executable(test_solimage tests/test_solimage.cpp)
target_include_directories(test_solimage PRIVATE src libs/stb)
target_sources(test_solimage PRIVATE src/Data/SolImageAdapter.cpp src/Utils/Paths.cpp tests/stb_image_impl.cpp)
target_link_libraries(test_solimage PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_solimage PRIVATE Threads::Threads)
endif()
add_test(NAME solimage COMMAND test_solimage)
# Lote 4A: propagacion TLE (OrbitProp) y catalogo (TleAdapter) — produccion.
add_executable(test_orbit_prop tests/test_orbit_prop.cpp)
target_include_directories(test_orbit_prop PRIVATE src)
target_sources(test_orbit_prop PRIVATE
    src/Data/OrbitProp.cpp
    src/Data/TleAdapter.cpp
    src/Data/FetchGate.cpp
    src/Data/FetchState.cpp
    src/Utils/Paths.cpp
)
target_link_libraries(test_orbit_prop PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_orbit_prop PRIVATE Threads::Threads)
endif()
add_test(NAME orbit_prop COMMAND test_orbit_prop)
# C2a: puerta de red (fetchgate) y sidecar de estado (fetchstate) - puros.
add_executable(test_fetch_gate tests/test_fetch_gate.cpp)
target_include_directories(test_fetch_gate PRIVATE src)
target_sources(test_fetch_gate PRIVATE src/Data/FetchGate.cpp src/Data/FetchState.cpp)
add_test(NAME fetch_gate COMMAND test_fetch_gate)
# C2a: orquestacion de TleAdapter::fetch() con transporte inyectado (sin red:
# 403, timeout, muerte a mitad, aislamiento de caches y cache de 73 h).
add_executable(test_tle_orchestration tests/test_tle_orchestration.cpp)
target_include_directories(test_tle_orchestration PRIVATE src)
target_sources(test_tle_orchestration PRIVATE
    src/Data/TleAdapter.cpp
    src/Data/OrbitProp.cpp
    src/Data/FetchGate.cpp
    src/Data/FetchState.cpp
    src/Utils/Paths.cpp
)
target_link_libraries(test_tle_orchestration PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_tle_orchestration PRIVATE Threads::Threads)
endif()
add_test(NAME tle_orchestration COMMAND test_tle_orchestration)
# C2b: GP CSV (OMM) de CelesTrak - parser por cabecera RFC 4180, NORAD de 6
# digitos y cache v2 con el CSV crudo. Puro: sin red.
add_executable(test_tle_csv tests/test_tle_csv.cpp)
target_include_directories(test_tle_csv PRIVATE src)
target_sources(test_tle_csv PRIVATE
    src/Data/TleAdapter.cpp
    src/Data/OrbitProp.cpp
    src/Data/FetchGate.cpp
    src/Data/FetchState.cpp
    src/Utils/Paths.cpp
)
target_link_libraries(test_tle_csv PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_tle_csv PRIVATE Threads::Threads)
endif()
add_test(NAME tle_csv COMMAND test_tle_csv)
# C2b paso 2: fusion de snapshots de varios grupos (dedup por NORAD, gana el
# EPOCH mas nuevo). Puro: sin red ni disco.
add_executable(test_tle_merge tests/test_tle_merge.cpp)
target_include_directories(test_tle_merge PRIVATE src)
target_sources(test_tle_merge PRIVATE
    src/Data/TleAdapter.cpp
    src/Data/OrbitProp.cpp
    src/Data/FetchGate.cpp
    src/Data/FetchState.cpp
    src/Utils/Paths.cpp
)
target_link_libraries(test_tle_merge PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_tle_merge PRIVATE Threads::Threads)
endif()
add_test(NAME tle_merge COMMAND test_tle_merge)
# Lote 5D: espiral de Parker — llama a PRODUCCION (ParkerMath), sin red.
add_executable(test_parker tests/test_parker.cpp)
target_include_directories(test_parker PRIVATE src)
target_sources(test_parker PRIVATE src/Data/ParkerMath.cpp)
add_test(NAME parker COMMAND test_parker)
# Lote 5B: Voyager (Horizons) — llama a PRODUCCION (VoyagerAdapter).
add_executable(test_voyager tests/test_voyager.cpp)
target_include_directories(test_voyager PRIVATE src)
target_sources(test_voyager PRIVATE src/Data/VoyagerAdapter.cpp src/Utils/Paths.cpp)
target_link_libraries(test_voyager PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_voyager PRIVATE Threads::Threads)
endif()
add_test(NAME voyager COMMAND test_voyager)
# Lote 5C: catalogo RBE (DONKI) — llama a PRODUCCION (RbeAdapter::parseRbe).
add_executable(test_rbe_parse tests/test_rbe_parse.cpp)
target_include_directories(test_rbe_parse PRIVATE src)
target_sources(test_rbe_parse PRIVATE src/Data/RbeAdapter.cpp src/Utils/Paths.cpp)
target_link_libraries(test_rbe_parse PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_rbe_parse PRIVATE Threads::Threads)
endif()
add_test(NAME rbe_parse COMMAND test_rbe_parse)
# Lote 5A: AE de Kyoto — llama a PRODUCCION (AeAdapter::parseAeFile), sin red.
add_executable(test_ae_parse tests/test_ae_parse.cpp)
target_include_directories(test_ae_parse PRIVATE src)
target_sources(test_ae_parse PRIVATE src/Data/AeAdapter.cpp src/Utils/Paths.cpp)
target_link_libraries(test_ae_parse PRIVATE CURL::libcurl)
if(NOT WIN32)
    target_link_libraries(test_ae_parse PRIVATE Threads::Threads)
endif()
add_test(NAME ae_parse COMMAND test_ae_parse)
# Lote 5E: rio de viento solar (particulas) - llama a PRODUCCION (swriver:
# step/respawn/obstaculo Shue y rampa de color), sin GL ni red.
add_executable(test_solar_wind_river tests/test_solar_wind_river.cpp)
target_include_directories(test_solar_wind_river PRIVATE src libs/glm)
add_test(NAME solar_wind_river COMMAND test_solar_wind_river)
add_executable(test_tz_utc tests/test_tz_utc.cpp)
target_include_directories(test_tz_utc PRIVATE src)
target_sources(test_tz_utc PRIVATE
    src/Data/TleAdapter.cpp
    src/Data/OrbitProp.cpp
    src/Data/FetchGate.cpp
    src/Data/FetchState.cpp
    src/Utils/Paths.cpp
)
target_link_libraries(test_tz_utc PRIVATE CURL::libcurl)
add_test(NAME tz_utc COMMAND test_tz_utc)
# Ebro C4: parser SAO4 con fixtures reales (dia/noche/sin F1/con Es, sin FTP/red).
add_executable(test_ebro_parse tests/test_ebro_parse.cpp src/Data/EbroAdapter.cpp)
target_include_directories(test_ebro_parse PRIVATE src)
target_link_libraries(test_ebro_parse PRIVATE CURL::libcurl)
add_test(NAME ebro_parse COMMAND test_ebro_parse)
# T-1 (bug hunt 2026-12-10): los dos TU de seam Ebro existian pero NUNCA
# se compilaban (sin add_executable/add_test) => seams sin guardia en CI.
add_executable(test_ebro_fetch_seam tests/test_ebro_fetch_seam.cpp src/Data/EbroAdapter.cpp)
target_include_directories(test_ebro_fetch_seam PRIVATE src)
target_link_libraries(test_ebro_fetch_seam PRIVATE CURL::libcurl)
add_test(NAME ebro_fetch_seam COMMAND test_ebro_fetch_seam)
add_executable(test_ebro_retr_seam tests/test_ebro_retr_seam.cpp src/Data/EbroAdapter.cpp)
target_include_directories(test_ebro_retr_seam PRIVATE src)
target_link_libraries(test_ebro_retr_seam PRIVATE CURL::libcurl)
add_test(NAME ebro_retr_seam COMMAND test_ebro_retr_seam)
set_property(TEST ebro_parse PROPERTY WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}")
set_property(TEST ebro_parse PROPERTY SKIP_RETURN_CODE 77)

# PR-D: fetch() con seam de transporte (sin red). Cubre los cuatro casos que el
# arbol anterior no podia probar: RETR caido por red -> sin bloqueo; cuerpo
# ilegible -> bloqueo; aborto por tope de 2 MiB -> sin bloqueo (simulado por
# RETR abortado); candidato a medio escribir + otro caido -> bloqueo.
add_executable(test_ebro_fetch tests/test_ebro_fetch_seam.cpp src/Data/EbroAdapter.cpp)
target_include_directories(test_ebro_fetch PRIVATE src)
target_link_libraries(test_ebro_fetch PRIVATE CURL::libcurl)
add_test(NAME ebro_fetch COMMAND test_ebro_fetch)
add_executable(test_ebro_retr tests/test_ebro_retr_seam.cpp src/Data/EbroAdapter.cpp)
target_include_directories(test_ebro_retr PRIVATE src)
target_link_libraries(test_ebro_retr PRIVATE CURL::libcurl)
add_test(NAME ebro_retr COMMAND test_ebro_retr)
# Ebro C4: NaN/inf de las fo criticas (9999 = sin dato, de noche) no cruzan
# de profileFromStation al volumen. glad/glm via IonosondeLayer.h (solo
# cabeceras, sin contexto GL - el link no cambia).
add_executable(test_layer_profile tests/test_layer_profile.cpp)
target_include_directories(test_layer_profile PRIVATE src libs/glad/include)
add_test(NAME layer_profile COMMAND test_layer_profile)

# DW.10: tests de consolidacion de las seis cabeceras (N=8)
add_executable(test_hdr_fieldformat tests/test_hdr_fieldformat.cpp)
target_include_directories(test_hdr_fieldformat PRIVATE src libs/glad/include libs/glm)
add_test(NAME hdr_fieldformat COMMAND test_hdr_fieldformat)
add_executable(test_hdr_stationmerge tests/test_hdr_stationmerge.cpp)
target_include_directories(test_hdr_stationmerge PRIVATE src libs/glad/include libs/glm)
add_test(NAME hdr_stationmerge COMMAND test_hdr_stationmerge)
add_executable(test_hdr_girohelpers tests/test_hdr_girohelpers.cpp)
target_include_directories(test_hdr_girohelpers PRIVATE src libs/glad/include libs/glm)
add_test(NAME hdr_girohelpers COMMAND test_hdr_girohelpers)
add_executable(test_hdr_gridblend tests/test_hdr_gridblend.cpp)
target_include_directories(test_hdr_gridblend PRIVATE src libs/glad/include libs/glm)
add_test(NAME hdr_gridblend COMMAND test_hdr_gridblend)
add_executable(test_hdr_idwinterp tests/test_hdr_idwinterp.cpp src/Data/RadioPropagationAdapter.cpp src/Utils/Igrf.cpp)
target_include_directories(test_hdr_idwinterp PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_hdr_idwinterp PRIVATE CURL::libcurl)
add_test(NAME hdr_idwinterp COMMAND test_hdr_idwinterp)

# DW.35 F4: nucleo IDW de residuo (puro, sin GL).
add_executable(test_idw_residual tests/test_idw_residual.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_idw_residual PRIVATE src libs/glad/include libs/glm)
add_test(NAME idw_residual COMMAND test_idw_residual)

# DW.36 F5: perfil topside parametrico + mapa bias/RMSE (puro).
add_executable(test_topside_nequick tests/test_topside_nequick.cpp)
target_include_directories(test_topside_nequick PRIVATE src libs/glad/include libs/glm)
add_test(NAME topside_nequick COMMAND test_topside_nequick)

# DW.37 F6: HF puntos de control P.533 + D-RAP + WSPR (puro).
add_executable(test_hf_p533 tests/test_hf_p533.cpp)
target_include_directories(test_hf_p533 PRIVATE src libs/glad/include libs/glm)
add_test(NAME hf_p533 COMMAND test_hf_p533)
add_executable(test_hdr_irtambracket tests/test_hdr_irtambracket.cpp src/Data/IrtamCoeffCache.cpp src/Data/IrtamCoeffParse.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamState.cpp)
target_include_directories(test_hdr_irtambracket PRIVATE src libs/glad/include libs/glm)
add_test(NAME hdr_irtambracket COMMAND test_hdr_irtambracket)
add_executable(test_hdr_all_six tests/test_hdr_all_six.cpp src/Data/RadioPropagationAdapter.cpp src/Utils/Igrf.cpp src/Data/IrtamCoeffCache.cpp src/Data/IrtamCoeffParse.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamState.cpp)
target_include_directories(test_hdr_all_six PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_hdr_all_six PRIVATE CURL::libcurl)
add_test(NAME hdr_all_six COMMAND test_hdr_all_six)
find_package(Python3 COMPONENTS Interpreter)
if(Python3_Interpreter_FOUND)
    add_test(NAME hdr_odr COMMAND ${Python3_EXECUTABLE} ${CMAKE_SOURCE_DIR}/tests/hdr_odr_check.py)
else()
    add_test(NAME hdr_odr COMMAND ${CMAKE_COMMAND} -E env python3 ${CMAKE_SOURCE_DIR}/tests/hdr_odr_check.py)
endif()
add_executable(test_van_allen_belts tests/test_van_allen_belts.cpp)
target_include_directories(test_van_allen_belts PRIVATE src libs/glad/include libs/glm)
add_test(NAME van_allen_belts COMMAND test_van_allen_belts)
add_executable(test_solar_wind_delay tests/test_solar_wind_delay.cpp)
target_include_directories(test_solar_wind_delay PRIVATE src libs/glm)
add_test(NAME solar_wind_delay COMMAND test_solar_wind_delay)
add_executable(test_igrf_full tests/test_igrf_full.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_igrf_full PRIVATE src libs/glm libs/glad/include)
add_test(NAME igrf_full COMMAND test_igrf_full)
# DW.53-S11: persistencia atomica de settings.cfg (puro, sin GL ni red).
add_executable(test_settings_atomic tests/test_settings_atomic.cpp)
target_include_directories(test_settings_atomic PRIVATE src)
add_test(NAME settings_atomic COMMAND test_settings_atomic)
# DW.51-S1: oro del bottomside F2 IRI.
add_executable(test_f2_bottomside tests/test_f2_bottomside.cpp)
target_include_directories(test_f2_bottomside PRIVATE src libs/glad/include libs/glm)
add_test(NAME f2_bottomside COMMAND test_f2_bottomside)
# DW.54-S2: eje dipolar IGRF-14 grado 1.
add_executable(test_dipole_axis tests/test_dipole_axis.cpp)
target_include_directories(test_dipole_axis PRIVATE src libs/glad/include libs/glm)
add_test(NAME dipole_axis COMMAND test_dipole_axis)
# DW.57-S5: registro unico de rejilla (centros).
add_executable(test_grid_coords tests/test_grid_coords.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamCoeffParse.cpp src/Data/IrtamCoeffCache.cpp)
target_include_directories(test_grid_coords PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_grid_coords PRIVATE CURL::libcurl)
add_test(NAME grid_coords COMMAND test_grid_coords)
# DW.58-S6: wrap antimeridiano en sampleGrid.
add_executable(test_grid_wrap tests/test_grid_wrap.cpp)
target_include_directories(test_grid_wrap PRIVATE src libs/glad/include libs/glm)
add_test(NAME grid_wrap COMMAND test_grid_wrap)
# DW.59-S7: rayo-esfera del picking de ionosondas.
add_executable(test_hit_sphere tests/test_hit_sphere.cpp)
target_include_directories(test_hit_sphere PRIVATE src libs/glad/include libs/glm)
add_test(NAME hit_sphere COMMAND test_hit_sphere)
# DW.60-S8: estado honesto del viento.
add_executable(test_wind_freshness tests/test_wind_freshness.cpp)
target_include_directories(test_wind_freshness PRIVATE src)
add_test(NAME wind_freshness COMMAND test_wind_freshness)
# DW.64-R2: experimento de fondo a-e (diagnostico, no adopta variante).
add_executable(test_idw_background tests/test_idw_background.cpp src/Data/IrtamGridEval.cpp src/Data/IrtamCoeffParse.cpp src/Data/IrtamCoeffCache.cpp)
target_include_directories(test_idw_background PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_idw_background PRIVATE CURL::libcurl)
add_test(NAME idw_background COMMAND test_idw_background)
# DW.61-S9: oros HF (LUF capa D, D-RAP, secante P.533).
add_executable(test_hf_luf tests/test_hf_luf.cpp)
target_include_directories(test_hf_luf PRIVATE src libs/glad/include libs/glm)
add_test(NAME hf_luf COMMAND test_hf_luf)
# DW.66-F1: MUF Es en banda y horizonte.
add_executable(test_es_band tests/test_es_band.cpp)
target_include_directories(test_es_band PRIVATE src libs/glad/include libs/glm)
add_test(NAME es_band COMMAND test_es_band)
# DW.67-G1/G2: nearest-foEs y minimo por salto.
add_executable(test_es_nearest tests/test_es_nearest.cpp)
target_include_directories(test_es_nearest PRIVATE src libs/glad/include libs/glm)
add_test(NAME es_nearest COMMAND test_es_nearest)
# DW.68-P1: captura cusp y OFF byte-id
add_executable(test_cusp_capture tests/test_cusp_capture.cpp)
target_include_directories(test_cusp_capture PRIVATE src libs/glad/include libs/glm)
add_test(NAME cusp_capture COMMAND test_cusp_capture)

# DW.73-P1b: inWindow sobre pie real (pure logic, sin GL).
add_executable(test_p1_inwindow tests/test_p1_inwindow.cpp)
target_include_directories(test_p1_inwindow PRIVATE src libs/glad/include libs/glm)
add_test(NAME p1_inwindow COMMAND test_p1_inwindow)

# DW.74-P1d: diagnostico pies P2 vs ventana cusp (sin cambio captura, no PASS)
add_executable(test_p1d_foot_window_diag tests/test_p1d_foot_window_diag.cpp)
target_include_directories(test_p1d_foot_window_diag PRIVATE src libs/glad/include libs/glm)
add_test(NAME p1d_foot_window_diag COMMAND test_p1d_foot_window_diag)

# DW.74-DA: diagnostico D1 (declared foot MLT vs live sun) - sin cambio captura
add_executable(test_dw74_da_diag tests/test_dw74_da_diag.cpp)
target_include_directories(test_dw74_da_diag PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_da_diag COMMAND test_dw74_da_diag)
# DW.74-DC-P1: observabilidad proximidad boca cuspide (sin cambio captura)
add_executable(test_dw74_dc_p1_obs tests/test_dw74_dc_p1_obs.cpp)
target_include_directories(test_dw74_dc_p1_obs PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_dc_p1_obs COMMAND test_dw74_dc_p1_obs)
# DW.74-DC-P1 PR2: kernel w(d) captura geom boca (flag OFF, ON cambia RNG)
add_executable(test_dw74_dc_p1_pr2_kernel tests/test_dw74_dc_p1_pr2_kernel.cpp)
target_include_directories(test_dw74_dc_p1_pr2_kernel PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_dc_p1_pr2_kernel COMMAND test_dw74_dc_p1_pr2_kernel)
# DW.74-DC-P1 PR3: pEntrySm en captura mouth + transporte desde entry
add_executable(test_dw74_dc_p1_pr3_entry tests/test_dw74_dc_p1_pr3_entry.cpp)
target_include_directories(test_dw74_dc_p1_pr3_entry PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_dc_p1_pr3_entry COMMAND test_dw74_dc_p1_pr3_entry)
# DW.74-DD-P2: guiado declarado hacia boca (no MHD), flag OFF
add_executable(test_dw74_dd_p2_guidance tests/test_dw74_dd_p2_guidance.cpp)
target_include_directories(test_dw74_dd_p2_guidance PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_dd_p2_guidance COMMAND test_dw74_dd_p2_guidance)
# DW.74-CHAIN-MEASURE-P1: fixture medici?n cadena ON (solo test, sin cambio src)
add_executable(test_dw74_chain_on_measure tests/test_dw74_chain_on_measure.cpp)
target_include_directories(test_dw74_chain_on_measure PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_chain_on_measure COMMAND test_dw74_chain_on_measure)
# DW.74-DF-P1: criterio f?sico/medible independiente (medici?n, sin cambio src)
add_executable(test_dw74_df_p1_measure tests/test_dw74_df_p1_measure.cpp)
target_include_directories(test_dw74_df_p1_measure PRIVATE src libs/glad/include libs/glm)
add_test(NAME dw74_df_p1_measure COMMAND test_dw74_df_p1_measure)
# DW.69-P2: transporte campo-alineado
add_executable(test_solar_wind_transport tests/test_solar_wind_transport.cpp)
target_include_directories(test_solar_wind_transport PRIVATE src libs/glad/include libs/glm)
add_test(NAME solar_wind_transport COMMAND test_solar_wind_transport)

add_executable(test_dipole_fieldline tests/test_dipole_fieldline.cpp)
target_include_directories(test_dipole_fieldline PRIVATE src libs/glad/include libs/glm)
add_test(NAME dipole_fieldline COMMAND test_dipole_fieldline)
# DW.69-P2: conversion GMST + SolarPosition + GSE->GSM->SM
add_executable(test_p2_conversion tests/test_p2_conversion.cpp src/Data/OrbitProp.cpp src/Utils/SolarPosition.cpp)
target_include_directories(test_p2_conversion PRIVATE src libs/glad/include libs/glm)
add_test(NAME p2_conversion COMMAND test_p2_conversion)
# DW.70-P3
add_executable(test_aurora_cusp_marker tests/test_aurora_cusp_marker.cpp)
target_include_directories(test_aurora_cusp_marker PRIVATE src libs/glad/include libs/glm)
add_test(NAME aurora_cusp_marker COMMAND test_aurora_cusp_marker)
# DW.71-P4b: gate visual REAL (GLFW+glad, FBO 640x360, GL>=4.0 o skip 77).
# Sustituye al test glClear-only (eliminado: no era evidencia).
add_executable(test_p4b_visual
  tests/test_p4b_visual.cpp
  src/Ionosphere/SolarWindRiver.cpp
  src/Ionosphere/AuroraCurtains.cpp
  src/Data/IrtamGridEval.cpp
  src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_p4b_visual PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_p4b_visual PRIVATE glfw glad)
if(WIN32)
  target_link_libraries(test_p4b_visual PRIVATE opengl32)
endif()
add_test(NAME p4b_visual COMMAND test_p4b_visual)
# 77 = NO MEDIBLE (sin GL>=4.0 / sin display): ctest lo reporta SKIP, nunca PASS.
set_tests_properties(p4b_visual PROPERTIES SKIP_RETURN_CODE 77)

# DW.87 PR2: smoke visual FBO MagnetosphereLayer fieldLineV2 (GL>=4.0 o skip 77)
add_executable(test_dw87_pr2_smoke
  tests/test_dw87_pr2_smoke.cpp
  src/Ionosphere/MagnetosphereLayer.cpp
  src/Data/IrtamGridEval.cpp
  src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_dw87_pr2_smoke PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_dw87_pr2_smoke PRIVATE glfw glad)
if(WIN32)
  target_link_libraries(test_dw87_pr2_smoke PRIVATE opengl32)
endif()
add_test(NAME dw87_pr2_smoke COMMAND test_dw87_pr2_smoke)
set_tests_properties(dw87_pr2_smoke PROPERTIES SKIP_RETURN_CODE 77)
# DW.74-DE P1: funnel overlay declarado (flag OFF, no MHD/no f?sico)
add_executable(test_dw74_de_p1_smoke
  tests/test_dw74_de_p1_smoke.cpp
  src/Ionosphere/MagnetosphereLayer.cpp
  src/Data/IrtamGridEval.cpp
  src/Data/IrtamCoeffParse.cpp)
target_include_directories(test_dw74_de_p1_smoke PRIVATE src libs/glad/include libs/glm)
target_link_libraries(test_dw74_de_p1_smoke PRIVATE glfw glad)
if(WIN32)
  target_link_libraries(test_dw74_de_p1_smoke PRIVATE opengl32)
endif()
add_test(NAME dw74_de_p1_smoke COMMAND test_dw74_de_p1_smoke)
set_tests_properties(dw74_de_p1_smoke PROPERTIES SKIP_RETURN_CODE 77)
# DW.71-P4
add_executable(test_cusp_visual tests/test_cusp_visual.cpp)
target_include_directories(test_cusp_visual PRIVATE src libs/glad/include libs/glm)
add_test(NAME cusp_visual COMMAND test_cusp_visual)

# DW.87-DF PR1: campo dipolo + B_eff uniforme, trazado RK2 (puro, sin GL)
# P1-1: incluye src/Utils/Igrf.cpp para el gate A2 (sentido vs IGRF produccion)
add_executable(test_fieldline_model_df tests/test_fieldline_model_df.cpp src/Utils/Igrf.cpp)
target_include_directories(test_fieldline_model_df PRIVATE src libs/glad/include libs/glm)
add_test(NAME fieldline_model_df COMMAND test_fieldline_model_df)