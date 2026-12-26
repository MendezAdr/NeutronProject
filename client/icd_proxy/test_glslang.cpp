// T0.3 — Verifica que los headers de glslang estén disponibles y compilan.
// glslang provee la biblioteca C++ para traducir ESSL/GLSL a SPIR-V.
// Cabecera pública principal: <glslang/Public/ShaderLang.h>
//
// Compilación esperada (ruta de incluye depende de la instalación de glslang):
//   g++ client/icd_proxy/test_glslang.cpp -o test_glslang -I/usr/include/glslang -lglslang
#include <glslang/Public/ShaderLang.h>
#include <cstdio>
#include <cstdlib>

int main() {
    // InitializeProcess prepara el estado interno de glslang (temporizadores,
    // recursos de shader, etc.). Debe llamarse antes de usar la API.
    glslang::InitializeProcess();

    std::printf("OK: <glslang/Public/ShaderLang.h> compilado\n");
    std::printf("OK: glslang::InitializeProcess() llamada correctamente\n");

    glslang::FinalizeProcess();
    return 0;
}
