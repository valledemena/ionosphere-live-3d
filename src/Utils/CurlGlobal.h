#pragma once
// P1-10: curl_global_init NO es thread-safe (libcurl docs): debe llamarse
// una vez, antes de que cualquier otro hilo use curl. Los adapters se
// construyen en hilos distintos (main y fetchWorker), asi que cada uno
// llamaba curl_global_init por su cuenta => carrera teorica en el arranque.
//
// Wrapper unico con std::call_once (patron ya usado por VoyagerAdapter):
// todas las llamadas pasan por aqui; la primera inicializa, el resto no-op.
// Sin cleanup (curl_global_cleanup): los adapters viven toda la vida del
// proceso y el orden de destruccion con hilos detached no es garantizable.
#include <curl/curl.h>
#include <mutex>

namespace curlglobal {

inline void ensureInit() {
    static std::once_flag flag;
    std::call_once(flag, []() { curl_global_init(CURL_GLOBAL_DEFAULT); });
}

}  // namespace curlglobal
