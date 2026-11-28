#include <iostream>
#include <string>
#include <SDL3/SDL.h>
#include "chip8.h"

static const int SCALE = 12;
static const int CYCLES_PER_FRAME = 10;

static int mapKey(SDL_Scancode scancode)
{
	switch (scancode)
	{
	case SDL_SCANCODE_1: return 0x1;
	case SDL_SCANCODE_2: return 0x2;
	case SDL_SCANCODE_3: return 0x3;
	case SDL_SCANCODE_4: return 0xC;
	case SDL_SCANCODE_Q: return 0x4;
	case SDL_SCANCODE_W: return 0x5;
	case SDL_SCANCODE_E: return 0x6;
	case SDL_SCANCODE_R: return 0xD;
	case SDL_SCANCODE_A: return 0x7;
	case SDL_SCANCODE_S: return 0x8;
	case SDL_SCANCODE_D: return 0x9;
	case SDL_SCANCODE_F: return 0xE;
	case SDL_SCANCODE_Z: return 0xA;
	case SDL_SCANCODE_X: return 0x0;
	case SDL_SCANCODE_C: return 0xB;
	case SDL_SCANCODE_V: return 0xF;
	default: return -1;
	}
}

int main(int argc, char* argv[])
{
	if (argc != 2) {
		std::cerr << "Usage: " << argv[0] << " <rom_file>" << std::endl;
		return 1;
	}

	std::string romFile = argv[1];
	Chip8 chip8;
	if (!chip8.loadROM(romFile)) {
		return 1;
	}

	if (!SDL_Init(SDL_INIT_VIDEO)) {
		std::cerr << "SDL_Init failed: " << SDL_GetError() << std::endl;
		return 1;
	}

	SDL_Window* window = SDL_CreateWindow("chipchapa", 64 * SCALE, 32 * SCALE, 0);
	if (!window) {
		std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << std::endl;
		SDL_Quit();
		return 1;
	}

	SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
	if (!renderer) {
		std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << std::endl;
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	SDL_Texture* texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, 64, 32);
	if (!texture) {
		std::cerr << "SDL_CreateTexture failed: " << SDL_GetError() << std::endl;
		SDL_DestroyRenderer(renderer);
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

	bool running = true;
	while (running) {
		Uint64 frameStart = SDL_GetTicks();

		SDL_Event event;
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				running = false;
			}
			else if (event.type == SDL_EVENT_KEY_DOWN || event.type == SDL_EVENT_KEY_UP) {
				if (event.key.scancode == SDL_SCANCODE_ESCAPE) {
					running = false;
				}
				int key = mapKey(event.key.scancode);
				if (key >= 0) {
					chip8.keypad[key] = (event.type == SDL_EVENT_KEY_DOWN) ? 1 : 0;
				}
			}
		}

		for (int i = 0; i < CYCLES_PER_FRAME; ++i) {
			chip8.emulateCycle();
		}
		chip8.updateTimers();

		chip8.renderDisplay(renderer, texture, chip8.display);

		Uint64 elapsed = SDL_GetTicks() - frameStart;
		if (elapsed < 16) {
			SDL_Delay(static_cast<Uint32>(16 - elapsed));
		}
	}

	SDL_DestroyTexture(texture);
	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return 0;
}
