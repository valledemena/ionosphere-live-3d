# Manifiesto DW.48 — UI oculta, estado HF completo

CWD absoluto: `C:\Users\unknown\Desktop\ionosphere-live-3d\captures\`

Camara fija rx=0.350 ry=0.000, cineSpeed=0, replay=1, replayEpoch=1795952100,
auroraEpoch=1795957740, Kp=0.00 en los 10 pasos. hideUI=true (sin panel ni modal).

| paso | slice | estado | PNG | SHA256 | dist | viento | h' | elev | hfMuf | hfFot | hfLuf | hops | contraste | par estricto |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| 0 | V5a | OFF | `app_20261129_121250.png` | `61380f9bb95ffba80ba27f292db19a2668f517aff9618d33ed46b21f85a3417c` | 38 | 454.2 | 221.6 | 4.17 | 24.88 | 21.15 | 12.17 | 3 | 12.47 | NO |
| 1 | V5a | ON | `app_20261129_121302.png` | `a0722f2366c23b3eca70cd36e3c2c2e2eee1a5f718c62d8dab49f9e5615939eb` | 38 | 456.0 | 221.6 | 4.17 | 24.88 | 21.15 | 12.17 | 3 | 12.21 | NO |
| 2 | V7 | OFF | `app_20261129_121314.png` | `2c2db515a539accd2df92084b389c61138dafa763300a79e47f3ba56de211796` | 3 | 456.0 | 221.6 | 4.17 | 24.88 | 21.15 | 12.17 | 3 | 119.25 | NO |
| 3 | V7 | ON | `app_20261129_121351.png` | `34ffff66c5bc742b6d700d37107ef4a98f1e9cf45edb655ebbf41271b217b3fd` | 3 | 456.0 | 223.7 | 4.26 | 21.73 | 18.47 | 11.93 | 3 | 127.82 | NO |
| 4 | V4 | OFF | `app_20261129_121428.png` | `d1aa636319b7a72baef400c64038e0061d8dc6e4c8ae515cf65ebfa4b16e378c` | 3 | 456.0 | 222.4 | 4.2 | 22.75 | 19.34 | 11.93 | 3 | 128.61 | NO |
| 5 | V4 | ON | `app_20261129_121505.png` | `c6a65812f80a7777f11e64c8141bc8d67aba4b944f970937670958cb9332d579` | 3 | 462.6 | 222.4 | 4.2 | 22.81 | 19.39 | 12.46 | 3 | 127.63 | NO |
| 6 | V6 | OFF | `app_20261129_121543.png` | `97428570f7e22bfb78a944a5a95ddb4923ca497927c8bbe0f837002241283dab` | 38 | 462.6 | 222.0 | 4.18 | 25.62 | 21.77 | 12.46 | 3 | 24.72 | SI |
| 7 | V6 | ON | `app_20261129_121554.png` | `a6b7aed69f1e6915afe6a2deb535deccfe0c45911fe67973be2b1b17db39f076` | 38 | 462.6 | 222.0 | 4.18 | 25.62 | 21.77 | 12.46 | 3 | 12.93 | SI |
| 8 | V12 | OFF | `app_20261129_121606.png` | `7d6bb0b09a4bf56028de54683e98e0acfc8cd58d9f4fb27f87a16ef6afaf248f` | 38 | 462.6 | 222.0 | 4.18 | 25.62 | 21.77 | 12.46 | 3 | 13.06 | SI |
| 9 | V12 | ON | `app_20261129_121618.png` | `d55fe0a6f2fee7c46a363074075966a36b886bec29a6485d971e779896142e35` | 38 | 462.6 | 222.0 | 4.18 | 25.62 | 21.77 | 12.46 | 3 | 12.38 | SI |

Contraste = max-min YAVG rejilla 3x3 (comando de DW.47-ADDENDUM); 12.21-128.61 > 5.
Pares estrictos: V6 (6/7) y V12 (8/9). NO estrictos: V5a (viento), V7 (h'/HF), V4 (viento/LUF).
Proxy de no-uniformidad, NO prueba del efecto del flag.

## Veredictos del verificador (DW.48)

- **V6 `dofEnabled` — PASS VISUAL** (el primero del plan). Par ESTRICTO:
  18 campos y cámara idénticos, `rx=0.350`, `ry=0`, `cineSpeed=0`,
  UI oculta, `cineMode=true` en ambos. Diferencia de render clara y
  localizada: OFF globo con halo verde y partículas suaves, ON fondo
  negro, halo desaparece y puntos nítidos. El halo es específico de
  `cineMode=true` y dentro del par la única diferencia es `dofEnabled`:
  cambio atribuible al flag. **PASS solo visual**: no cierra coste ni
  criterios globales y no autoriza merge.
- **V5a** — PARCIAL/NO VERIFICADO (par NO ESTRICTO: viento 454,2/456,0;
  sin UI no se ve grading global).
- **V7** — PARCIAL/NO VERIFICADO (par NO ESTRICTO: `h'` 221,6/223,7,
  elev 4,17/4,26, HF MUF/FOT/LUF cambian; anillo verde/cian en ambos,
  sin cortinas en ON).
- **V4** — PARCIAL/NO VERIFICADO (par NO ESTRICTO: viento 456,0/462,6,
  LUF 11,93/12,46; fondo oscuro en ambos).
- **V12** — NO VERIFICADO (par ESTRICTO y sin UI, pero composición casi
  idéntica: sólo partículas animadas baseline; no se observa cambio de
  wind state).

Coste: `DRAW_GATE` no aplicable (0 draws), frame NO MEDIBLE (DW.38-DW.44),
coste real NO VERIFICADO. El PASS de V6 es por slice y sólo visual.
