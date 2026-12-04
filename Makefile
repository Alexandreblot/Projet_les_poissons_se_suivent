SRC = main.cpp Poisson.cpp SDL.cpp Rocher.cpp Sons.cpp Panneau.cpp

poisson.exe: $(SRC)
	g++ -std=c++17 -D_USE_MATH_DEFINES $(SRC) -o poisson.exe `pkg-config --cflags --libs sdl2 SDL2_image SDL2_mixer SDL2_ttf` -mconsole

clean:
	rm -f poisson.exe
