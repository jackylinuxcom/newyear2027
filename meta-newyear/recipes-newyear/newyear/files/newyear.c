/* newyear - Taipei 101 fireworks and greeting for an 80x24 UTF-8 terminal.
 * Usage: newyear [greeting-file]     Press any key to quit. */
#define _XOPEN_SOURCE 700
#include <ctype.h>
#include <locale.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <wchar.h>

#define COLS 80
#define ROWS 24
#define SCENE 18            /* rows of scenery; the greeting goes below */
#define MAXLINES 4
#define SPARKS 500
#define ROCKETS 4
#define MID (COLS / 2)

static struct termios saved;
static volatile sig_atomic_t stop;
static char text[MAXLINES][512];
static int nlines;

static struct { float x, y, vx, vy; int life, age, color; } spark[SPARKS];
static struct { float x, y; int top, wait, color; } rocket[ROCKETS];
static const int palette[] = { 196, 208, 226, 118, 51, 39, 201, 213, 231 };
#define PICK (palette[rand() % (sizeof palette / sizeof *palette)])
static struct { const char *glyph; int color; } cell[SCENE][COLS];

static void on_signal(int s) { (void)s; stop = 1; }

static void restore(void)
{
	tcsetattr(0, TCSANOW, &saved);
	fputs("\033[0m\033[?25h\033[2J\033[H", stdout);
	fflush(stdout);
}

/* Copy src to dst without control characters, limited to COLS-2 columns.
 * Returns the display width. */
static int clean(char *dst, size_t size, const char *src)
{
	mbstate_t st;
	wchar_t wc;
	int width = 0;
	size_t used = 0, n;

	memset(&st, 0, sizeof st);
	while (*src) {
		n = mbrtowc(&wc, src, MB_CUR_MAX, &st);
		if (n == (size_t)-1 || n == (size_t)-2) {
			memset(&st, 0, sizeof st);
			src++;
			continue;
		}
		int w = wcwidth(wc);
		if (w >= 0) {
			if (width + w > COLS - 2 || used + n >= size)
				break;
			memcpy(dst + used, src, n);
			used += n;
			width += w;
		}
		src += n;
	}
	dst[used] = 0;
	return width;
}

static void load(const char *path)
{
	char buf[512];
	FILE *f = path ? fopen(path, "r") : NULL;

	while (f && nlines < MAXLINES && fgets(buf, sizeof buf, f)) {
		clean(text[nlines], sizeof text[0], buf);
		if (text[nlines][0])
			nlines++;
	}
	if (f)
		fclose(f);
	if (!nlines)
		strcpy(text[nlines++], "Happy New Year 2027!");
}

static void put(int y, int x, const char *g, int color)
{
	if (y >= 0 && y < SCENE && x >= 0 && x < COLS) {
		cell[y][x].glyph = g;
		cell[y][x].color = color;
	}
}

static float frand(float lo, float hi)
{
	return lo + (hi - lo) * rand() / (float)RAND_MAX;
}

static void add_spark(float x, float y, float vx, float vy, int life, int color)
{
	int i;

	for (i = 0; i < SPARKS; i++) {
		if (spark[i].age < spark[i].life)
			continue;
		spark[i].x = x;
		spark[i].y = y;
		spark[i].vx = vx;
		spark[i].vy = vy;
		spark[i].life = life;
		spark[i].age = 0;
		spark[i].color = color;
		return;
	}
}

static void burst(float x, float y, int color)
{
	/* unit circle in 16 steps; columns count double as cells are tall */
	static const float c[] = { 1, .92, .71, .38, 0, -.38, -.71, -.92,
				   -1, -.92, -.71, -.38, 0, .38, .71, .92 };
	int i, inner = PICK;

	for (i = 0; i < 16; i++) {
		float dx = c[i], dy = c[(i + 12) % 16];
		add_spark(x, y, dx * 1.5f, dy * .75f, 9 + rand() % 5, color);
		add_spark(x, y, dx * .8f, dy * .4f, 7 + rand() % 5, inner);
	}
}

static void new_rocket(int i)
{
	/* launch from the city on either side, clear of the tower */
	rocket[i].x = rand() % 2 ? frand(6, MID - 14) : frand(MID + 14, COLS - 7);
	rocket[i].y = SCENE - 3;
	rocket[i].top = 3 + rand() % 5;
	rocket[i].wait = rand() % 14;
	rocket[i].color = PICK;
}

static void draw_sky(int tick)
{
	int i, side;

	for (i = 0; i < ROCKETS; i++) {
		if (rocket[i].wait > 0) {
			rocket[i].wait--;
			continue;
		}
		rocket[i].y -= 1;
		put(rocket[i].y, rocket[i].x, "|", 230);
		put(rocket[i].y + 1, rocket[i].x, ".", 214);
		if (rocket[i].y <= rocket[i].top) {
			burst(rocket[i].x, rocket[i].y, rocket[i].color);
			new_rocket(i);
		}
	}
	/* the tower's own show: jets climbing segment by segment */
	if (tick % 60 < 40) {
		int seg = 11 - tick / 2 % 8, color = palette[tick / 8 % 9];
		for (side = -1; side <= 1; side += 2)
			for (i = 0; i < 3; i++)
				add_spark(MID + side * 6, seg, side * frand(.7, 1.9),
					  frand(-.7, -.1), 6 + rand() % 5, color);
	}
	if (tick % 60 == 40)
		burst(MID, 1, 226);

	for (i = 0; i < SPARKS; i++) {
		if (spark[i].age >= spark[i].life)
			continue;
		int left = spark[i].life - spark[i].age++;
		put(spark[i].y, spark[i].x, left > 6 ? "*" : left > 3 ? "+" : ".",
		    left > 2 ? spark[i].color : 240);
		spark[i].x += spark[i].vx;
		spark[i].y += spark[i].vy;
		spark[i].vx *= .92f;
		spark[i].vy = spark[i].vy * .92f + .04f;
	}
}

static void draw_city(void)
{
	static const char skyline[] = "2233114422335511334422113322"; /* heights */
	int x, y;

	for (x = 0; x < COLS; x++) {
		int h = skyline[x / 3 % (sizeof skyline - 1)] - '0';
		if (x > MID - 10 && x < MID + 10)
			continue;
		for (y = SCENE - 1 - h; y < SCENE - 1; y++) {
			int lit = (x * 31 + y * 17) % 5 == 0;
			put(y, x, lit ? "." : "#", lit ? 220 : 236);
		}
	}
	for (x = 0; x < COLS; x++)
		put(SCENE - 1, x, "=", 240);
}

static void draw_tower(int tick)
{
	static const char *art[] = {
		"|", "|", "/_\\", "|___|",
		"\\== T ==/", "\\== A ==/", "\\== I ==/", "\\== P ==/",
		"\\== E ==/", "\\== I ==/", "\\=======/", "\\= 101 =/",
		"|_______|", "/=========\\", "/===========\\",
		"/=====[ ]=====\\", "/======[ ]======\\",
	};
	static char glyph[128][2];
	int y, x;

	for (y = 0; y < (int)(sizeof art / sizeof *art); y++) {
		int len = strlen(art[y]);
		int glow = palette[(y + tick / 3) % 9];
		for (x = 0; x < len; x++) {
			unsigned char ch = art[y][x];
			glyph[ch][0] = ch;
			put(y, MID - len / 2 + x, glyph[ch],
			    y < 2 ? (tick / 4 % 2 ? 196 : 231) :
			    isalnum(ch) ? 231 :
			    ch == '=' && y < 12 ? glow : ch == '=' ? 30 : 79);
		}
	}
}

static void draw_scene(int tick)
{
	memset(cell, 0, sizeof cell);
	draw_sky(tick);
	draw_city();
	draw_tower(tick);
}

static void show(void)
{
	int x, y, cur = -1;

	fputs("\033[H", stdout);
	for (y = 0; y < SCENE; y++) {
		for (x = 0; x < COLS; x++) {
			if (!cell[y][x].glyph) {
				putchar(' ');
				continue;
			}
			if (cell[y][x].color != cur)
				printf("\033[38;5;%dm", cur = cell[y][x].color);
			fputs(cell[y][x].glyph, stdout);
		}
		printf("\033[%d;1H", y + 2);
	}
	fflush(stdout);
}

static void show_text(void)
{
	static const int colors[] = { 226, 210, 120, 159 };
	char tmp[512];
	int i;

	for (i = 0; i < nlines; i++)
		printf("\033[%d;%dH\033[1;38;5;%dm%s\033[0m", SCENE + 2 + i,
		       (COLS - clean(tmp, sizeof tmp, text[i])) / 2 + 1,
		       colors[i], text[i]);
	printf("\033[%d;25H\033[38;5;242mPress any key for a Linux shell\033[0m", ROWS);
}

int main(int argc, char **argv)
{
	struct termios raw;
	struct pollfd in = { .fd = 0, .events = POLLIN };
	int i, tick = 0;
	char junk[64];

	if (!setlocale(LC_ALL, "C.UTF-8"))
		setlocale(LC_ALL, "");
	load(argc > 1 ? argv[1] : NULL);
	if (tcgetattr(0, &saved)) {
		perror("newyear: stdin");
		return 1;
	}
	signal(SIGINT, on_signal);
	signal(SIGTERM, on_signal);
	raw = saved;
	raw.c_lflag &= ~(ICANON | ECHO);
	tcsetattr(0, TCSAFLUSH, &raw);

	srand(time(NULL));
	for (i = 0; i < ROCKETS; i++)
		new_rocket(i);
	fputs("\033[?25l\033[2J", stdout);
	show_text();
	while (!stop) {
		draw_scene(tick++);
		show();
		if (poll(&in, 1, 120) > 0) {
			if (read(0, junk, sizeof junk) < 0)
				break;
			stop = 1;
		}
	}
	restore();
	return 0;
}
