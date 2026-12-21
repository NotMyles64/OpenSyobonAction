#include "DxLib.h"
#include "Render3D.h"

SDL_Joystick* joystick;

bool keysHeld[SDLK_LAST];
bool sound = true;
static int aspectRatioMode = 1; // 0=1:1, 1=4:3, 2=16:9, 3=2:1
static bool fullscreenMode = false;
static bool previousF4 = false;
static bool previousF5 = false;
static bool previousF3 = false;
bool threeDMode = false;
static bool previousEnter = false;
bool redMushroomChaos = false;
static SDL_Surface* displayScreen = NULL;
extern int fxmax;
extern int fymax;

static SDL_Surface* CreateLogicalScreen(int width, int height, SDL_PixelFormat* format)
{
    return SDL_CreateRGBSurface(SDL_SWSURFACE, width, height,
                                format->BitsPerPixel,
                                format->Rmask, format->Gmask,
                                format->Bmask, format->Amask);
}

static void GetLogicalResolution(int* width, int* height)
{
    switch (aspectRatioMode) {
    case 0: *width = 480; *height = 480; break; // 1:1
    case 1: *width = 560; *height = 420; break; // 4:3
    case 2: *width = 672; *height = 378; break; // 16:9
    default: *width = 840; *height = 420; break; // 2:1
    }
}

static void ApplyDisplayMode()
{
    int logicalWidth = 560;
    int logicalHeight = 420;
    GetLogicalResolution(&logicalWidth, &logicalHeight);
    int displayWidth = logicalWidth;
    int displayHeight = logicalHeight;
    Uint32 flags = threeDMode ? (SDL_OPENGL | SDL_DOUBLEBUF) : (SDL_SWSURFACE | SDL_DOUBLEBUF);

    if (threeDMode) {
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
    }

    if (fullscreenMode) {
        const SDL_VideoInfo* info = SDL_GetVideoInfo();
        if (info) {
            displayWidth = info->current_w;
            displayHeight = info->current_h;
        }
        flags |= SDL_FULLSCREEN;
    }

    SDL_Surface* newDisplay = SDL_SetVideoMode(displayWidth, displayHeight, 32, flags);
    if (!newDisplay) {
        fprintf(stderr, "Unable to change display mode: %s\\n", SDL_GetError());
        return;
    }

    SDL_Surface* newLogical = CreateLogicalScreen(logicalWidth, logicalHeight,
                                                   newDisplay->format);
    if (!newLogical) {
        fprintf(stderr, "Unable to create game surface: %s\\n", SDL_GetError());
        displayScreen = newDisplay;
        return;
    }

    if (screen) SDL_FreeSurface(screen);
    screen = newLogical;
    displayScreen = newDisplay;
    fxmax = logicalWidth * 100;
    fymax = logicalHeight * 100;
}
void deinit();
int DxLib_Init()
{
    atexit(deinit);
    setlocale(LC_CTYPE, "ja_JP.UTF-8");

    if (SDL_Init(SDL_INIT_EVERYTHING) < 0) {
	fprintf(stderr, "Unable to init SDL: %s\n", SDL_GetError());
	return -1;
    }

    displayScreen = SDL_SetVideoMode(560, 420, 32,
                                      SDL_SWSURFACE | SDL_DOUBLEBUF);
    if (!displayScreen) {
        SDL_Quit();
        return -1;
    }
    screen = CreateLogicalScreen(560, 420, displayScreen->format);
    if (!screen) {
        SDL_Quit();
        return -1;
    }
    fxmax = 56000;
    fymax = 42000;

    SDL_WM_SetCaption("Syobon Action (しょぼんのアクション)",
		      NULL);
    SDL_ShowCursor(SDL_DISABLE);

    if(IMG_Init(IMG_INIT_PNG) != IMG_INIT_PNG)
    {
        fprintf(stderr, "Unable to init SDL_img: %s\n", IMG_GetError());
        return -1;
    }

    //Initialize font
    if (TTF_Init() == -1) {
	fprintf(stderr, "Unable to init SDL_ttf: %s\n", TTF_GetError());
	return -1;
    }

    // Initialize SDL_mixer's OGG Vorbis decoder before loading any .ogg files.
    if (sound) {
        int mixerCodecs = Mix_Init(MIX_INIT_OGG);
        if ((mixerCodecs & MIX_INIT_OGG) == 0) {
            fprintf(stderr, "Warning: SDL_mixer OGG support unavailable: %s\\n",
                    Mix_GetError());
        }
    }

    //Audio Rate, Audio Format, Audio Channels, Audio Buffers
#define AUDIO_CHANNELS 2
    if (sound && Mix_OpenAudio(22050, AUDIO_S16SYS, AUDIO_CHANNELS, 1024)) {
        fprintf(stderr, "Unable to init SDL_mixer: %s\\n", Mix_GetError());
        sound = false;
    }
    //Try to get a joystick
    joystick = SDL_JoystickOpen(0);

    for (int i = 0; i < SDLK_LAST; i++)
	keysHeld[i] = false;
    for (int i = 0; i < FONT_MAX; i++)
	font[i] = NULL;
    srand(time(NULL));

    return 0;
}

// Main render target (logical game resolution).
SDL_Surface *screen;

// Present the logical game image scaled proportionally into the window/display.
void ScreenFlip()
{
    if (!screen || !displayScreen) return;

    if (threeDMode) {
        Render3D_Render(displayScreen->w, displayScreen->h);
        SDL_GL_SwapBuffers();
        return;
    }

    SDL_FillRect(displayScreen, NULL,
                 SDL_MapRGB(displayScreen->format, 0, 0, 0));

    double scaleX = (double)displayScreen->w / (double)screen->w;
    double scaleY = (double)displayScreen->h / (double)screen->h;
    double scale = scaleX < scaleY ? scaleX : scaleY;

    SDL_Rect destination;
    destination.w = (Uint16)(screen->w * scale);
    destination.h = (Uint16)(screen->h * scale);
    destination.x = (Sint16)((displayScreen->w - destination.w) / 2);
    destination.y = (Sint16)((displayScreen->h - destination.h) / 2);

    SDL_SoftStretch(screen, NULL, displayScreen, &destination);
    SDL_Flip(displayScreen);
}

//Fonts
byte fontsize = 0;
TTF_Font *font[FONT_MAX];

//Strings
void SetFontSize(byte size)
{
    fontsize = size;
    if (font[size] == NULL) {
	font[size] = TTF_OpenFont("res/sazanami-gothic.ttf", size);
	if (font[size] == NULL) {
	    printf("Unable to load font: %s\n", TTF_GetError());
	    exit(1);
	}
    }
}

byte fontType = DX_FONTTYPE_NORMAL;
void ChangeFontType(byte type)
{
    fontType = type;
}

void DrawString(int a, int b, const char *x, Uint32 c)
{
    SDL_Color color = { c >> 16, c >> 8, c };
    SDL_Surface *rendered = TTF_RenderUTF8_Solid(font[fontsize], x, color);
    if (fontType == DX_FONTTYPE_EDGE) {
	SDL_Color blk = { 0, 0, 0 };
	SDL_Surface *shadow = TTF_RenderUTF8_Solid(font[fontsize], x, blk);
	DrawGraphZ(a - 1, b - 1, shadow);
	DrawGraphZ(a, b - 1, shadow);
	DrawGraphZ(a + 1, b - 1, shadow);
	DrawGraphZ(a - 1, b, shadow);
	DrawGraphZ(a + 1, b, shadow);
	DrawGraphZ(a - 1, b + 1, shadow);
	DrawGraphZ(a, b + 1, shadow);
	DrawGraphZ(a + 1, b + 1, shadow);
	SDL_FreeSurface(shadow);
    }
    DrawGraphZ(a, b, rendered);
    SDL_FreeSurface(rendered);
}

void DrawFormatString(int a, int b, Uint32 color, const char *str, ...)
{
    va_list args;
    va_start(args, str);
    va_list measureArgs;
    va_copy(measureArgs, args);
    int length = vsnprintf(NULL, 0, str, measureArgs);
    va_end(measureArgs);
    if (length < 0) {
        va_end(args);
        return;
    }
    char *newstr = new char[(size_t)length + 1];
    vsnprintf(newstr, (size_t)length + 1, str, args);
    va_end(args);
    DrawString(a, b, newstr, color);
    delete[] newstr;
}

//void DrawFormatString(int a, int b, int c

//Key Aliases
#define KEY_INPUT_ESCAPE SDLK_ESCAPE

bool ex = false;
static int mouseWheelDelta = 0;

void UpdateKeys()
{
    mouseWheelDelta = 0;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
	switch (event.type) {
	case SDL_KEYDOWN:
	    keysHeld[event.key.keysym.sym] = true;
	    break;
	case SDL_KEYUP:
	    keysHeld[event.key.keysym.sym] = false;
	    break;
	case SDL_MOUSEBUTTONDOWN:
	    if (event.button.button == 4) ++mouseWheelDelta;
	    else if (event.button.button == 5) --mouseWheelDelta;
	    break;
	case SDL_JOYAXISMOTION:
	    // Controllers are read per player by Multiplayer.cpp.
	    break;
	case SDL_QUIT:
	    ex = true;
	    break;
	}
    }

    // F4 toggles fullscreen. F5 cycles through four logical aspect ratios.
    bool f3 = keysHeld[SDLK_F3];
    bool f4 = keysHeld[SDLK_F4];
    bool f5 = keysHeld[SDLK_F5];
    bool enter = keysHeld[SDLK_RETURN];

    // Choose the mushroom mode on each new Enter press.
    // Holding M enables chaos; a normal Enter press explicitly restores
    // the original game's standard mushroom behavior.
    if (enter && !previousEnter)
        redMushroomChaos = keysHeld[SDLK_m];
    if (f3 && !previousF3) {
        threeDMode = !threeDMode;
        ApplyDisplayMode();
        if (threeDMode) Render3D_ResetCamera();
        else Render3D_Leave();
    }
    if (f4 && !previousF4) {
        fullscreenMode = !fullscreenMode;
        ApplyDisplayMode();
    }
    if (f5 && !previousF5) {
        aspectRatioMode = (aspectRatioMode + 1) % 4;
        ApplyDisplayMode();
    }
    previousF3 = f3;
    previousF4 = f4;
    previousF5 = f5;
    previousEnter = enter;
}

void GetMousePosition(int* x, int* y)
{
    int mouseX = 0;
    int mouseY = 0;
    SDL_GetMouseState(&mouseX, &mouseY);
    SDL_Surface* display = SDL_GetVideoSurface();
    if (!screen || !display) {
        if (x) *x = -1;
        if (y) *y = -1;
        return;
    }

    double scaleX = (double)display->w / (double)screen->w;
    double scaleY = (double)display->h / (double)screen->h;
    double scale = scaleX < scaleY ? scaleX : scaleY;
    int destinationWidth = (int)(screen->w * scale);
    int destinationHeight = (int)(screen->h * scale);
    int destinationX = (display->w - destinationWidth) / 2;
    int destinationY = (display->h - destinationHeight) / 2;

    if (mouseX < destinationX || mouseY < destinationY ||
        mouseX >= destinationX + destinationWidth ||
        mouseY >= destinationY + destinationHeight) {
        if (x) *x = -1;
        if (y) *y = -1;
        return;
    }
    if (x) *x = (int)((mouseX - destinationX) / scale);
    if (y) *y = (int)((mouseY - destinationY) / scale);
}

Uint8 GetMouseButtons()
{
    return SDL_GetMouseState(NULL, NULL);
}

int GetMouseWheelDelta()
{
    return mouseWheelDelta;
}

byte ProcessMessage()
{
    return ex;
}

byte CheckHitKey(int key)
{
    if(key == SDLK_z && keysHeld[SDLK_SEMICOLON]) return true;
    return keysHeld[key];
}

byte WaitKey()
{
    SDL_Event event;
    while (true) {
	while (SDL_PollEvent(&event))
	    if (event.type == SDL_KEYDOWN)
		return event.key.keysym.sym;
    }
}

/*Uint32 GetColor(byte r, byte g, byte b)
{
    return r << 8 * 3 | g << 8 * 2 | b << 8 | 0xFF;
}*/

void DrawGraphZ(int a, int b, SDL_Surface * mx)
{
    if(mx)
    {
        SDL_Rect offset;
        offset.x = a;
        offset.y = b;
        SDL_BlitSurface(mx, NULL, screen, &offset);
    }
}

void DrawExtendGraphZ(int x, int y, int width, int height, SDL_Surface * mx, int flip)
{
    if (!mx || width <= 0 || height <= 0) return;
    SDL_Surface *scaled = SDL_CreateRGBSurface(SDL_SWSURFACE, width, height,
        mx->format->BitsPerPixel, mx->format->Rmask, mx->format->Gmask,
        mx->format->Bmask, mx->format->Amask);
    if (!scaled) return;
    SDL_SoftStretch(mx, NULL, scaled, NULL);

    // Preserve the source sprite's cyan transparency after scaling.
    // SDL_SoftStretch copies pixels but does not copy the color key.
    SDL_SetColorKey(scaled, SDL_SRCCOLORKEY,
        SDL_MapRGB(scaled->format, 153, 255, 255));
    if (mx->flags & SDL_SRCALPHA)
        SDL_SetAlpha(scaled, SDL_SRCALPHA, mx->format->alpha);
    if (flip == 0) DrawGraphZ(x, y, scaled);
    else DrawTurnGraphZ(x, y, scaled);
    SDL_FreeSurface(scaled);
}

void DrawTurnGraphZ(int a, int b, SDL_Surface * mx)
{
    if(mx)
    {
        SDL_Rect offset;
        offset.x = a;
        offset.y = b;

        SDL_Surface *flipped = zoomSurface(mx, -1, 1, 0);
        // zoomSurface can fail when SDL cannot allocate another surface.
        // Never dereference a failed allocation during gameplay rendering.
        if (!flipped) return;
        SDL_SetColorKey(flipped, SDL_SRCCOLORKEY,
                SDL_MapRGB(flipped->format, 9 * 16 + 9, 255, 255));
        SDL_BlitSurface(flipped, NULL, screen, &offset);
        SDL_FreeSurface(flipped);
    }
}

void DrawVertTurnGraph(int a, int b, SDL_Surface * mx)
{
    if(mx)
    {
        SDL_Rect offset;
        offset.x = a - mx->w / 2;
        offset.y = b - mx->h / 2;

        SDL_Surface *flipped = rotozoomSurface(mx, 180, 1, 0);
        // rotozoomSurface can fail if it cannot allocate the rotated surface.
        if (!flipped) return;
        SDL_SetColorKey(flipped, SDL_SRCCOLORKEY,
                SDL_MapRGB(flipped->format, 9 * 16 + 9, 255, 255));
        SDL_BlitSurface(flipped, NULL, screen, &offset);
        SDL_FreeSurface(flipped);
    }
}

SDL_Surface *DerivationGraph(int srcx, int srcy, int width, int height,
			     SDL_Surface * src)
{
    SDL_Surface *img =
	SDL_CreateRGBSurface(SDL_SWSURFACE, width, height,
			     screen->format->BitsPerPixel,
			     src->format->Rmask, src->format->Bmask,
			     src->format->Gmask, src->format->Amask);

    SDL_Rect offset;
    offset.x = srcx;
    offset.y = srcy;
    offset.w = width;
    offset.h = height;

    SDL_BlitSurface(src, &offset, img, NULL);
    SDL_SetColorKey(img, SDL_SRCCOLORKEY,
		    SDL_MapRGB(img->format, 9 * 16 + 9, 255, 255));
    return img;
}

//Noticably different than the original
SDL_Surface *LoadGraph(const char *filename)
{
    SDL_Surface *image = IMG_Load(filename);

    if (image) return image;
	fprintf(stderr, "Error: Unable to load %s: %s\n", filename, IMG_GetError());
	exit(1);
}

void PlaySoundMem(Mix_Chunk* s, int l)
{
    if(sound) Mix_PlayChannel(-1, s, l);
}

Mix_Chunk* LoadSoundMem(const char* f)
{
    if(!sound) return NULL;

    Mix_Chunk* s = Mix_LoadWAV(f);
    if(s) return s;
    fprintf(stderr, "Error: Unable to load sound %s: %s\n", f, Mix_GetError());
    return NULL;
}

Mix_Music* LoadMusicMem(const char* f)
{
    if(!sound) return NULL;

    Mix_Music* m = Mix_LoadMUS(f);
    if(m) return m;
    fprintf(stderr, "Error: Unable to load music %s: %s\n", f, Mix_GetError());
    return NULL;
}

