# Mapa de adaptación: Wii → Xbox UWP

| Área Wii/Petari | Qué no debe hacerse | Adaptación necesaria |
|---|---|---|
| GX / `GX*` | Reemplazar nombres GX por D3D11 con macros | Backend GX semántico: TEV/materiales, matrices, luces, texturas, vertex formats, display lists y sincronización |
| OS / `OS*` | Compilar el SDK de Wii en UWP | Servicios de hilo, mutex, eventos, reloj, memoria y logging sobre Win32/UWP permitido |
| DVD / `DVD*`, filesystem | Acceder a rutas de disco Wii | Abstracción de archivos/archivos de recursos usando `StorageFolder`/`StorageFile` o APIs permitidas |
| WPAD / PAD | Usar drivers Wii | `Windows.Gaming.Input` y mapeo a controles de juego |
| VI / retrace | Suponer sincronización de vídeo Wii | Presentación DXGI, frame pacing y temporización de juego separados |
| ARAM / MEM / heaps | Reutilizar direcciones físicas Wii | Allocators virtuales; conservar sólo invariantes de formato que sean necesarias |
| AX / audio | Usar mezclador DSP Wii | Mixer/software audio compatible con UWP y conversión de formatos |
| MetroTRK / NDEV | Incluir herramientas de depuración Wii | Excluir de build de producto; sustituir por logging/diagnóstico UWP |
| MSL / Runtime PowerPC | Forzar ABI de PowerPC en x64 | Sustituir runtime/ABI; revisar tamaños, alineación, excepciones, RTTI y assembly |

## Regla de integración

No añadir `src/RVL_SDK`, `src/MetroTRK`, `src/MSL_C` ni `src/Runtime` completos al target UWP. Primero crear interfaces de plataforma y luego portar cada servicio requerido por el código del juego. Los nombres de funciones no garantizan semántica equivalente.
