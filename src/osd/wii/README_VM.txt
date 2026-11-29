MAME Wii - modo de rescate con memoria virtual (paginacion)
============================================================

Que hace
  Si un juego elegido desde el menu falla por falta de memoria, MAME lo
  vuelve a lanzar automaticamente UNA vez en "modo memoria virtual":
    - wii_vm.c crea una ventana de memoria virtual (48 MB) respaldada por un
      archivo de paginacion y un pool de RAM real (8 MB).
    - Las regiones de ROM "gfx*" y "shared" de >= 1 MB y la copia de 5 bpp de
      sprites de Konami GX (K055673) se colocan en esa ventana.
    - Al terminar esa maquina todo se libera y el archivo se borra.
  Los juegos que ya caben en memoria NO usan memoria virtual.

Como compilarlo (por defecto NO se compila nada de esto)
  Todo el codigo de memoria virtual (wii_vm.c, dsihandler.S y las partes de
  wiimem2.c, mame.c, konamiic.c y wiifile.c) solo existe si se define WII_VM.

  Paginacion en la NAND (comportamiento por defecto de la VM):
      make WII_VM=1 SUBTARGET=tiny_mystwarr
    o bien anadir a src/../makefile (raiz), ANTES de las lineas "include":
      DEFS += -DWII_VM

  Con eleccion de dispositivo (NAND, SD o USB):
      make WII_VM=1 WII_VM_SELECT=1 SUBTARGET=tiny_mystwarr
    o bien anadir al makefile de la raiz:
      DEFS += -DWII_VM
      DEFS += -DWII_VM_SELECT
  WII_VM_SELECT sin WII_VM no hace nada.
  Despues de cambiar estos flags haz "make clean" (o borra los .o de obj/).

Eleccion del dispositivo (solo con WII_VM_SELECT)
  El archivo vm.cfg en la carpeta mame se lee cada vez que se activa la memoria
  virtual (se crea con "pagefile = nand" si falta):
      pagefile = nand   (por defecto) /tmp/pagefile.sys en la NAND
      pagefile = sd     sd:/mame/pagefile.sys
      pagefile = usb    usb:/mame/pagefile.sys
  Si el dispositivo elegido no se puede usar, se usa la NAND.
  Con SD/USB, wiifile.c lee/escribe a traves de un buffer intermedio cuando el
  destino esta en la ventana virtual, para no reentrar en libfat desde el
  manejador de fallos de pagina.

Ajustes (src/osd/wii/wiimem2.c)
  VM_WINDOW_SIZE  tamano de la ventana virtual
  VM_POOL_SIZE    RAM real que respalda la ventana (maximo 15 MB)
  VM_MIN_REGION   tamano minimo de region para ir a memoria virtual
  wii_vm_region_alloc: nombres de region que se paginan (gfx*, shared)
  MEM1_BIG_WANT   tamano del heap grande de MEM1 (16640 KB)

Lineas de mame_wii_log.txt a buscar
  "[vm] virtual memory on ... pagefile on NAND/SD/USB"
  "[vm] N KB in virtual memory"
  "[vm] virtual memory off: ... page-ins X, page-outs Y, ... errors Z"
  "[vm] VM_Init failed (errno N)"

Requisitos y avisos
  - En Dolphin hay que activar "Enable MMU".
  - Cargar el juego tarda mas. Las escrituras a la NAND gastan el flash; las
    paginas nuevas ya no se escriben dos veces (antes se rellenaba con ceros).
  - Con SD/USB: si la consola se apaga con el archivo abierto, FAT puede
    quedar inconsistente. Codigo sin probar en hardware real.

Licencias
  wii_vm.c / wii_vm.h: Copyright 2013 tueidj, usado con permiso del autor
    (segun indica el usuario). Conservar la cabecera de copyright.
  dsihandler.S: Copyright 2012 tueidj, GNU LGPL v2 o posterior.
