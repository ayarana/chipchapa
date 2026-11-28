#include "chip8.h"
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <ctime>

Chip8::Chip8()
{
	// initialize registers and memory
	for (int i = 0; i < 4096; ++i) {
		memory[i] = 0;
	}

	for (int i = 0; i < 16; ++i) {
		V[i] = 0;
		stack[i] = 0;
		keypad[i] = 0;
	}

	for (int i = 0; i < 64 * 32; ++i) {
		display[i] = 0;
	}

	srand(static_cast<unsigned>(time(nullptr)));

	I = 0;
	sp = 0;
	waitKey = -1;
	pc = 0x200;

	opcode = 0;

	delay_timer = 0;
	sound_timer = 0;

	// load fontset into memory
	uint8_t fontset[80] = {
		0xF0, 0x90, 0x90, 0x90, 0xF0, //0
		0x20, 0x60, 0x20, 0x20, 0x70, //1
		0xF0, 0x10, 0xF0, 0x80, 0xF0, //2
		0xF0, 0x10, 0xF0, 0x10, 0xF0, //3
		0x90, 0x90, 0xF0, 0x10, 0x10, //4
		0xF0, 0x80, 0xF0, 0x10, 0xF0, //5
		0xF0, 0x80, 0xF0, 0x90, 0xF0, //6
		0xF0, 0x10, 0x20, 0x40, 0x40, //7
		0xF0, 0x90, 0xF0, 0x90, 0xF0, //8
		0xF0, 0x90, 0xF0, 0x10, 0xF0, //9
		0xF0, 0x90, 0xF0, 0x90, 0x90, //A
		0xE0, 0x90, 0xE0, 0x90, 0xE0, //B
		0xF0, 0x80, 0x80, 0x80, 0xF0, //C
		0xE0, 0x90, 0x90, 0x90, 0xE0, //D
		0xF0, 0x80, 0xF0, 0x80, 0xF0, //E
		0xF0, 0x80, 0xF0, 0x80, 0x80  //F
	};

	for (int i = 0; i < 80; ++i) {
		memory[i] = fontset[i];
	}
}

Chip8::~Chip8()
{
}

bool Chip8::loadROM(const std::string& filename)
{
	printf("Loading ROM: %s\n", filename.c_str());
	FILE* rom = fopen(filename.c_str(), "rb");

	if (!rom) {
		std::cerr << "Error: could not open the ROM file: " << filename << std::endl;
		return false;
	}

	fseek(rom, 0, SEEK_END); // move to the end of the file
	long size = ftell(rom);  // get the size
	rewind(rom);             // rewind to the beginning

	if (size < 0) {
		std::cerr << "Error: could not determine the ROM size." << std::endl;
		fclose(rom);
		return false;
	}

	if (size > 4096 - 512) { // 4096 is the total memory size, 512 is the reserved space for the interpreter
		std::cerr << "ROM size exceeds memory limit." << std::endl;
		fclose(rom);
		return false;
	}

	// load ROM into memory, starting address = 0x200 in Chip-8
	// there's no need to allocate memory dynamically since we have a fixed-size array
	size_t read = fread(&memory[0x200], 1, static_cast<size_t>(size), rom);
	fclose(rom);

	if (read != static_cast<size_t>(size)) {
		std::cerr << "Error reading the ROM file." << std::endl;
		return false;
	}

	printf("ROM loaded successfully, size: %ld bytes.\n", size);
	return true;
}


void Chip8::emulateCycle()
{
	if (pc > 4094) {
		std::cerr << "Error: program counter out of bounds." << std::endl;
		exit(2);
	}

	opcode = memory[pc] << 8 | memory[pc + 1]; // fetch opcode

	// opcode masks
	uint8_t x = opcode >> 8 & 0x0F;  // lower 4 bits of the higher byte
	uint8_t y = opcode >> 4 & 0x0F;  // higher 4 bits of the lower byte
	uint8_t kk = opcode & 0xFF;      // lower byte
	uint16_t nnn = opcode & 0x0FFF;  // lower 12 bits
	uint8_t n = opcode & 0x0F;       // lower 4 bits

	switch (opcode & 0xF000)
	{ // first 4 bits of the upper byte of the opcode
	case 0x0000:
		switch (opcode)
		{
		case 0x00E0: // Clear the display; CLS
			for (int i = 0; i < 64 * 32; ++i) {
				display[i] = 0;
			}
			pc += 2;
			break;
		case 0x00EE: // Return from subroutine; RET
			if (sp == 0) {
				std::cerr << "Error: stack underflow." << std::endl;
				return; // stack underflow
			}
			--sp;
			pc = stack[sp];
			break;
		default:
			// Unknown opcode
			printf("Unknown opcode: %04X\n", opcode);
			exit(3);
		}
		break;
	case 0x1000: // JP addr
		pc = nnn;
		break;
	case 0x2000: // CALL addr
		if (sp >= 16) {
			std::cerr << "Error: stack overflow." << std::endl;
			return;
		}
		stack[sp] = pc + 2;
		++sp;
		pc = nnn;
		break;
	case 0x3000: // 3xkk; SE Vx, byte;
		if (V[x] == kk) {
			pc += 4;
		}
		else {
			pc += 2;
		}
		break;
	case 0x4000: // SNE Vx, byte
		if (V[x] != kk) {
			pc += 4;
		}
		else {
			pc += 2;
		}
		break;
	case 0x5000: // SE Vx, Vy
		if (n != 0) {
			printf("Unknown opcode: %04X\n", opcode);
			exit(3);
		}
		if (V[x] == V[y]) {
			pc += 4;
		}
		else {
			pc += 2;
		}
		break;
	case 0x6000: // LD Vx, byte
		V[x] = kk;
		pc += 2;
		break;
	case 0x7000: // ADD Vx, byte
		V[x] += kk;
		pc += 2;
		break;
	case 0x8000:
		switch (n)
		{
		case 0x0000: // 8XY0; LD Vx, Vy
			V[x] = V[y];
			pc += 2;
			break;
		case 0x0001: // 8XY1; OR Vx, Vy
			V[x] |= V[y];
			pc += 2;
			break;
		case 0x0002: // 8XY2; AND Vx, Vy
			V[x] &= V[y];
			pc += 2;
			break;
		case 0x0003: // 8XY3; XOR Vx, Vy
			V[x] ^= V[y];
			pc += 2;
			break;
		case 0x0004: { // 8XY4; ADD Vx, Vy
			uint16_t sum = V[x] + V[y];
			uint8_t flag = (sum > 255) ? 1 : 0; // set carry flag if overflow occurs
			V[x] = sum & 0xFF; // store only the lower 8 bits
			V[0xF] = flag;
			pc += 2;
			break;
		}
		case 0x0005: { // 8XY5; SUB Vx, Vy
			uint8_t flag = (V[x] >= V[y]) ? 1 : 0; // set carry flag if Vx > Vy
			V[x] -= V[y];
			V[0xF] = flag;
			pc += 2;
			break;
		}
		case 0x0006: { // 8XY6; SHR Vx {, Vy}
			uint8_t flag = V[y] & 0x01;
			V[x] = V[y] >> 1; // shift right
			V[0xF] = flag;
			pc += 2;
			break;
		}
		case 0x0007: { // 8XY7; SUBN Vx, Vy
			uint8_t flag = (V[y] >= V[x]) ? 1 : 0; // set carry flag if Vy > Vx
			V[x] = V[y] - V[x];
			V[0xF] = flag;
			pc += 2;
			break;
		}
		case 0x000E: { // 8XYE; SHL Vx {, Vy}
			uint8_t flag = (V[y] & 0x80) ? 1 : 0;  // set carry flag if the highest bit is set (1)
			V[x] = V[y] << 1; // shift left
			V[0xF] = flag;
			pc += 2;
			break;
		}
		default:
			// Unknown opcode
			printf("Unknown opcode: %04X\n", opcode);
			exit(3);
		}
		break;
	case 0x9000: // 9XY0; SNE Vx, Vy
		if (n != 0) {
			printf("Unknown opcode: %04X\n", opcode);
			exit(3);
		}
		if (V[x] != V[y]) {
			pc += 4;
		}
		else {
			pc += 2;
		}
		break;
	case 0xA000: // ANNN; LD I, addr
		I = nnn;
		pc += 2; // move to the next instruction
		break;
	case 0xB000: // BNNN; JP V0, addr
		pc = (nnn + V[0]) & 0xFFF;
		break;
	case 0xC000: // CXKK; RND Vx, byte
		V[x] = (rand() & 0xFF) & kk; // generate a random byte and AND with kk
		pc += 2; // move to the next instruction
		break;
	case 0xD000: { // DXYN; DRW Vx, Vy, nibble

		// é aqui que o filho chora e a mãe não vê

		/*
		*	From Cowgod's documentation:
			Display n-byte sprite starting at memory location I at(Vx, Vy), set VF = collision.
			The interpreter reads n bytes from memory, starting at the address stored in I.
			These bytes are then displayed as sprites on screen at coordinates(Vx, Vy).
			Sprites are XORed onto the existing screen.
			If this causes any pixels to be erased, VF is set to 1, otherwise it is set to 0.
			If the sprite is positioned so part of it is outside the coordinates of the display,
			it wraps around to the opposite side of the screen.
		*/

		uint8_t posX = V[x];
		uint8_t posY = V[y];
		uint8_t spriteLine = 0;
		V[0xF] = 0;
		/*
			I don't know if this is working correctly, but I'm going to assume it is for now.
			I still need to understand some details about how the display works.
			UPDATE 11/28/2026 - NOW IT WORKS!!!
			I just needed to add 0xFFF and 0x80 >> j _/|\_ #peace
		*/
		for (int i = 0; i < n; ++i) { // for each vertical line of the sprite
			spriteLine = memory[(I + i) & 0xFFF]; // load current sprite line from memory (1 byte per line ~ 8 bits long always)
			uint8_t currentY = (posY + i) % 32; // Wrap-around if the sprite goes off the bottom edge
			for (int j = 0; j < 8; ++j) { // for each horizontal pixel in the line (from 7=left (MSB) to 0=right (LSB))
				uint8_t currentX = (posX + j) % 64;  // Wrap-around if the sprite goes off the right edge
				int displayIndex = currentY * 64 + currentX; // calculate the screen index

				if (spriteLine & (0x80 >> j)) { // check if the current pixel is set in the sprite line
					if (display[displayIndex] == 1) { // if the pixel is already set
						V[0xF] = 1; // set collision flag
					}

					display[displayIndex] ^= 1; // XOR the pixel (toggle it)
				}
			}
		}
		pc += 2;
		break;
	}
	case 0xE000:
		switch (kk)
		{
		case 0x009E:
			if (keypad[V[x] & 0x0F] != 0) { // EX9E; SKP Vx
				pc += 4;
			}
			else {
				pc += 2;
			}
			break;
		case 0x00A1:
			if (keypad[V[x] & 0x0F] == 0) { // EXA1; SKNP Vx
				pc += 4;
			}
			else {
				pc += 2;
			}
			break;
		default:
			printf("Unknown opcode: %04X\n", opcode);
			exit(3);
		}
		break;
	case 0xF000:
		switch (kk)
		{
		case 0x0007: // FX07; LD Vx, DT
			V[x] = delay_timer;
			pc += 2;
			break;
		case 0x000A: { // FX0A; LD Vx, K
			if (waitKey < 0) {
				for (int i = 0; i < 16; ++i) { // check if any key is pressed
					if (keypad[i] != 0) {
						waitKey = i;
						break;
					}
				}
				return;
			}

			if (keypad[waitKey] != 0) {
				return;
			}

			V[x] = waitKey; // load the key index into Vx
			waitKey = -1;
			pc += 2;
			break;
		}
		case 0x0015: // FX15; LD DT, Vx
			delay_timer = V[x];
			pc += 2;
			break;
		case 0x0018: // FX18; LD ST, Vx
			sound_timer = V[x];
			pc += 2;
			break;
		case 0x001E: // FX1E; ADD I, Vx
			I = (I + V[x]) & 0xFFF;
			pc += 2;
			break;
		case 0x0029: // FX29; LD F, Vx
			I = (V[x] & 0x0F) * 5; // each character sprite is 5 bytes long
			pc += 2;
			break;
		case 0x0033: // FX33; LD B, Vx
			memory[I & 0xFFF] = V[x] / 100;
			memory[(I + 1) & 0xFFF] = (V[x] / 10) % 10;
			memory[(I + 2) & 0xFFF] = V[x] % 10;
			pc += 2;
			break;
		case 0x0055: // FX55; LD [I], Vx
			for (int i = 0; i <= x; ++i) {
				memory[(I + i) & 0xFFF] = V[i];
			}
			I += x + 1;
			pc += 2;
			break;
		case 0x0065: // FX65; LD Vx, [I]
			for (int i = 0; i <= x; ++i) {
				V[i] = memory[(I + i) & 0xFFF];
			}
			I += x + 1;
			pc += 2;
			break;
		default:
			printf("Unknown opcode: %04X\n", opcode);
			exit(3);
		}
		break;
	default:
		printf("Unknown opcode: %04X\n", opcode);
		exit(3);
	}
}

void Chip8::updateTimers()
{
	if (delay_timer > 0) {
		--delay_timer;
	}

	if (sound_timer > 0) {
		--sound_timer;
	}
}

void Chip8::renderDisplay(SDL_Renderer* renderer, SDL_Texture* texture, const uint8_t* displayBuffer)
{
	uint32_t pixels[64 * 32];
	for (int i = 0; i < 64 * 32; ++i) {
		pixels[i] = displayBuffer[i] ? 0xFFFFFFFF : 0x000000FF;
	}

	SDL_UpdateTexture(texture, nullptr, pixels, 64 * sizeof(uint32_t));
	SDL_RenderClear(renderer);
	SDL_RenderTexture(renderer, texture, nullptr, nullptr);
	SDL_RenderPresent(renderer);
}
