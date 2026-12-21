CXX := g++
ifeq ($(OS),Windows_NT)
GL_LIBS := -lopengl32
else
GL_LIBS := -lGL
endif
CXXFLAGS := -O2 -Wall -I. $(shell sdl-config --cflags)
SDL_LIBS := $(shell sdl-config --libs)

TARGET := SyobonAction
OBJECTS := main.o loadg.o DxLib.o Multiplayer.o LevelEditor.o Render3D.o

$(TARGET): $(OBJECTS)
	$(CXX) $(OBJECTS) -o $(TARGET) $(SDL_LIBS) -lSDL_gfx -lSDL_image -lSDL_mixer -lSDL_ttf -lm $(GL_LIBS)

main.o: main.cpp main.h Multiplayer.h DxLib.h LevelEditor.h
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

loadg.o: loadg.cpp main.h DxLib.h
	$(CXX) $(CXXFLAGS) -c loadg.cpp -o loadg.o

DxLib.o: DxLib.cpp DxLib.h Render3D.h joyconfig.h
	$(CXX) $(CXXFLAGS) -c DxLib.cpp -o DxLib.o

Render3D.o: Render3D.cpp Render3D.h DxLib.h
	$(CXX) $(CXXFLAGS) -c Render3D.cpp -o Render3D.o

Multiplayer.o: Multiplayer.cpp Multiplayer.h DxLib.h joyconfig.h
	$(CXX) $(CXXFLAGS) -c Multiplayer.cpp -o Multiplayer.o

LevelEditor.o: LevelEditor.cpp LevelEditor.h main.h DxLib.h Multiplayer.h
	$(CXX) $(CXXFLAGS) -c LevelEditor.cpp -o LevelEditor.o

.PHONY: clean
clean:
	rm -f $(OBJECTS) $(TARGET) $(TARGET).exe
