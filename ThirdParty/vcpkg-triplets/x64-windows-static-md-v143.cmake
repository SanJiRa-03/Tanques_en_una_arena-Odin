# Triplet propio para compilar las librerias de terceros (SFML...) con el MISMO toolset que el
# proyecto (v143 = Visual Studio 2022). Si vcpkg usara el compilador mas nuevo instalado
# (p.ej. VS 2026), las .lib no se podrian enlazar desde un proyecto v143.
#
# Uso:  vcpkg install "sfml[core,graphics,window]:x64-windows-static-md-v143" --overlay-triplets=<esta carpeta>

set(VCPKG_TARGET_ARCHITECTURE x64)
set(VCPKG_CRT_LINKAGE dynamic)      # Runtime de C++ dinamico (/MD, /MDd): igual que el proyecto.
set(VCPKG_LIBRARY_LINKAGE static)   # Librerias estaticas (.lib que se meten dentro del .exe).

set(VCPKG_PLATFORM_TOOLSET v143)
# vcpkg compara esta ruta con la que detecta de VS: debe ir con barras invertidas.
set(VCPKG_VISUAL_STUDIO_PATH "C:\\Program Files\\Microsoft Visual Studio\\2022\\Community")
