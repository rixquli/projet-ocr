#include "generate_letters.h"

#define FONT_SIZE 64    /* Rendering size, before scaling down */
#define IMG_SIZE 28     /* Output image : IMG_SIZE x IMG_SIZE (INPUT_DIM = 784) */
#define BOX_SIZE 20     /* Character fits in BOX_SIZE x BOX_SIZE, centered */

char *build_charset(void)
/* Returns (char *) allocated list of 52 caractères : A-Za-z\0 */
{
    char *charset = malloc(53);
    char *cur = charset;

    for(char c='A'; (c<='Z'); c++)
    {
        *(cur++) = c;
    }

    for(char c='a'; (c<='z'); c++)
    {
        *(cur++) = c;
    }

    *cur = '\0';

    return charset;
}

char *label_name(const char character)
/* Returns (char *) allocated proper label name for a generated image of a chararcter (const char character)
    'A'->"upper_A.png",
    'a'->"lower_a.png"
*/
{
    size_t size = 16;
    char *label_name = malloc(size);

    if (character>='A' && character<='Z')
        snprintf(label_name, size, "upper_%c.png", character);

    else if (character>='a' && character<='z')
        snprintf(label_name, size, "lower_%c.png", character);

    else
        snprintf(label_name, size, "Invalid.png");

    return label_name;
}

SDL_Surface *render_glyph(const char character, TTF_Font *font)
/* Returns (SDL_SURFACE *) allocated IMG_SIZE x IMG_SIZE image of centered character (const char character) in font (TTF_Font *font), NULL on error */
{
    SDL_Color white = {255,255,255,255};
    SDL_Color Black = {0,0,0,255};
    char text[2] = {character, '\0'};
    int minx, maxx, miny, maxy;

    SDL_Surface *raw = TTF_RenderUTF8_Shaded(font, text, white, Black);
    if (!raw || TTF_GlyphMetrics(font, character, &minx, &maxx, &miny, &maxy, NULL))
    {
        SDL_FreeSurface(raw);
        return NULL;
    }

    SDL_Surface *glyph = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_Surface *image = SDL_CreateRGBSurfaceWithFormat(0, IMG_SIZE, IMG_SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_FreeSurface(raw);

    /* Bounding box of the character, clipped to the rendered surface */
    SDL_Rect box = {minx, TTF_FontAscent(font)-maxy, maxx-minx, maxy-miny};
    SDL_Rect all = {0, 0, glyph->w, glyph->h};
    SDL_Rect src;
    SDL_IntersectRect(&box, &all, &src);

    /* Scaled to fit in BOX_SIZE x BOX_SIZE (keeping ratio) and centered */
    int w = (src.w>=src.h) ? BOX_SIZE : SDL_max(1, src.w*BOX_SIZE/src.h);
    int h = (src.h>=src.w) ? BOX_SIZE : SDL_max(1, src.h*BOX_SIZE/src.w);
    SDL_Rect dst = {(IMG_SIZE-w)/2, (IMG_SIZE-h)/2, w, h};

    SDL_FillRect(image, NULL, SDL_MapRGB(image->format,0,0,0));
    SDL_SoftStretchLinear(glyph, &src, image, &dst);

    SDL_FreeSurface(glyph);
    return image;
}

/* Tests */
int test_build_charset(void)
{
    char *charset = build_charset();

    char *cur = charset;
    int len = 1;
    while (*(cur))
    {
        printf("%c i:%d\n",*(cur++),len);
        len++;
    }
    printf("\nlen : %d\n",len);

    free(charset);
    return 0;
}

int test_label_name(void)
{
    char *label_name1 = label_name('G');
    char *label_name2 = label_name('d');
    printf("%s\n", label_name1);
    printf("%s\n", label_name2);
    free(label_name1);
    free(label_name2);

    return 0;
}

int test_render_glyph(void)
{
    TTF_Init();
    TTF_Font* font = TTF_OpenFont("monospace.ttf", FONT_SIZE);
    const char character = 'd';
    char *label = label_name(character);
    SDL_Surface *glyph =  render_glyph(character, font);

    int r = IMG_SavePNG(glyph, label);

    SDL_FreeSurface(glyph);
    TTF_CloseFont(font);
    TTF_Quit();
    free(label);
    return r;
}

/* Main */
// int main(void)
// {
//
//     // printf("%d\n",test_build_charset());
//     // printf("%d\n",test_label_name());
//     printf("%d\n",test_render_glyph());
//
//
//
// }

int main(void)
/* Generates IMG_SIZE x IMG_SIZE png of each character of charset, in current folder, with font font.ttf (current folder) */
{
    if (TTF_Init())
        return 1;

    TTF_Font *font = TTF_OpenFont("font.ttf", FONT_SIZE);
    if (!font)
    {
        printf("Error font.ttf : %s\n", TTF_GetError());
        TTF_Quit();
        return 1;
    }

    char *charset = build_charset();
    for(char *cur=charset; (*cur); cur++)
    {
        char *label = label_name(*cur);
        SDL_Surface *glyph = render_glyph(*cur, font);

        if (!glyph || IMG_SavePNG(glyph, label))
            printf("Error %s : %s\n", label, SDL_GetError());

        SDL_FreeSurface(glyph);
        free(label);
    }

    free(charset);
    TTF_CloseFont(font);
    TTF_Quit();
    return 0;
}

// gcc -o main main.c -Wall -Wextra -Werror -g
// gcc -o main generate_letters.c -Wall -Wextra -Werror -g \$(pkg-config --cflags --libs sdl2 SDL2_ttf SDL2_image)
