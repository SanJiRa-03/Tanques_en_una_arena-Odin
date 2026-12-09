#pragma once

// Las macros SERVER y CLIENT NO se escriben en el codigo: las define el proyecto (Odin.vcxproj,
// propiedad NetDefine) segun la configuracion elegida en Visual Studio:
//
//     "Debug Server" / "Release Server"  -> compila con /DSERVER   (OdinServer.exe)
//     "Debug Client" / "Release Client"  -> compila con /DCLIENT   (OdinClient.exe)
//
// Asi el MISMO codigo fuente genera dos ejecutables distintos. El preprocesador (#ifdef) elimina
// el texto del bloque que no corresponde ANTES de compilar: el .exe del servidor ni siquiera
// contiene el codigo del cliente, y viceversa.
//
// Ejemplo de uso:
//     #ifdef SERVER
//         ...solo se compila en OdinServer...
//     #endif
//     #ifdef CLIENT
//         ...solo se compila en OdinClient...
//     #endif

// Red de seguridad: si alguien compila sin ninguna de las dos (o con las dos), mejor un error
// claro aqui que cientos de errores raros mas adelante.
#if defined(SERVER) && defined(CLIENT)
#error "SERVER y CLIENT definidos a la vez: elige una configuracion '... Server' o '... Client'."
#endif

#if !defined(SERVER) && !defined(CLIENT)
#error "Falta SERVER o CLIENT: compila con una de las configuraciones '... Server' / '... Client'."
#endif
