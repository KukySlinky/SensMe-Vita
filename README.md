# SensMe Launcher for PS Vita

Un launcher minimalista de alto rendimiento a 60 FPS escrito en C con VitaSDK y vitaGL/vita2d para PlayStation Vita.

## Características
- Renderizado de Box con capas (Portada + Marco PNG transparente con canal alfa).
- Reflejo recortado a la mitad con degradado hacia abajo sobre superficie flotante.
- Hilo de carga asíncrona mediante SQLite sin tirones en la interfaz.
- Categorías estilo canales: Favorites, Recently Added, Games, PSP/PS1, Ports, Homebrew y Extra.
- Gestión de Favoritos con D-Pad Up y eliminación sosteniendo D-Pad Down durante 3 segundos con indicador visual (Verde a Rojo).

## Compilación
Este repositorio incluye compilación automática en la nube mediante **GitHub Actions**. Cada commit en `main` genera el paquete `.vpk` listo para instalar en la PS Vita.
