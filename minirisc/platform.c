#include "platform.h"
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

platform_t *platform_new() {
	platform_t *platform = calloc(1, sizeof(platform_t));
	if (platform == NULL) {
		perror("calloc platform");
		exit(EXIT_FAILURE);
	}
	platform->memory = calloc(32, MEGABYTE);
	if (platform->memory == NULL) {
		perror("calloc platform->memory");
		exit(EXIT_FAILURE);
	}
	return platform;
}

void platform_free(platform_t *platform) {
	if (platform == NULL) {
		return;
	}
	free(platform->memory);
	free(platform);
}

int platform_load_program(platform_t *plt, const char *file_name) {
	FILE *f = fopen(file_name, "rb");
	if (f == NULL) {
		perror("fopen f");
		return -1;
	}
	fseek(f, 0, SEEK_END);
	unsigned long file_size = ftell(f);
	fseek(f, 0, SEEK_SET);
	if (file_size < 0 || file_size > RAM_SIZE) {
		fclose(f);
		return -1;
	}
	unsigned long read = fread(plt->memory, 1, file_size, f);
	if (read < file_size) {
		fclose(f);
		return -1;
	}
	fclose(f);

	return 0;
}

int platform_read(platform_t *plt, platform_access_type_t access_type,
				  uint32_t addr, uint32_t *data) {
	uint32_t offset = addr - RAM_START;
	if (offset >= RAM_SIZE || offset % (uint32_t)pow(2, access_type) != 0) {
		return -1;
	}
	uint32_t array_indice = offset / 4;
	uint32_t position = offset % 4;
	uint32_t movement = position * 8;
	uint32_t word = plt->memory[array_indice];

	word >>= movement;
	if (access_type == PLATFORM_ACCESS_BYTE) {
		word &= 0xFF;
	} else if (access_type == PLATFORM_ACCESS_HALF) {
		word &= 0xFFFF;
	}

	*data = word;

	return 0;
}

int platform_write(platform_t *plt, platform_access_type_t access_type,
				   uint32_t addr, uint32_t data) {
	uint32_t offset = addr - RAM_START;
	if (offset >= RAM_SIZE || offset % (uint32_t)pow(2, access_type) != 0) {
		return -1;
	}
	uint32_t array_indice = offset / 4;
	uint32_t position = offset % 4;
	uint32_t movement = position * 8;
	uint32_t word = plt->memory[array_indice];
	uint32_t mask;

	if (access_type == PLATFORM_ACCESS_BYTE) {
		mask = 0xFF;
	} else if (access_type == PLATFORM_ACCESS_HALF) {
		mask = 0xFFFF;
	} else {
		mask = 0xFFFFFFFF;
	}

	word &= ~(mask << movement);
	word |= (data & mask) << movement;

	plt->memory[array_indice] = word;

	return 0;
}
