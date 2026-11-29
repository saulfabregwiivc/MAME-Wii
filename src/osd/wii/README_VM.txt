MAME Wii - modo de rescate con memoria virtual (paginacion en NAND)
====================================================================

Que hace
  Si un juego elegido desde el menu falla por falta de memoria, MAME lo
  vuelve a lanzar automaticamente UNA vez en "modo memoria virtual":
    - wii_vm.c crea una ventana de memoria virtual (48 MB) respaldada por un
      archivo en la NAND (/tmp/pagefile.sys) y un pool de RAM real (8 MB).
    - Las regiones de ROM "gfx*" y "shared" de >= 1 MB y la copia de 5 bpp de
      sprites de Konami GX (K055673) se colocan en esa ventana.
    - Al terminar esa maquina todo se libera y el archivo de paginacion se borra.
  Los juegos que ya caben en memoria NO usan memoria virtual.

Ajustes (src/osd/wii/wiimem2.c)
  VM_WINDOW_SIZE  tamano de la ventana virtual
  VM_POOL_SIZE    RAM real que respalda la ventana (mas = menos paginacion,
                  pero menos memoria libre para el resto; maximo 15 MB)
  VM_MIN_REGION   tamano minimo de region para ir a memoria virtual
  wii_vm_region_alloc: nombres de region que se paginan (gfx*, shared)

Lineas de mame_wii_log.txt a buscar
  "[vm] virtual memory on ..."            el modo se activo
  "[vm] N KB in virtual memory"           bloques colocados en la ventana
  "[vm] virtual memory off: ... page-ins X, page-outs Y, ... errors Z"
                                          estadisticas al terminar el juego
  "[vm] VM_Init failed (errno N)"         no se pudo activar (ISFS/memoria)

Requisitos y avisos
  - En Dolphin hay que activar "Enable MMU" (la paginacion usa la MMU).
  - Cargar el juego tarda mas: las ROM interlazadas se escriben en la NAND
    mientras se cargan. Las escrituras a la NAND gastan el flash (unos MB por
    carga, solo en este modo).
  - Codigo sin probar en hardware real.

Licencias
  wii_vm.c / wii_vm.h: Copyright 2013 tueidj, usado con permiso del autor
    (segun indica el usuario). Conservar la cabecera de copyright.
  dsihandler.S: Copyright 2012 tueidj, GNU LGPL v2 o posterior.
