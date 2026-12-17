SRC = main.cpp Poisson.cpp SDL.cpp Rocher.cpp Sons.cpp Panneau.cpp Algue.cpp Requin.cpp

# Compile sous Windows (terminal MSYS2 UCRT64) : produit poisson.exe
# -D_USE_MATH_DEFINES : rend M_PI disponible
# -mconsole : garde la console ouverte pour voir les messages (std::cout)
poisson.exe: $(SRC) Poisson.hpp Panneau.hpp Sons.hpp Rocher.hpp SDL.hpp Algue.hpp Requin.hpp Reglages.hpp
	g++ -std=c++17 -D_USE_MATH_DEFINES $(SRC) -o poisson.exe `pkg-config --cflags --libs sdl2 SDL2_image SDL2_mixer SDL2_ttf` -mconsole

# make run : compile (si besoin) puis lance le programme
run: poisson.exe
	./poisson.exe

clean:
	rm -f poisson.exe

.PHONY: run clean
