# Archivo de la sincronización del checkout local (2026-12-09)

Contexto: el checkout local de trabajo estaba en `eb6a7d6` (94 commits por
detrás de `origin/master`) con cambios sin commitear de sesiones anteriores.
Se sincronizó a `origin/master = 67cb5f3` (fast-forward) sin descartar nada:

- Los **cambios tracked** conflicaron con upstream al reaplicarlos y se
  conservaron: (a) en el stash local `stash@{0}` de la máquina original y
  (b) en este repo como parche completo: `stash-pre-sync-20261209.patch`
  (base `eb6a7d6`, formato `git stash show -p`, UTF-8 sin BOM).
- Los **17 ficheros untracked** que colisionaban con ficheros ahora trackeados
  upstream están en `untracked-pre-sync-20261209/` (mismas rutas relativas).

## Estado del análisis

Comparado fichero a fichero, el contenido parece una **versión anterior o
paralela de trabajo ya mergeado** (ejemplo: el `src/App.cpp` del stash añade el
wiring `magnetosphereFieldLineV2` de DW.87 PR2, mergeado como #100). No se pudo
probar hunk a hunk que todo esté incluido en master, así que no se aplicó.

## Cómo reutilizarlo si hiciera falta

```
git worktree add <dir> eb6a7d6
git apply --include=<fichero> docs/archive/stash-pre-sync-20261209.patch
```

Revisar el fichero resultante contra `origin/master` antes de reutilizar nada.
No se afirma que estos cambios sean válidos sobre el master actual.
