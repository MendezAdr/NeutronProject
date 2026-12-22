#!/usr/bin/env bash
# =============================================================================
# setup.sh — Script de configuración automática para AGTL (Android Graphics Translation Layer)
# 
# Ejecutar este script tras clonar el repositorio en una nueva computadora.
# Instala dependencias del sistema, configura OpenCode skills y prepara el entorno
# de desarrollo para el proyecto.
#
# Uso:   bash .opencode/setup.sh
#        o:  ./setup.sh   (con permisos de ejecución)
# =============================================================================

set -euo pipefail

# Colores para output
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

log_info()  { echo -e "${BLUE}[INFO]${NC}  $*"; }
log_ok()    { echo -e "${GREEN}[OK]${NC}   $*"; }
log_warn()  { echo -e "${YELLOW}[WARN]${NC} $*"; }
log_error() { echo -e "${RED}[ERROR]${NC} $*"; }

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)/.."

# Herramientas OBLIGATORIAS para Fase 0 y Fase 1 (core C++ + Vulkan)
REQUIRED_TOOLS=(git gcc meson cmake vulkan-devel glslang spirv-tools)

# Herramientas OPCIONALES (útiles pero no bloquean el inicio)
OPTIONAL_TOOLS=(dotnet clang ninja renderdoc apitrace valgrind ccache android-ndk)

echo "============================================================"
echo "  AGTL — Setup de entorno de desarrollo"
echo "============================================================"
echo ""

# -----------------------------------------------------------------------------
# 1. Detectar sistema operativo
# -----------------------------------------------------------------------------
detect_os() {
    if [[ "$OSTYPE" == "linux-gnu"* ]]; then
        if [ -f /etc/os-release ]; then
            . /etc/os-release
            OS=$ID
            OS_VERSION=$VERSION_ID
        fi
    elif [[ "$OSTYPE" == "darwin"* ]]; then
        OS="macos"
    else
        OS="unknown"
    fi
    log_info "Sistema detectado: $OS $OS_VERSION"
}

# -----------------------------------------------------------------------------
# 2. Verificar herramientas ya instaladas
# -----------------------------------------------------------------------------
check_tool() {
    local tool="$1"
    if command -v "$tool" &>/dev/null; then
        log_ok "$tool ya está instalado"
        return 0
    else
        log_warn "$tool no está instalado"
        return 1
    fi
}

# -----------------------------------------------------------------------------
# 3. Instalar dependencias según SO
# -----------------------------------------------------------------------------
install_linux_deps() {
    log_info "Instalando dependencias para Linux..."

    # Detectar gestor de paquetes
    if command -v apt-get &>/dev/null; then
        PKG_MGR="apt"
        log_info "Usando apt-get"
    elif command -v dnf &>/dev/null; then
        PKG_MGR="dnf"
        log_info "Usando dnf"
    elif command -v pacman &>/dev/null; then
        PKG_MGR="pacman"
        log_info "Usando pacman"
    else
        log_error "No se encontró gestor de paquetes compatible (apt, dnf, pacman)"
        return 1
    fi

    case "$PKG_MGR" in
        apt)
            sudo apt-get update
            sudo apt-get install -y \
                git \
                gcc \
                meson \
                cmake \
                vulkan-sdk \
                libvulkan-dev \
                glslang-tools \
                spirv-tools \
                ninja-build \
                || log_warn "Algunos paquetes obligatorios no se pudieron instalar vía apt"

            # Opcionales
            sudo apt-get install -y \
                clang \
                renderdoc \
                apitrace \
                valgrind \
                ccache \
                || log_warn "Algunos paquetes opcionales no se pudieron instalar vía apt"

            # dotnet opcional
            if command -v dotnet &>/dev/null; then
                log_ok "dotnet ya está instalado"
            else
                log_warn "dotnet no está instalado. Solo se necesita si vas a construir herramientas en C#."
                log_info "Puedes instalarlo después con: sudo apt-get install dotnet-sdk-10.0"
            fi
            ;;
        dnf)
            sudo dnf install -y \
                git \
                gcc \
                meson \
                cmake \
                vulkan-devel \
                glslang \
                spirv-tools \
                ninja-build \
                || log_warn "Algunos paquetes obligatorios no se pudieron instalar vía dnf"

            # Opcionales
            sudo dnf install -y \
                clang \
                renderdoc \
                apitrace \
                valgrind \
                ccache \
                || log_warn "Algunos paquetes opcionales no se pudieron instalar vía dnf"

            # dotnet opcional
            if command -v dotnet &>/dev/null; then
                log_ok "dotnet ya está instalado"
            else
                log_warn "dotnet no está instalado. Solo se necesita si vas a construir herramientas en C#."
                log_info "Puedes instalarlo después con: sudo dnf install dotnet-sdk-10.0"
            fi
            ;;
        pacman)
            log_info "Detectado Arch Linux / CachyOS. Instalando dependencias con pacman..."
            sudo pacman -Sy --needed --noconfirm \
                git \
                gcc \
                meson \
                cmake \
                vulkan-devel \
                glslang \
                spirv-tools \
                ninja \
                || log_warn "Algunos paquetes obligatorios no se pudieron instalar vía pacman"

            # Opcionales (no fallan si faltan)
            sudo pacman -Sy --needed --noconfirm \
                clang \
                renderdoc \
                apitrace \
                valgrind \
                ccache \
                || log_warn "Algunos paquetes opcionales no se pudieron instalar"

            # dotnet es opcional (solo para herramientas C#)
            if command -v dotnet &>/dev/null; then
                log_ok "dotnet ya está instalado"
            else
                log_warn "dotnet no está instalado. Solo se necesita si vas a construir herramientas en C#."
                log_info "Puedes instalarlo después con: sudo pacman -S dotnet-sdk"
            fi
            ;;
    esac

    log_ok "Dependencias de sistema instaladas"
}

install_macos_deps() {
    log_info "Instalando dependencias para macOS..."

    if ! command -v brew &>/dev/null; then
        log_error "Homebrew no está instalado. Instálalo primero: https://brew.sh/"
        return 1
    fi

    brew install \
        git \
        gcc \
        meson \
        cmake \
        vulkan-sdk \
        glslang \
        spirv-tools \
        ninja \
        || log_warn "Algunos paquetes obligatorios no se pudieron instalar vía brew"

    # Opcionales
    brew install \
        clang \
        renderdoc \
        apitrace \
        valgrind \
        ccache \
        || log_warn "Algunos paquetes opcionales no se pudieron instalar vía brew"

    # dotnet opcional
    if command -v dotnet &>/dev/null; then
        log_ok "dotnet ya está instalado"
    else
        log_warn "dotnet no está instalado. Solo se necesita si vas a construir herramientas en C#."
    fi

    log_ok "Dependencias de sistema instaladas"
}

# -----------------------------------------------------------------------------
# 4. Instalar Android NDK (si no está presente)
# -----------------------------------------------------------------------------
install_android_ndk() {
    local ndk_version="r26b"

    if [ -d "$HOME/Android/Sdk/ndk" ] || [ -d "$HOME/Library/Android/sdk/ndk" ]; then
        log_ok "Android NDK ya parece estar instalado"
        return 0
    fi

    log_warn "Android NDK no encontrado (OPCIONAL)."
    log_info "Solo se necesita a partir de la Fase 2 (integración con FEXCore/Box64)."
    log_info "Para las primeras etapas (Fase 0 y 1) NO es necesario."
    echo ""
    log_info "Cuando lo necesites, instálalo mediante:"
    echo "  1. Android Studio: SDK Manager -> SDK Tools -> NDK (Side by side)"
    echo "  2. Línea de comandos: sdkmanager --install 'ndk;$ndk_version'"
    echo ""
    log_info "Recomendación: si tienes poco espacio en disco, instálalo en tu PC principal, no en la laptop."
}

# -----------------------------------------------------------------------------
# 5. Verificar OpenCode y skills
# -----------------------------------------------------------------------------
check_opencode() {
    if command -v opencode &>/dev/null; then
        log_ok "OpenCode CLI está instalado"
    else
        log_warn "OpenCode CLI no encontrado en PATH"
        log_info "Instálalo desde: https://opencode.ai/ o sigue la documentación oficial"
    fi

    # Verificar que los skills del proyecto existan
    local skills_dir="$PROJECT_DIR/.opencode/skills"
    if [ -d "$skills_dir/agentic-orchestrator" ] && [ -d "$skills_dir/graphify" ]; then
        log_ok "Skills del proyecto encontrados en .opencode/skills/"
    else
        log_error "Faltan skills del proyecto en .opencode/skills/"
        return 1
    fi

    log_ok "Configuración de OpenCode lista"
}

# -----------------------------------------------------------------------------
# 6. Crear directorios de trabajo del proyecto
# -----------------------------------------------------------------------------
create_project_dirs() {
    log_info "Creando directorios de trabajo..."

    mkdir -p "$PROJECT_DIR/references/specialist-outputs"/{backend,frontend,testing,security,lowlevel,gamedev,ai,crossplatform}
    mkdir -p "$PROJECT_DIR/graphify-out"
    mkdir -p "$PROJECT_DIR/tests"/{unit,integration,cts}
    mkdir -p "$PROJECT_DIR/src"/{AGTL.Core,AGTL.Hooks,AGTL.Host.Vulkan,AGTL.Host.OpenGL,AGTL.CpuBridge,AGTL.Tools}
    mkdir -p "$PROJECT_DIR/native"/{agtl_hooks,agtl_memory,agtl_shader}

    log_ok "Directorios de trabajo creados"
}

# -----------------------------------------------------------------------------
# 7. Verificación final
# -----------------------------------------------------------------------------
final_check() {
    echo ""
    echo "============================================================"
    echo "  Verificación final de dependencias"
    echo "============================================================"

    echo ""
    echo "--- HERRAMIENTAS OBLIGATORIAS (Fase 0 y 1) ---"
    local missing=0
    for tool in "${REQUIRED_TOOLS[@]}"; do
        if ! check_tool "$tool"; then
            missing=$((missing + 1))
        fi
    done

    echo ""
    echo "--- HERRAMIENTAS OPCIONALES ---"
    for tool in "${OPTIONAL_TOOLS[@]}"; do
        check_tool "$tool" >/dev/null 2>&1 || log_warn "$tool no está instalado (opcional)"
    done

    echo ""
    if [ "$missing" -eq 0 ]; then
        log_ok "Todas las herramientas OBLIGATORIAS están instaladas. ¡Listo para empezar!"
    else
        log_warn "$missing herramienta(s) OBLIGATORIA(s) faltante(s). Instálalas antes de continuar."
    fi

    echo ""
    echo "============================================================"
    echo "  Resumen de prioridad"
    echo "============================================================"
    echo ""
    echo "✅ OBLIGATORIAS para empezar (core C++ + Vulkan):"
    for tool in "${REQUIRED_TOOLS[@]}"; do
        echo "   - $tool"
    done
    echo ""
    echo "🔶 OPCIONALES (puedes instalarlas después):"
    for tool in "${OPTIONAL_TOOLS[@]}"; do
        echo "   - $tool"
    done
    echo ""
    echo "💡 Recomendación para tu laptop con poco espacio:"
    echo "   - No instales Android Studio todavía (solo se necesita en Fase 2+)"
    echo "   - No instales dotnet si no vas a tocar herramientas de C#"
    echo "   - Desarrolla el core en tu PC principal con más espacio"
    echo ""
    echo "============================================================"
    echo ""
    log_info "Pasos siguientes:"
    echo "  1. Abre este directorio en OpenCode"
    echo "  2. Los skills (agentic-orchestrator, graphify) se cargan automáticamente"
    echo "  3. Lee PLAN.md, TEORIA.md y AGENTS.md antes de escribir código"
    echo "  4. Inicia la Fase 0 (Setup) del plan de implementación"
    echo ""
    echo "============================================================"
}

# -----------------------------------------------------------------------------
# Ejecución principal
# -----------------------------------------------------------------------------
main() {
    detect_os

    case "$OS" in
        ubuntu|debian|linuxmint|pop|fedora|rhel|centos|arch|manjaro)
            install_linux_deps
            ;;
        macos)
            install_macos_deps
            ;;
        *)
            log_warn "Sistema operativo no reconocido para instalación automática"
            log_info "Instala manualmente: git, dotnet-sdk-10, meson, cmake, vulkan-sdk, android-ndk, glslang, spirv-tools, renderdoc, apitrace"
            ;;
    esac

    install_android_ndk
    check_opencode
    create_project_dirs
    final_check
}

main "$@"