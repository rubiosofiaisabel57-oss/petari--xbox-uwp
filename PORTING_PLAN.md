Petari Xbox UWP — Plan de adaptación

Plataforma objetivo

- Xbox Series S / Series X
- Xbox UWP
- Arquitectura x64
- Direct3D 11

Fase 1: Aplicación de prueba

- Crear una aplicación UWP válida para Xbox.
- Inicializar dispositivo y contexto D3D11.
- Crear swap chain compatible con Xbox.
- Limpiar pantalla y presentar un fotograma.
- Comprobar ejecución mediante Xbox Device Portal.

Fase 2: Adaptación de Petari

- Analizar el sistema gráfico GX de Wii.
- Diseñar una capa de compatibilidad GX sobre D3D11.
- Adaptar entrada, almacenamiento y sistema de archivos.
- Separar las funciones específicas de Wii del motor.

Fase 3: Optimización

- Resolución inicial: 854x480.
- Objetivo de rendimiento: 60 FPS.
- Incorporar perfiles de resolución.
- Medir rendimiento antes de aumentar la resolución.

Fase 4: Empaquetado

- Compilar para x64 con SDK compatible con Xbox.
- Generar paquete APPX/MSIX según los requisitos de Xbox.
- Instalar y probar mediante Device Portal.

Restricciones

- No asumir compatibilidad de Windows UWP genérico con Xbox sin probar.
- No compilar código D3D11 con el compilador Android de Termux.
- No incluir ROM, ISO ni archivos protegidos del juego en GitHub.