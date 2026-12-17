CXX = g++
SDL_CONFIG = sdl-config
CXXFLAGS += $(shell $(SDL_CONFIG) --cflags)
LDLIBS += $(shell $(SDL_CONFIG) --libs) -lSDL_gfx -lSDL_image -lSDL_mixer -lSDL_ttf

TARGET = SyobonAction.exe
OBJECTS = main.o loadg.o DxLib.o Multiplayer.o

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CXX) -o $@ $(OBJECTS) $(LDLIBS)

main.o: main.cpp main.h Multiplayer.h
	$(CXX) $(CXXFLAGS) -c main.cpp -o main.o

loadg.o: loadg.cpp
	$(CXX) $(CXXFLAGS) -c loadg.cpp -o loadg.o

DxLib.o: DxLib.cpp DxLib.h
	$(CXX) $(CXXFLAGS) -c DxLib.cpp -o DxLib.o

Multiplayer.o: Multiplayer.cpp Multiplayer.h DxLib.h
	$(CXX) $(CXXFLAGS) -c Multiplayer.cpp -o Multiplayer.o

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: all clean
