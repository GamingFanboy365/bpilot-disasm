// Headless mGBA driver for Banjo-Pilot (ported from the dkp2003-disasm harness).
#include <mgba/flags.h>
// Usage: bprun rom.gba < script
// Script commands (one per line, '#' comments):
//   load <file>            load savestate
//   save <file>            save savestate
//   run <frames> [keys]    run frames holding keys (A,B,L,R,UP,DOWN,LEFT,RIGHT,START,SELECT joined by '+')
//   tap <keys> [hold] [gap] press keys for hold frames (default 4) then release for gap frames (default 8)
//   shot <file.png>        screenshot
//   peek <addr> [n]        print n 32-bit words
//   poke <addr> <val>      write 32-bit word
//   vlog <file>|off        per-frame log of gamesfx voice/pending tables
//   cover <file>|off       while on, frames are single-stepped and each executed
//                          instruction address (ROM, IWRAM) is marked; 'off' writes
//                          the bitmap (1 bit per halfword: 16MB ROM then 32KB IWRAM)
//   watch <addr> [max]     run until the word at addr changes; prints the writing instruction
//   rlog <lo> <hi>         record every CPU read in [lo, hi): instruction, address, size
//   rlog off <file>        stop and write "pc addr size count" lines (unique triples)
//   keys [keys]            hold keys while until and pass run
//   pass <pc> <n>          run until pc was reached n times
//   hash <addr> <n>        print a hash of n 32-bit words
//   wav <file>|off         record the sound from here (16-bit stereo, 32768 Hz)
//   echo <text>
#include <mgba-util/common.h>
#include <mgba/core/core.h>
#include <mgba/core/blip_buf.h>
#include <mgba/core/serialize.h>
#include <mgba/core/config.h>
#include <mgba/gba/core.h>
#include <mgba-util/vfs.h>
#include <mgba-util/png-io.h>
#include <mgba/core/log.h>
#include <mgba/internal/arm/arm.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

static struct mCore* core;
static color_t* vbuf;
static FILE* vlog;
static FILE* wav;
static unsigned long frameno;

static uint32_t parse_keys(const char* s) {
	static const char* names[] = {"A","B","SELECT","START","RIGHT","LEFT","UP","DOWN","R","L"};
	uint32_t k = 0;
	char buf[256];
	if (!s) return 0;
	strncpy(buf, s, sizeof(buf) - 1); buf[sizeof(buf) - 1] = 0;
	for (char* t = strtok(buf, "+"); t; t = strtok(NULL, "+")) {
		for (int i = 0; i < 10; ++i) if (!strcmp(t, names[i])) k |= 1u << i;
	}
	return k;
}

static uint32_t r32(uint32_t a) { return core->busRead32(core, a); }

static void log_frame(void) {
	if (!vlog) return;
	// 4 hardware voices at 0x0202DECC, stride 0x30
	fprintf(vlog, "%lu", frameno);
	for (int v = 0; v < 4; ++v) {
		uint32_t b = 0x0202DECC + v * 0x30;
		fprintf(vlog, " | v%d a=%u id=%u snd=%u fl=%x cb=%x ctx=%x", v, r32(b + 0x14), r32(b + 4), r32(b + 8),
		        r32(b + 0x18), r32(b + 0x28), r32(b + 0x2c));
	}
	// pending list
	int n = 0;
	for (uint32_t p = r32(0x0202E38C); p && n < 16; p = r32(p + 4), ++n) {
		fprintf(vlog, " | P id=%u snd=%u ttl=%d", r32(p + 0xc), r32(p + 0x10), (int) r32(p + 0x24));
	}
	fprintf(vlog, "\n");
}

#define ROM_BITS (0x1000000 / 2)
#define IWRAM_BITS (0x8000 / 2)
static uint8_t* cover;
static char coverPath[256];

static void mark(uint32_t a) {
	uint32_t i;
	if (a >= 0x08000000 && a < 0x09000000) i = (a - 0x08000000) >> 1;
	else if (a >= 0x03000000 && a < 0x03008000) i = ROM_BITS + ((a - 0x03000000) >> 1);
	else return;
	cover[i >> 3] |= 1 << (i & 7);
}

#define WAV_RATE 32768
// take the sound out of the core's buffers; it is thrown away while nothing is recorded
static void sound(void) {
	short b[2 * 1024];
	int n;
	while ((n = blip_samples_avail(core->getAudioChannel(core, 0))) > 0) {
		if (n > 1024) n = 1024;
		blip_read_samples(core->getAudioChannel(core, 0), b, n, 1);
		blip_read_samples(core->getAudioChannel(core, 1), b + 1, n, 1);
		if (wav) fwrite(b, 4, n, wav);
	}
}

static void wav_header(uint32_t size) {
	uint32_t h[11] = { 0x46464952, 36 + size, 0x45564157, 0x20746D66, 16, 2 << 16 | 1, WAV_RATE, 4 * WAV_RATE, 16 << 16 | 4, 0x61746164, size };
	fseek(wav, 0, SEEK_SET);
	fwrite(h, 4, 11, wav);
}

static void wav_close(void) {
	if (!wav) return;
	wav_header(ftell(wav) - 44);
	fclose(wav);
	wav = NULL;
}

static void frame(uint32_t keys) {
	core->setKeys(core, keys);
	if (cover) {
		struct ARMCore* cpu = core->cpu;
		uint32_t start = core->frameCounter(core);
		while (core->frameCounter(core) == start) {
			// gprs[PC] is one instruction ahead of the one about to execute
			mark(cpu->gprs[ARM_PC] - (cpu->executionMode == MODE_THUMB ? 2 : 4));
			core->step(core);
		}
	} else
		core->runFrame(core);
	sound();
	++frameno;
	log_frame();
}

// --- read log (rlog): wraps the CPU's load functions ---
struct rent { uint32_t pc, addr, size, n; };
#define RLOG_SLOTS (1 << 18)
static struct rent* rtab;
static uint32_t rlo, rhi;
static uint32_t (*o32)(struct ARMCore*, uint32_t, int*);
static uint32_t (*o16)(struct ARMCore*, uint32_t, int*);
static uint32_t (*o8)(struct ARMCore*, uint32_t, int*);
static uint32_t (*oM)(struct ARMCore*, uint32_t, int, enum LSMDirection, int*);

static void rrec(struct ARMCore* cpu, uint32_t a, uint32_t size) {
	if (a < rlo || a >= rhi) return;
	// gprs[PC] is two instructions ahead while an instruction executes
	uint32_t pc = cpu->gprs[ARM_PC] - (cpu->executionMode == MODE_THUMB ? 4 : 8);
	uint32_t h = (pc * 2654435761u) ^ (a * 40503u) ^ size;
	for (uint32_t k = 0; k < RLOG_SLOTS; ++k) {
		struct rent* e = &rtab[(h + k) & (RLOG_SLOTS - 1)];
		if (e->n == 0) { e->pc = pc; e->addr = a; e->size = size; e->n = 1; return; }
		if (e->pc == pc && e->addr == a && e->size == size) { ++e->n; return; }
	}
}
static uint32_t w32(struct ARMCore* c, uint32_t a, int* cc) { rrec(c, a, 4); return o32(c, a, cc); }
static uint32_t w16(struct ARMCore* c, uint32_t a, int* cc) { rrec(c, a, 2); return o16(c, a, cc); }
static uint32_t w8(struct ARMCore* c, uint32_t a, int* cc) { rrec(c, a, 1); return o8(c, a, cc); }
static uint32_t wM(struct ARMCore* c, uint32_t a, int mask, enum LSMDirection d, int* cc) {
	int n = 0;
	for (int i = 0; i < 16; ++i) n += (mask >> i) & 1;
	uint32_t lo = (d == LSM_DA || d == LSM_DB) ? a - 4 * n + (d == LSM_DA ? 4 : 0) : a + (d == LSM_IB ? 4 : 0);
	for (int i = 0; i < n; ++i) rrec(c, lo + 4 * i, 4);
	return oM(c, a, mask, d, cc);
}

static int logOn;
static void noLog(struct mLogger* l, int category, enum mLogLevel level, const char* format, va_list args) {
	(void) l; (void) category; (void) level;
	if (!logOn) return;
	vfprintf(stderr, format, args);
	fputc('\n', stderr);
}
static struct mLogger nullLogger = { .log = noLog };

int main(int argc, char** argv) {
	mLogSetDefaultLogger(&nullLogger);
	if (argc < 2) { fprintf(stderr, "usage: %s rom\n", argv[0]); return 1; }
	core = GBACoreCreate();
	core->init(core);
	mCoreInitConfig(core, NULL);
	unsigned w, h;
	core->desiredVideoDimensions(core, &w, &h);
	vbuf = calloc(w * h, sizeof(color_t));
	core->setVideoBuffer(core, vbuf, w);
	core->setAudioBufferSize(core, 2048);
	for (int i = 0; i < 2; ++i) blip_set_rates(core->getAudioChannel(core, i), core->frequency(core), WAV_RATE);
	if (!mCoreLoadFile(core, argv[1])) { fprintf(stderr, "load failed\n"); return 1; }
	// BP_SAV=<file>: attach a battery save file (created if missing), as on a cartridge
	if (getenv("BP_SAV") && !mCoreLoadSaveFile(core, getenv("BP_SAV"), false)) { fprintf(stderr, "save file failed\n"); return 1; }
	core->reset(core);
	char line[512];
	while (fgets(line, sizeof(line), stdin)) {
		char* c = strchr(line, '#'); if (c) *c = 0;
		char cmd[64] = {0}, a1[256] = {0}, a2[256] = {0}, a3[256] = {0};
		int n = sscanf(line, "%63s %255s %255s %255s", cmd, a1, a2, a3);
		if (n <= 0) continue;
		if (!strcmp(cmd, "reset")) {
			core->reset(core);              // power cycle; the save data stays
		} else if (!strcmp(cmd, "run")) {
			int f = atoi(a1); uint32_t k = n > 2 ? parse_keys(a2) : 0;
			for (int i = 0; i < f; ++i) frame(k);
		} else if (!strcmp(cmd, "tap")) {
			uint32_t k = parse_keys(a1); int hold = n > 2 ? atoi(a2) : 4, gap = n > 3 ? atoi(a3) : 8;
			for (int i = 0; i < hold; ++i) frame(k);
			for (int i = 0; i < gap; ++i) frame(0);
		} else if (!strcmp(cmd, "shot")) {
			struct VFile* vf = VFileOpen(a1, O_CREAT | O_TRUNC | O_RDWR);
			png_structp png = PNGWriteOpen(vf);
			png_infop info = PNGWriteHeader(png, w, h);
			if (!info || !PNGWritePixels(png, w, h, w, vbuf)) fprintf(stderr, "shot failed\n");
			PNGWriteClose(png, info);
			vf->close(vf);
		} else if (!strcmp(cmd, "save")) {
			struct VFile* vf = VFileOpen(a1, O_CREAT | O_TRUNC | O_RDWR);
			mCoreSaveStateNamed(core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC | SAVESTATE_METADATA);
			vf->close(vf);
		} else if (!strcmp(cmd, "load")) {
			struct VFile* vf = VFileOpen(a1, O_RDONLY);
			if (!vf || !mCoreLoadStateNamed(core, vf, SAVESTATE_SAVEDATA | SAVESTATE_RTC)) fprintf(stderr, "loadstate failed\n");
			if (vf) vf->close(vf);
		} else if (!strcmp(cmd, "peek")) {
			uint32_t a = strtoul(a1, 0, 0); int cnt = n > 2 ? atoi(a2) : 1;
			printf("%08x:", a);
			for (int i = 0; i < cnt; ++i) printf(" %08x", r32(a + 4 * i));
			printf("\n");
		} else if (!strcmp(cmd, "poke")) {
			core->busWrite32(core, strtoul(a1, 0, 0), strtoul(a2, 0, 0));
		} else if (!strcmp(cmd, "vlog")) {
			if (vlog) fclose(vlog), vlog = NULL;
			if (strcmp(a1, "off")) vlog = fopen(a1, "w");
		} else if (!strcmp(cmd, "dumpmem")) {
			// dumpmem <file> : write EWRAM (256K) + IWRAM (32K)
			FILE* f = fopen(a1, "wb");
			for (uint32_t a = 0x02000000; a < 0x02040000; a += 4) { uint32_t v = r32(a); fwrite(&v, 4, 1, f); }
			for (uint32_t a = 0x03000000; a < 0x03008000; a += 4) { uint32_t v = r32(a); fwrite(&v, 4, 1, f); }
			fclose(f);
		} else if (!strcmp(cmd, "regs")) {
			static const char* rn[] = {"r0","r1","r2","r3","r4","r5","r6","r7","r8","r9","r10","r11","r12","sp","lr","pc","cpsr"};
			for (int i = 0; i < 17; ++i) {
				int32_t v = 0;
				core->readRegister(core, rn[i], &v);
				printf("%s=%08x%c", rn[i], (uint32_t) v, i == 16 ? '\n' : ' ');
			}
		} else if (!strcmp(cmd, "step")) {
			// step <n>: execute n CPU instructions, printing pc each time
			int cnt = atoi(a1);
			for (int i = 0; i < cnt; ++i) {
				core->step(core);
				int32_t v = 0;
				core->readRegister(core, "pc", &v);
				printf("%08x\n", (uint32_t) v);
			}
		} else if (!strcmp(cmd, "until")) {
			// until <pc> [maxinsns]: single-step until pc == addr
			uint32_t want = strtoul(a1, 0, 0);
			long max = n > 2 ? atol(a2) : 50000000L;
			long i;
			for (i = 0; i < max; ++i) {
				core->step(core);
				int32_t v = 0;
				core->readRegister(core, "pc", &v);
				if (((uint32_t) v & ~1u) == (want & ~1u)) break;
			}
			printf("until: %s after %ld insns\n", i < max ? "hit" : "timeout", i);
		} else if (!strcmp(cmd, "keys")) {
			// keys [KEYS]: hold these from now on while "until" and "pass" run
			core->setKeys(core, n > 1 ? parse_keys(a1) : 0);
		} else if (!strcmp(cmd, "pass")) {
			// pass <pc> <count>: single-step until pc was reached count times (500 million instructions at most)
			struct ARMCore* cpu = core->cpu;
			uint32_t want = strtoul(a1, 0, 0) & ~1u;
			long cnt = atol(a2);
			long i;
			for (i = 0; i < 500000000L && cnt; ++i) {
				core->step(core);
				if ((cpu->gprs[ARM_PC] & ~1u) == want) --cnt;
			}
			if (cnt) printf("pass: timeout\n");
		} else if (!strcmp(cmd, "hash")) {
			// hash <addr> <words>: FNV-1a of memory
			uint32_t a = strtoul(a1, 0, 0), h = 2166136261u;
			for (int i = 0, m = atoi(a2); i < m; ++i) h = (h ^ r32(a + 4 * i)) * 16777619u;
			printf("%08x# %08x\n", a, h);
		} else if (!strcmp(cmd, "str")) {
			// str <addr>: print C string
			uint32_t a = strtoul(a1, 0, 0);
			for (int i = 0; i < 200; ++i) { int ch = core->busRead8(core, a + i); if (!ch) break; putchar(ch >= 32 && ch < 127 ? ch : '.'); }
			putchar('\n');
		} else if (!strcmp(cmd, "markio")) {
			// markio: write DISPCNT and BG0-3CNT to stderr (interleaves with "log on" output)
			fprintf(stderr, "MARKIO %lu %04x %04x %04x %04x %04x\n", frameno, core->busRead16(core, 0x04000000),
			        core->busRead16(core, 0x04000008), core->busRead16(core, 0x0400000A),
			        core->busRead16(core, 0x0400000C), core->busRead16(core, 0x0400000E));
		} else if (!strcmp(cmd, "log")) {
			logOn = !strcmp(a1, "on");
		} else if (!strcmp(cmd, "trace")) {
			// trace <file> <ninsns>: single-step, writing pc, r0-r3, r6, r12, lr of each instruction as binary uint32s
			FILE* tf = fopen(a1, "wb");
			long cnt = atol(a2);
			for (long i = 0; i < cnt; ++i) {
				static const char* tr[] = {"pc", "r0", "r1", "r2", "r3", "r6", "r12", "lr"};
				int32_t v[8] = {0};
				for (int k = 0; k < 8; ++k) core->readRegister(core, tr[k], &v[k]);
				fwrite(v, 4, 8, tf);
				core->step(core);
			}
			fclose(tf);
		} else if (!strcmp(cmd, "cover")) {
			if (strcmp(a1, "off")) {
				if (!cover) cover = calloc((ROM_BITS + IWRAM_BITS) / 8, 1);
				strncpy(coverPath, a1, sizeof(coverPath) - 1);
			} else if (cover) {
				FILE* cf = fopen(coverPath, "wb");
				fwrite(cover, 1, (ROM_BITS + IWRAM_BITS) / 8, cf);
				fclose(cf);
				free(cover);
				cover = NULL;
			}
		} else if (!strcmp(cmd, "rlog")) {
			struct ARMCore* cpu = core->cpu;
			if (strcmp(a1, "off")) {
				rlo = strtoul(a1, NULL, 0); rhi = strtoul(a2, NULL, 0);
				if (!rtab) rtab = calloc(RLOG_SLOTS, sizeof(*rtab));
				if (!o32) {
					o32 = cpu->memory.load32; o16 = cpu->memory.load16; o8 = cpu->memory.load8; oM = cpu->memory.loadMultiple;
					cpu->memory.load32 = w32; cpu->memory.load16 = w16; cpu->memory.load8 = w8; cpu->memory.loadMultiple = wM;
				}
			} else if (o32) {
				cpu->memory.load32 = o32; cpu->memory.load16 = o16; cpu->memory.load8 = o8; cpu->memory.loadMultiple = oM;
				o32 = NULL;
				FILE* rf = fopen(a2, "w");
				for (uint32_t k = 0; k < RLOG_SLOTS; ++k)
					if (rtab[k].n) fprintf(rf, "%08x %08x %u %u\n", rtab[k].pc, rtab[k].addr, rtab[k].size, rtab[k].n);
				fclose(rf);
				memset(rtab, 0, RLOG_SLOTS * sizeof(*rtab));
			}
		} else if (!strcmp(cmd, "watch")) {
			// watch <addr> [maxinsns]: single-step until the 32-bit word at addr
			// changes; print the address of the instruction that changed it
			uint32_t a = strtoul(a1, 0, 0);
			long max = n > 2 ? atol(a2) : 20000000L;
			struct ARMCore* cpu = core->cpu;
			uint32_t old = r32(a), prev = 0;
			long i;
			for (i = 0; i < max; ++i) {
				prev = cpu->gprs[ARM_PC] - (cpu->executionMode == MODE_THUMB ? 2 : 4);
				core->step(core);
				if (r32(a) != old) break;
			}
			if (i < max)
				printf("watch: %08x changed %08x -> %08x at pc %08x (lr %08x)\n", a, old, r32(a), prev, cpu->gprs[ARM_LR]);
			else
				printf("watch: no change\n");
		} else if (!strcmp(cmd, "wav")) {
			wav_close();
			if (strcmp(a1, "off") && (wav = fopen(a1, "wb"))) wav_header(0);
		} else if (!strcmp(cmd, "echo")) {
			printf("%s", line + 5);
		}
		fflush(stdout);
	}
	if (vlog) fclose(vlog);
	wav_close();
	core->deinit(core);
	return 0;
}
