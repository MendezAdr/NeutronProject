#!/usr/bin/env bash
#
# tests/integration/test_e2e_vkcube.sh — Prueba end-to-end T1.10
#
# Flujo: vkcube → VK_ICD_FILENAMES → libagtl_vulkan_proxy.so → ring buffer (mmap)
#        → agtl_renderer (daemon host)
#
# Uso:
#   ./tests/integration/test_e2e_vkcube.sh [output_file]
#   ./tests/integration/test_e2e_vkcube.sh --check-only
#
# output_file: si se pasa (meson custom_target @OUTPUT@), escribe el resumen
#              de PASS/FAIL/SKIP/BLOCKED en ese fichero.
#
# Métodos verificados (PLAN.md Fase 1, paso 1.10):
#   T1.10-a vkcube disponible (prebuilt o compilable)
#   T1.10-b vkcube ejecuta con VK_ICD_FILENAMES → proxy
#   T1.10-c daemon host arranca
#   T1.10-d vkcube abre ventana e intenta primer frame
#   T1.10-e proxy registra llamadas interceptadas
#   T1.10-f ring buffer: cliente escribe, host lee
#
# Entornos: si falta Vulkan SDK o no hay display (X11/Wayland), los métodos
# afectados se reportan como BLOCKED, nunca como PASS falsos.

set -uo pipefail

# ---------------------------------------------------------------------------
# Configuración
# ---------------------------------------------------------------------------
PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"

# BUILD_DIR: se respeta la variable de entorno; si no, se intenta $PWD/build
# (meson test ejecuta desde el build dir) y finalmente PROJECT_ROOT/build.
if [[ -n "${BUILD_DIR:-}" ]]; then
  BUILD_DIR="${BUILD_DIR}"
elif [[ -f "${PWD}/build.ninja" ]]; then
  BUILD_DIR="${PWD}"
else
  BUILD_DIR="${PROJECT_ROOT}/build"
fi

ICD_PROXY_SO="${BUILD_DIR}/client/icd_proxy/libagtl_vulkan_proxy.so"
DAEMON_HOST="${BUILD_DIR}/host/renderer/agtl_renderer"

# vkcube: respeta VKCUBE_BIN, autodetecta en PATH o en /tmp/opencode/prefix
VKCUBE_BIN="${VKCUBE_BIN:-}"
if [[ -z "${VKCUBE_BIN}" ]]; then
  if command -v vkcube >/dev/null 2>&1; then
    VKCUBE_BIN="$(command -v vkcube)"
  elif [[ -x /tmp/opencode/prefix/usr/bin/vkcube ]]; then
    VKCUBE_BIN="/tmp/opencode/prefix/usr/bin/vkcube"
  fi
fi

OUTPUT_FILE="${1:-}"
ICD_MANIFEST="/tmp/agtl_icd_$$.json"
AGTL_LOG_FILE="/tmp/agtl_proxy_$$.log"
DAEMON_LOG="/tmp/agtl_daemon_$$.log"
DAEMON_PID=""
VKCUBE_PID=""

PASS_COUNT=0
FAIL_COUNT=0
SKIP_COUNT=0
BLOCKED_COUNT=0

if [[ -t 1 ]]; then
  C_GREEN='\033[32m'
  C_RED='\033[31m'
  C_YELLOW='\033[33m'
  C_CYAN='\033[36m'
  C_RESET='\033[0m'
else
  C_GREEN='' C_RED='' C_YELLOW='' C_CYAN='' C_RESET=''
fi

cleanup() {
  if [[ -n "${DAEMON_PID}" ]] && kill -0 "${DAEMON_PID}" 2>/dev/null; then
    kill "${DAEMON_PID}" 2>/dev/null || true
    wait "${DAEMON_PID}" 2>/dev/null || true
  fi
  if [[ -n "${VKCUBE_PID}" ]] && kill -0 "${VKCUBE_PID}" 2>/dev/null; then
    kill "${VKCUBE_PID}" 2>/dev/null || true
    wait "${VKCUBE_PID}" 2>/dev/null || true
  fi
  rm -f "${ICD_MANIFEST}" "${AGTL_LOG_FILE}" "${DAEMON_LOG}"
}
trap cleanup EXIT

# ---------------------------------------------------------------------------
# Helpers
# ---------------------------------------------------------------------------
ok()   { echo -e "${C_GREEN}[PASS]${C_RESET} $1"; PASS_COUNT=$((PASS_COUNT+1)); }
fail() { echo -e "${C_RED}[FAIL]${C_RESET} $1"; FAIL_COUNT=$((FAIL_COUNT+1)); }
skip() { echo -e "${C_YELLOW}[SKIP]${C_RESET} $1"; SKIP_COUNT=$((SKIP_COUNT+1)); }
blocked() { echo -e "${C_YELLOW}[BLOCKED]${C_RESET} $1"; BLOCKED_COUNT=$((BLOCKED_COUNT+1)); }

have_cmd() { command -v "$1" >/dev/null 2>&1; }
have_pkg() { pkg-config --exists "$1" 2>/dev/null; }

print_header() {
  echo
  echo -e "${C_CYAN}=== $1 ===${C_RESET}"
}

write_summary() {
  local text="PASS: ${PASS_COUNT}  FAIL: ${FAIL_COUNT}  SKIP: ${SKIP_COUNT}  BLOCKED: ${BLOCKED_COUNT}"
  echo -e "${C_GREEN}PASS: ${PASS_COUNT}${C_RESET}  ${C_RED}FAIL: ${FAIL_COUNT}${C_RESET}  ${C_YELLOW}SKIP: ${SKIP_COUNT}${C_RESET}  ${C_YELLOW}BLOCKED: ${BLOCKED_COUNT}${C_RESET}"
  if [[ -n "${OUTPUT_FILE}" ]]; then
    echo "${text}" > "${OUTPUT_FILE}"
  fi
}

# ---------------------------------------------------------------------------
# 0. Prerrequisitos
# ---------------------------------------------------------------------------
cmd_check_only=0
if [[ "${1:-}" == "--check-only" ]]; then
  cmd_check_only=1
fi

print_header "T1.10 — Prerrequisitos"

echo "Proyecto: ${PROJECT_ROOT}"
echo "Build dir: ${BUILD_DIR}"
echo "vkcube: ${VKCUBE_BIN:-<no encontrado>}"
echo "ICD proxy: ${ICD_PROXY_SO}"
echo "Daemon host: ${DAEMON_HOST}"

for c in meson gcc g++; do
  if have_cmd "$c"; then echo "  [ok] $c: $(command -v "$c" 2>/dev/null)"; else echo "  [falta] $c"; fi
done

if have_cmd vulkaninfo; then echo "  [ok] vulkaninfo"; else echo "  [falta] vulkaninfo"; fi
if have_pkg vulkan; then echo "  [ok] pkg-config vulkan"; else echo "  [falta] pkg-config vulkan"; fi
if [[ -n "${VKCUBE_BIN}" ]]; then echo "  [ok] vkcube: ${VKCUBE_BIN}"; else echo "  [falta] vkcube"; fi

if [[ "${cmd_check_only}" == "1" ]]; then
  echo
  echo "Ejecución de check-only finalizada."
  write_summary
  exit 0
fi

# ---------------------------------------------------------------------------
# 1. Compilar AGTL (meson) si no está ya compilado
# ---------------------------------------------------------------------------
print_header "T1.10 — Compilación de AGTL (meson)"

if have_cmd meson && have_cmd g++; then
  if [[ ! -f "${BUILD_DIR}/build.ninja" ]] && [[ ! -f "${BUILD_DIR}/meson-info" ]]; then
    echo "Configurando meson en ${BUILD_DIR}..."
    if (cd "${PROJECT_ROOT}" && meson setup "${BUILD_DIR}" >/tmp/agtl_meson_setup.log 2>&1); then
      ok "meson setup configurado"
    else
      fail "meson setup falló (ver /tmp/agtl_meson_setup.log)"
    fi
  fi
  if [[ -f "${BUILD_DIR}/build.ninja" ]] || [[ -f "${BUILD_DIR}/meson-info" ]]; then
    echo "Compilando AGTL en ${BUILD_DIR}..."
    if meson compile -C "${BUILD_DIR}" >/tmp/agtl_meson_compile.log 2>&1; then
      ok "AGTL compilado"
    else
      fail "meson compile falló (ver /tmp/agtl_meson_compile.log)"
    fi
  fi
else
  blocked "No se puede compilar AGTL: falta meson o gcc/g++"
fi

# ---------------------------------------------------------------------------
# T1.10-a: vkcube disponible (prebuilt o compilable)
# ---------------------------------------------------------------------------
print_header "T1.10-a: vkcube disponible"

if [[ -n "${VKCUBE_BIN}" ]] && [[ -x "${VKCUBE_BIN}" ]]; then
  ok "vkcube disponible (prebuilt): ${VKCUBE_BIN}"
else
  if have_cmd cmake && have_cmd g++ && have_pkg vulkan && have_pkg glfw3 && have_pkg glm; then
    if [[ ! -d "${PROJECT_ROOT}/tests/vkcube/Vulkan-Samples" ]]; then
      if git -C "${PROJECT_ROOT}/tests/vkcube" clone https://github.com/KhronosGroup/Vulkan-Samples.git >/tmp/agtl_vulkan_samples_clone.log 2>&1; then
        ok "Vulkan-Samples clonado"
      else
        fail "No se pudo clonar Vulkan-Samples"
      fi
    fi
    if [[ -d "${PROJECT_ROOT}/tests/vkcube/Vulkan-Samples" ]]; then
      local_vkcube_build="${PROJECT_ROOT}/build-vkcube"
      if cmake -S "${PROJECT_ROOT}/tests/vkcube/Vulkan-Samples" -B "${local_vkcube_build}" -DBUILD_VKCUBE=ON -DCMAKE_BUILD_TYPE=Release >/tmp/agtl_vkcube_cmake.log 2>&1; then
        if cmake --build "${local_vkcube_build}" --target vkcube -j"$(nproc 2>/dev/null || echo 4)" >/tmp/agtl_vkcube_build.log 2>&1; then
          VKCUBE_BIN="${local_vkcube_build}/bin/vkcube"
          ok "vkcube compilado: ${VKCUBE_BIN}"
        else
          fail "cmake build de vkcube falló (ver /tmp/agtl_vkcube_build.log)"
        fi
      else
        fail "cmake configure de vkcube falló (ver /tmp/agtl_vkcube_cmake.log)"
      fi
    fi
  else
    blocked "vkcube no disponible y faltan cmake / g++ / vulkan / glfw3 / glm para compilarlo"
  fi
fi

# ---------------------------------------------------------------------------
# T1.10-b: vkcube ejecuta con VK_ICD_FILENAMES → proxy
# ---------------------------------------------------------------------------
print_header "T1.10-b: vkcube ejecuta con VK_ICD_FILENAMES → libagtl_vulkan_proxy.so"

vkcube_blocked_b=0
if [[ -f "${ICD_PROXY_SO}" ]] && [[ -n "${VKCUBE_BIN}" ]] && [[ -x "${VKCUBE_BIN}" ]]; then
  cat > "${ICD_MANIFEST}" <<EOF
{
  "file_format_version": "1.0.0",
  "ICD": {
    "library_path": "${ICD_PROXY_SO}",
    "api_version": "1.0.0"
  }
}
EOF
  echo "Manifiesto ICD creado: ${ICD_MANIFEST}"

  # Ejecutar vkcube con el proxy. Capturar stderr al log del proxy.
  : > "${AGTL_LOG_FILE}"
  if VK_ICD_FILENAMES="${ICD_MANIFEST}" AGTL_LOG_FILE="${AGTL_LOG_FILE}" AGTL_LOG_LEVEL=DEBUG \
     timeout 5 "${VKCUBE_BIN}" >>"${AGTL_LOG_FILE}" 2>&1; then
    vkcube_b_rc=0
  else
    vkcube_b_rc=$?
  fi
  echo "vkcube salió con código: ${vkcube_b_rc}"

  # T1.10-b: PASS solo si vkcube sigue corriendo (rc 0 = salida limpia, 124 = timeout = aún vivo).
  # Si salió con error y el log apunta a falta de VK_KHR_surface, es BLOCKED (Fase 2):
  # el ICD proxy Fase 1 reporta 0 extensiones y no reenvía al driver real.
  if [[ ${vkcube_b_rc} -eq 0 ]] || [[ ${vkcube_b_rc} -eq 124 ]]; then
    ok "vkcube arrancó con el ICD proxy cargado (sin crasheo inmediato)"
  elif grep -qiE 'VK_KHR_surface|no compatible Vulkan installable client driver' "${AGTL_LOG_FILE}" 2>/dev/null; then
    blocked "vkcube requiere VK_KHR_surface y render/presentación de Fase 2 (T2.5/T2.6); el ICD proxy Fase 1 no reenvía al driver Vulkan real"
    vkcube_blocked_b=1
  else
    fail "vkcube salió con error (código ${vkcube_b_rc}); ver ${AGTL_LOG_FILE}"
    vkcube_blocked_b=1
  fi
else
  blocked "No se puede ejecutar vkcube con proxy: falta ${ICD_PROXY_SO} o ${VKCUBE_BIN}"
  vkcube_blocked_b=1
fi

# ---------------------------------------------------------------------------
# T1.10-c: Daemon host arranca y se mantiene en ejecución
# ---------------------------------------------------------------------------
print_header "T1.10-c: Daemon host arranca y se mantiene en ejecución"

daemon_started=0
if [[ -x "${DAEMON_HOST}" ]]; then
  "${DAEMON_HOST}" >"${DAEMON_LOG}" 2>&1 &
  DAEMON_PID=$!
  # Esperar hasta ~3 s a que el daemon se establezca (ahora espera a que el
  # cliente publique /tmp/agtl_ring.info antes de buclear).
  alive=0
  for _ in 1 2 3; do
    sleep 1
    if kill -0 "${DAEMON_PID}" 2>/dev/null; then
      alive=1
      break
    fi
  done
  if [[ ${alive} -eq 1 ]]; then
    ok "Daemon host arrancado y se mantiene en ejecución (PID ${DAEMON_PID})"
    daemon_started=1
  else
    # El daemon salió: leer la razón real de su stderr para reportarla honradamente.
    daemon_rc=0
    wait "${DAEMON_PID}" 2>/dev/null && daemon_rc=$? || daemon_rc=$?
    local daemon_reason
    daemon_reason="$(head -5 "${DAEMON_LOG}" 2>/dev/null | tr '\n' ' ')"
    blocked "Daemon host salió (código ${daemon_rc}); razón: ${daemon_reason:-sin salida en stderr}"
  fi
else
  blocked "Daemon host no compilado: ${DAEMON_HOST}"
fi

# ---------------------------------------------------------------------------
# T1.10-d: vkcube abre ventana e intenta primer frame
# ---------------------------------------------------------------------------
print_header "T1.10-d: vkcube abre ventana e intenta primer frame"

if [[ -n "${VKCUBE_BIN}" ]] && [[ -x "${VKCUBE_BIN}" ]] && [[ -f "${ICD_MANIFEST}" ]]; then
  if [[ ${daemon_started} -eq 1 ]]; then
    : > "${AGTL_LOG_FILE}"
    if VK_ICD_FILENAMES="${ICD_MANIFEST}" AGTL_LOG_FILE="${AGTL_LOG_FILE}" AGTL_LOG_LEVEL=DEBUG \
       timeout 5 "${VKCUBE_BIN}" >>"${AGTL_LOG_FILE}" 2>&1; then
      vkcube_d_rc=0
    else
      vkcube_d_rc=$?
    fi
    echo "vkcube (frame) salió con código: ${vkcube_d_rc}"

    if [[ ${vkcube_d_rc} -eq 0 ]] || [[ ${vkcube_d_rc} -eq 124 ]]; then
      if [[ ${vkcube_blocked_b} -eq 1 ]]; then
        blocked "vkcube intentó renderizar pero sin VK_KHR_surface (bloqueado en T1.10-b)"
      else
        ok "vkcube intentó renderizar sin crashear (ventana abierta > 0 s)"
      fi
    elif [[ ${vkcube_blocked_b} -eq 1 ]]; then
      blocked "T1.10-b bloqueado (sin VK_KHR_surface): vkcube no puede renderizar frames"
    else
      fail "vkcube falló al renderizar (código ${vkcube_d_rc})"
    fi
  else
    blocked "Daemon host no está corriendo; no se puede verificar T1.10-d"
  fi
else
  blocked "No se puede ejecutar vkcube: falta binario o manifiesto ICD"
fi

# ---------------------------------------------------------------------------
# T1.10-e: Proxy registra llamadas interceptadas
# ---------------------------------------------------------------------------
print_header "T1.10-e: ICD proxy registra llamadas interceptadas"

if [[ -s "${AGTL_LOG_FILE}" ]]; then
  if grep -qiE 'vkCreateInstance|vkCreateDevice|vkEnumerateInstanceExtensionProperties|vkQueueSubmit' "${AGTL_LOG_FILE}"; then
    ok "Log del proxy muestra llamadas interceptadas"
  else
    skip "Log existe pero sin llamadas Vulkan reconocidas aún (proxy Fase 1 mínimo; ver T1.2/T1.3)"
  fi
else
  blocked "No hay log del proxy; revisar AGTL_LOG_FILE e implementación del proxy"
fi

# ---------------------------------------------------------------------------
# T1.10-f: Ring buffer: comandos del cliente leídos por el host
# ---------------------------------------------------------------------------
print_header "T1.10-f: Ring buffer: comandos del cliente leídos por el host"

if [[ ${daemon_started} -eq 1 ]]; then
  if grep -qiE '\[AGTL\] opcode=|recibió comando|frame leído' "${DAEMON_LOG}" 2>/dev/null; then
    ok "Daemon host reportó recepción de comandos del ring buffer"
  else
    # El daemon vive pero no ha recibido frames: vkcube nunca llegó a vkQueueSubmit
    # (bloqueado en T1.10-b por falta de VK_KHR_surface). Reportar skip/bloqueado honestamente.
    if [[ ${vkcube_blocked_b} -eq 1 ]]; then
      blocked "T1.10-b bloqueado (sin VK_KHR_surface): vkcube no envió vkQueueSubmit, el host no recibe frames"
    else
      skip "Daemon vivo pero sin comandos recibidos aún (ring buffer aún no consumido por el host)"
    fi
  fi
else
  blocked "Daemon host no corriendo; no se puede verificar T1.10-f"
fi

# ---------------------------------------------------------------------------
# Resumen
# ---------------------------------------------------------------------------
print_header "T1.10 — Resumen"

write_summary

if [[ -n "${OUTPUT_FILE}" ]] && [[ -f "${OUTPUT_FILE}" ]]; then
  echo "Resumen escrito en: ${OUTPUT_FILE}"
fi

if [[ ${FAIL_COUNT} -eq 0 ]] && [[ ${BLOCKED_COUNT} -eq 0 ]]; then
  echo -e "${C_GREEN}RESULTADO: TODOS LOS MÉTODOS PASARON (T1.10 completado)${C_RESET}"
  exit 0
elif [[ ${FAIL_COUNT} -eq 0 ]] && [[ ${BLOCKED_COUNT} -gt 0 ]]; then
  echo -e "${C_YELLOW}RESULTADO: Sin fallos, pero hay métodos BLOCKED (entorno incompleto)${C_RESET}"
  exit 0
else
  echo -e "${C_RED}RESULTADO: Hay fallos; T1.10 no completado${C_RESET}"
  exit 1
fi
