MAME Wii - modo de rescate con memoria virtual (paginacion)
============================================================

Que hace
  Si un juego elegido desde el menu falla por falta de memoria, MAME lo
  vuelve a lanzar automaticamente UNA vez en "modo memoria virtual":
    - wii_vm.c crea una ventana de memoria virtual respaldada por un archivo
      de paginacion y un pool de RAM real (8 MB). Tamano de la ventana:
        NAND: 48 MB (maximo, fijo)
        SD/USB: 192 MB (solo con WII_VM_SELECT)
      Si el pagefile elegido en vm.cfg no se puede usar y se cae a la NAND, la
      ventana baja a 48 MB.
    - Se colocan en esa ventana: las regiones de ROM "gfx*" y "shared" de
      >= 1 MB, la copia de 5 bpp de sprites de Konami GX (K055673) y los
      bitmaps de >= 4 MB (por ejemplo los de los tilemaps; se crean a cero y no
      se borran, asi que las paginas que nunca se tocan no cuestan nada).
    - Los datos de graficos decodificados (gfxdata) de >= 4 MB usan RAM real si
      hay sitio; si no, van a la ventana virtual (se decodifican bajo demanda,
      asi que solo se tocan los elementos que se dibujan).
      Los graficos decodificados de >= 4 MB (gfxdata, drawgfx.c) usan la RAM
      normal si hay sitio y la ventana virtual solo si no cabe.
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
  VM_WINDOW_SIZE  tamano de la ventana virtual con SD/USB (192 MB); con la NAND
                  el limite es VM_NAND_MAX_WINDOW (48 MB, en wii_vm.h)
  VM_POOL_SIZE    RAM real que respalda la ventana (maximo 15 MB)
  VM_MIN_REGION   tamano minimo de region para ir a memoria virtual
  wii_vm_region_alloc: nombres de region que se paginan (gfx*, shared)
  MEM1_BIG_WANT   tamano del heap grande de MEM1 (16640 KB)

Menu "Virtual Memory (pagefile)" (solo con WII_VM_SELECT activo)
  Se abre desde:
    - la pantalla de seleccion de juego, debajo de "Configure General Inputs"
    - el menu Tab dentro de un juego, justo encima de "Select New game"
  Lista NAND, SD y USB con una nota a la derecha:
      selected              es el que esta guardado en vm.cfg
      in use                lo usa ahora el juego que corre con memoria virtual
      not mounted           el dispositivo no esta montado
      no mame folder        esta montado pero no tiene la carpeta mame
  Al seleccionar uno (boton de seleccion) se escribe en vm.cfg (solo cambia la
  linea "pagefile =", se conservan los comentarios) y sale un mensaje:
      "Pagefile device set to X. Saved in vm.cfg..."        guardado
      "X is not mounted or not available. The configuration was not changed."
      "X is mounted but has no 'mame' folder. ... not changed."
      "The pagefile device is already X. vm.cfg was not changed."
      "Could not read or create vm.cfg. ... not changed."
      "Could not write vm.cfg (write-protected card or disk full?) ..."
  El cambio se usa la proxima vez que arranque la memoria virtual (no afecta al
  juego que ya esta corriendo).

Aviso en pantalla
  Al reintentar un juego con memoria virtual, MAME muestra durante 8 segundos
  "Not enough memory: using virtual memory on NAND/SD/USB (slower)". El medio
  es el que realmente se usa (tras leer vm.cfg y aplicar el respaldo a NAND si
  el dispositivo elegido falla). Si la memoria virtual no pudo iniciarse:
  "Not enough memory: virtual memory could not be started".

Lineas de mame_wii_log.txt a buscar
  "[vm] virtual memory on ... pagefile on NAND/SD/USB"
  "[vm] N KB in virtual memory"
  "[vm] virtual memory off: ... page-ins X, page-outs Y, ... errors Z"
  "[vm] VM_Init failed (errno N)"

Modo de verificacion (depuracion, desactivado por defecto)
  make WII_VM_VERIFY=1 ...  (-DWII_VM_VERIFY)
  Guarda un checksum de cada pagina que se escribe en el pagefile y lo comprueba
  al leerla de nuevo. Al terminar el juego el log dice:
      [vm] verify: N pages came back different from what was written (first virtual page: P)
  Ademas, con este modo MAME escribe en el log un checksum (crc32) de cada region
  de memoria del juego, justo despues de cargarlo y al terminar:
      [regions] loaded tattass: gfx1 2097152 bytes crc32 XXXXXXXX
      [regions] end tattass: gfx1 2097152 bytes crc32 XXXXXXXX
  Los datos de un mismo juego son siempre iguales: si el crc32 "loaded" de una
  region cambia entre dos cargas del mismo juego, los datos se perdieron o se
  estropearon al cargar; si "loaded" y "end" difieren, cambiaron durante la partida.
  (Hace que la carga sea mas lenta: recorre toda la memoria.)
  N > 0 significa que la propia paginacion estropea datos. N = 0 descarta el
  pagefile como causa de un fallo grafico/de datos. Con WII_VM=0 no existe.

Juegos que necesitan mucha memoria virtual (por ejemplo luckywld, ~120 MB de
bitmaps de tilemaps): solo caben con el pagefile en SD/USB (ventana de 192 MB).
Con la NAND (48 MB) fallan con un error de falta de memoria. En SD/USB el
espacio se reserva al crear cada bloque (se escriben ceros y se hace fsync), asi
que la carga tarda y necesita tanto espacio libre como la memoria virtual usada.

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
