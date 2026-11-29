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

Como compilarlo
  La memoria virtual y la eleccion de dispositivo estan ACTIVADAS por defecto
  en src/osd/wii/wii.mak (WII_VM ?= 1 y WII_VM_SELECT ?= 1), asi que basta:
      make

  Para desactivarlas, con variables de make:
      make WII_VM_SELECT=0 ...   memoria virtual solo en la NAND
      make WII_VM=0 ...          sin memoria virtual (WII_VM_SELECT se ignora)
  (o cambiar los valores por defecto en wii.mak). No anadas -DWII_VM ni
  -DWII_VM_SELECT a DEFS a mano. Tras cambiar estas variables haz "make clean"
  (o borra los .o de obj/).

  Con WII_VM activo se compila wii_vm.c, dsihandler.S y las partes de wiimem2.c,
  mame.c, konamiic.c y wiifile.c que usan la memoria virtual; con WII_VM=0 nada
  de ese codigo existe en el ejecutable.

Eleccion del dispositivo (solo con WII_VM_SELECT activo, que es el valor por defecto)
  El archivo vm.cfg en la carpeta mame (usb:/mame/ o sd:/mame/) se crea al
  arrancar MAME Wii con "pagefile = nand" si falta (o esta vacio) y se lee cada
  vez que se activa la memoria virtual, asi que se puede editar sin reiniciar:
      pagefile = nand   (por defecto) /tmp/pagefile.sys en la NAND
      pagefile = sd     sd:/mame/pagefile.sys
      pagefile = usb    usb:/mame/pagefile.sys
  Si el dispositivo elegido no se puede usar, se usa la NAND.
  En SD/USB el archivo se amplia y se confirma a disco (fsync) cuando MAME
  reserva cada bloque de la ventana virtual (VM_Alloc), no mientras se pagina:
  durante el juego los fallos de pagina solo sobrescriben clusters ya
  asignados, sin tocar la FAT ni el directorio. Si el disco se llena, la
  reserva falla y el juego informa de falta de memoria como siempre.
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
  - Con SD/USB: la reserva previa reduce el riesgo, pero no lo elimina: libfat
    guarda escrituras en cache y un apagado brusco puede dejar datos a medias
    (y el archivo pagefile.sys sin borrar). La reserva anade tiempo de carga
    (se escriben ceros por adelantado). Codigo sin probar en hardware real.

Licencias
  wii_vm.c / wii_vm.h: Copyright 2013 tueidj, usado con permiso del autor
    (segun indica el usuario). Conservar la cabecera de copyright.
  dsihandler.S: Copyright 2012 tueidj, GNU LGPL v2 o posterior.
