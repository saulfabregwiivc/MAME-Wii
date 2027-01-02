rmdir /s /q obj
del /q *.elf

make SUBTARGET=tiny_mystwarr -j5
rmdir /s /q obj
make SUBTARGET=tiny_deco32 -j5
rmdir /s /q obj
make SUBTARGET=tiny_taito_f3 -j5
rmdir /s /q obj
make SUBTARGET=tiny_namcos2 -j5
rmdir /s /q obj
make SUBTARGET=tiny_segas32 -j5
rmdir /s /q obj
make SUBTARGET=tiny_ssv -j5
rmdir /s /q obj
make SUBTARGET=tiny_gaelco -j5
rmdir /s /q obj
make SUBTARGET=tiny_neogeo -j5
rmdir /s /q obj
make -j5
rmdir /s /q obj

pause
exit
