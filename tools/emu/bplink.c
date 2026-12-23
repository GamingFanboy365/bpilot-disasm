// Two to four consoles with Banjo-Pilot on one link cable, in lockstep, without a window (libmgba).
#include <mgba/flags.h>
// Usage: bplink rom.gba consoles < script          console 0 has the end of the cable that makes it the master
// Script commands (one per line, '#' comments):
//   run <frames> [keys0 [keys1 ...]]   run, each console holding its keys (A+LEFT; - for none)
//   tap <keys0> [keys1 ...]            hold the keys for 4 frames, then release them for 20
//   shot <console> <file.png>          screenshot
//   peek <console> <addr> [n]          print n 32-bit words
//   poke <console> <addr> <val>        write a 32-bit word
//   transfers                          print how many transfers there have been
#include <mgba-util/common.h>
#include <mgba/core/core.h>
#include <mgba/core/config.h>
#include <mgba/core/log.h>
#include <mgba/core/timing.h>
#include <mgba/gba/core.h>
#include <mgba/internal/gba/gba.h>
#include <mgba/internal/gba/io.h>
#include <mgba/internal/gba/sio.h>
#include <mgba-util/vfs.h>
#include <mgba-util/png-io.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

#define BUSY 0x80
#define CYCLES 8192             // about what four consoles take at 115200 baud

static struct mCore* core[4];
static struct GBASIODriver driver[4];
static color_t* vbuf[4];
static unsigned w, h;
static int consoles, active;
static uint64_t finish;
static unsigned long transfers;

static struct GBA* gba(int i) { return core[i]->board; }
static uint64_t now(int i) { return mTimingGlobalTime(&gba(i)->timing); }

static int in_multi(int i) { return gba(i)->sio.mode == SIO_MULTI; }

// what the cable shows in SIOCNT: slave, all are there, id, busy
static uint16_t status(int i) {
	int ready = 1;
	for (int k = 0; k < consoles; ++k) ready &= in_multi(k);
	return (i ? 4 : 0) | (ready ? 8 : 0) | i << 4 | (active ? BUSY : 0);
}

static uint16_t write_register(struct GBASIODriver* d, uint32_t address, uint16_t value) {
	int i = d - driver;
	if (address != REG_SIOCNT) return value;
	if ((value & BUSY) && !i && !active) {
		active = 1;
		finish = now(0) + CYCLES;
		for (int k = 1; k < consoles; ++k) gba(k)->sio.siocnt |= BUSY;
	}
	return (value & 0xFF03) | status(i);
}

static void end_transfer(void) {
	uint16_t sent[4] = {0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF};
	active = 0;
	++transfers;
	for (int i = 0; i < consoles; ++i) if (in_multi(i)) sent[i] = gba(i)->memory.io[REG_SIOMLT_SEND >> 1];
	for (int i = 0; i < consoles; ++i) {
		if (!in_multi(i)) continue;
		for (int k = 0; k < 4; ++k) gba(i)->memory.io[(REG_SIOMULTI0 >> 1) + k] = sent[k];
		gba(i)->sio.siocnt = (gba(i)->sio.siocnt & 0xFF03) | status(i);
		if (gba(i)->sio.siocnt & 0x4000) GBARaiseIRQ(gba(i), GBA_IRQ_SIO, 0);
	}
}

// always the console that is behind goes on, so none is ahead by more than an instruction or a sleep
static void run(int frames, uint32_t* keys) {
	uint32_t end = core[0]->frameCounter(core[0]) + frames;
	for (int i = 0; i < consoles; ++i) core[i]->setKeys(core[i], keys[i]);
	while ((int32_t) (core[0]->frameCounter(core[0]) - end) < 0) {
		int low = 0;
		uint64_t t = now(0);
		for (int i = 1; i < consoles; ++i) if (now(i) < t) t = now(i), low = i;
		if (active && t >= finish) end_transfer();
		core[low]->step(core[low]);
	}
}

static uint32_t parse_keys(char* s) {
	static const char* names[] = {"A","B","SELECT","START","RIGHT","LEFT","UP","DOWN","R","L"};
	uint32_t k = 0;
	char* p;
	if (!s) return 0;
	for (char* t = strtok_r(s, "+", &p); t; t = strtok_r(NULL, "+", &p))
		for (int i = 0; i < 10; ++i) if (!strcmp(t, names[i])) k |= 1u << i;
	return k;
}

static void no_log(struct mLogger* l, int category, enum mLogLevel level, const char* format, va_list args) {
	(void) l; (void) category; (void) level; (void) format; (void) args;
}
static struct mLogger null_logger = { .log = no_log };

int main(int argc, char** argv) {
	char line[512];
	mLogSetDefaultLogger(&null_logger);
	if (argc < 3 || (consoles = atoi(argv[2])) < 2 || consoles > 4) { fprintf(stderr, "usage: %s rom consoles\n", argv[0]); return 1; }
	for (int i = 0; i < consoles; ++i) {
		core[i] = GBACoreCreate();
		core[i]->init(core[i]);
		mCoreInitConfig(core[i], NULL);
		core[i]->desiredVideoDimensions(core[i], &w, &h);
		vbuf[i] = calloc(w * h, sizeof(color_t));
		core[i]->setVideoBuffer(core[i], vbuf[i], w);
		core[i]->setAudioBufferSize(core[i], 2048);
		if (!mCoreLoadFile(core[i], argv[1])) { fprintf(stderr, "load failed\n"); return 1; }
		driver[i].writeRegister = write_register;
		GBASIOSetDriver(&gba(i)->sio, &driver[i], SIO_MULTI);
		core[i]->reset(core[i]);
	}
	while (fgets(line, sizeof(line), stdin)) {
		char* a[7] = {0};
		int n = 0;
		uint32_t keys[4] = {0}, none[4] = {0};
		char* c = strchr(line, '#');
		if (c) *c = 0;
		for (char* t = strtok(line, " \t\r\n"); t && n < 7; t = strtok(NULL, " \t\r\n")) a[n++] = t;
		if (!n) continue;
		int who = n > 1 ? atoi(a[1]) & 3 : 0;
		if (!strcmp(a[0], "run") && n > 1) {
			for (int i = 0; i < consoles; ++i) keys[i] = parse_keys(a[i + 2]);
			run(atoi(a[1]), keys);
		} else if (!strcmp(a[0], "tap")) {
			for (int i = 0; i < consoles; ++i) keys[i] = parse_keys(a[i + 1]);
			run(4, keys);
			run(20, none);
		} else if (!strcmp(a[0], "transfers")) {
			printf("transfers: %lu\n", transfers);
		} else if (who >= consoles || n < 3) {
			fprintf(stderr, "bad command: %s\n", a[0]);
		} else if (!strcmp(a[0], "shot")) {
			struct VFile* vf = VFileOpen(a[2], O_CREAT | O_TRUNC | O_RDWR);
			png_structp png = PNGWriteOpen(vf);
			png_infop info = PNGWriteHeader(png, w, h);
			if (!info || !PNGWritePixels(png, w, h, w, vbuf[who])) fprintf(stderr, "shot failed\n");
			PNGWriteClose(png, info);
			vf->close(vf);
		} else if (!strcmp(a[0], "peek")) {
			uint32_t at = strtoul(a[2], 0, 0);
			printf("%d %08x:", who, at);
			for (int i = 0, m = n > 3 ? atoi(a[3]) : 1; i < m; ++i) printf(" %08x", core[who]->busRead32(core[who], at + 4 * i));
			printf("\n");
		} else if (!strcmp(a[0], "poke") && n > 3) {
			core[who]->busWrite32(core[who], strtoul(a[2], 0, 0), strtoul(a[3], 0, 0));
		}
		fflush(stdout);
	}
	return 0;
}
