SyobonAction:main.o loadg.o DxLib.o Multiplayer.o
	gcc main.o loadg.o DxLib.o Multiplayer.o -o SyobonAction `sdl-config --libs` -lSDL_gfx -lSDL_image -lSDL_mixer -lSDL_ttf

main.o:main.cpp main.h Multiplayer.h DxLib.h
	gcc -c main.cpp
loadg.o:loadg.cpp main.h DxLib.h
	gcc -c loadg.cpp
DxLib.o:DxLib.cpp DxLib.h joyconfig.h
	gcc -c DxLib.cpp
Multiplayer.o:Multiplayer.cpp Multiplayer.h main.h DxLib.h joyconfig.h
	gcc -c Multiplayer.cpp

.PHONY: clean
clean:
	rm -f main.o loadg.o DxLib.o Multiplayer.o SyobonAction SyobonAction.exe
