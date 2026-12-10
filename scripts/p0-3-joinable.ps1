# P0-3: convertir hilos detached en joinables (worker_ + join en destructor)
$ErrorActionPreference = "Stop"

# (clase, variable capturada en lambda, cuerpo de fetch del lambda en una linea por linea)
$std = @(
  @{f="WsprAdapter";  cap="utc";    call="fetch(utc);"},
  @{f="CmeAdapter";   cap="utc";    call="fetch(utc);"},
  @{f="StormAdapter"; cap="utc";    call="fetch(utc);"},
  @{f="FlareAdapter"; cap="utc";    call="fetch(utc);"},
  @{f="RbeAdapter";   cap="utc";    call="fetch(utc);"},
  @{f="AeAdapter";    cap="utc";    call="fetch(utc);"},
  @{f="DiasAdapter";  cap="utc";    call="fetch(utc);"},
  @{f="EbroAdapter";  cap="utc";    call="fetch(utc);"},
  @{f="SolImageAdapter"; cap="utc"; call="fetch(utc);"},
  @{f="VoyagerAdapter"; cap="utc";   call="fetch(utc);"},
  @{f="TleAdapter";   cap="utc";    call="fetch(utc);"},
  @{f="Kc2gAdapter";  cap="nowUtc"; call="fetch(nowUtc);"}
)

foreach ($a in $std) {
  $h = "src/Data/$($a.f).h"
  $c = "src/Data/$($a.f).cpp"
  $cls = $a.f

  # --- header ---
  $t = Get-Content $h -Raw
  if ($t -notmatch "worker_") {
    # include <thread>
    if ($t -notmatch "#include <thread>") {
      $t = $t -replace "(#include <atomic>)", "`$1`n#include <thread>"
    }
    # destructor publico tras void init();
    $t = $t -replace "(    void init\(\);)", @"
`$1
    // P0-3: el adapter no puede destruirse con un fetch detached en vuelo
    // (use-after-free en shutdown). Espera al fetch en curso: peor caso de
    // espera = timeout HTTP de este adapter (curl CURLOPT_TIMEOUT).
    ~$cls() { if (worker_.joinable()) worker_.join(); }
"@
    # miembro worker_ junto a fetching_
    $t = $t -replace "(    std::atomic<bool> fetching_\{false\};)", @"
`$1
    std::thread worker_;   // P0-3: joinable (antes detach)
"@
    [System.IO.File]::WriteAllText($h, $t, (New-Object System.Text.UTF8Encoding($false)))
  }

  # --- cpp ---
  $t = Get-Content $c -Raw
  $old = "    std::thread([this, $($a.cap)]() {`r`n        $($a.call)`r`n        fetching_.store(false);`r`n    }).detach();"
  $oldLf = "    std::thread([this, $($a.cap)]() {`n        $($a.call)`n        fetching_.store(false);`n    }).detach();"
  $new = "    // P0-3: el gate fetching_ garantiza que el worker anterior ya termino;`n    // el join es formal (nunca deberia bloquear aqui).`n    if (worker_.joinable()) worker_.join();`n    worker_ = std::thread([this, $($a.cap)]() {`n        $($a.call)`n        fetching_.store(false);`n    });"
  if ($t.Contains($old)) { $t = $t.Replace($old, ($new -replace "`n", "`r`n")) }
  elseif ($t.Contains($oldLf)) { $t = $t.Replace($oldLf, $new) }
  else { Write-Host "WARN cpp no match: $c"; continue }
  [System.IO.File]::WriteAllText($c, $t, (New-Object System.Text.UTF8Encoding($false)))
  Write-Host "OK $cls"
}

# --- GiroAdapter (lambda multilinea distinto) ---
$h = "src/Data/GiroAdapter.h"; $c = "src/Data/GiroAdapter.cpp"
$t = Get-Content $h -Raw
if ($t -notmatch "worker_") {
  $t = $t -replace "(#include <atomic>)", "`$1`n#include <thread>"
  $t = $t -replace "(    void init\(\);)", @"
`$1
    // P0-3: el adapter no puede destruirse con un fetch detached en vuelo
    // (use-after-free en shutdown). Espera al fetch en curso: peor caso =
    // ronda getbest (timeout por estacion x estaciones; ver pollRound).
    ~GiroAdapter() { if (worker_.joinable()) worker_.join(); }
"@
  $t = $t -replace "(    std::atomic<bool> fetching_\{false\};)", @"
`$1
    std::thread worker_;   // P0-3: joinable (antes detach)
"@
  [System.IO.File]::WriteAllText($h, $t, (New-Object System.Text.UTF8Encoding($false)))
}
$t = Get-Content $c -Raw
$old = "    std::thread([this]() {`n        if (copySamples().empty() && !fetchCatalog()) { fetching_.store(false); return; }`n        double now = (double)std::time(nullptr);`n        int ok = pollRound(now);`n        lastFetchUtc_ = now;`n        printf(`"[[GiroAdapter]] getbest async: %d stations updated\n`", ok);`n        fetching_.store(false);`n    }).detach();"
$old = $old -replace "\[\[GiroAdapter\]\]", "[GiroAdapter]"
$new = "    // P0-3: el gate fetching_ garantiza que el worker anterior ya termino.`n    if (worker_.joinable()) worker_.join();`n    worker_ = std::thread([this]() {`n        if (copySamples().empty() && !fetchCatalog()) { fetching_.store(false); return; }`n        double now = (double)std::time(nullptr);`n        int ok = pollRound(now);`n        lastFetchUtc_ = now;`n        printf(`"[GiroAdapter] getbest async: %d stations updated\n`", ok);`n        fetching_.store(false);`n    });"
if ($t.Contains($old)) { $t = $t.Replace($old, $new); [System.IO.File]::WriteAllText($c, $t, (New-Object System.Text.UTF8Encoding($false))); Write-Host "OK GiroAdapter" }
else { Write-Host "WARN GiroAdapter no match" }
