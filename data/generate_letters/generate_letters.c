#include "generate_letters.h"

#define FONT_SIZE 64 /* Rendering size, before scaling down */
#define IMG_SIZE 28  /* Output image : IMG_SIZE x IMG_SIZE (INPUT_DIM = 784) */
#define BOX_MIN                                                                \
    16 /* Character fits in a box_size x box_size square, centered, */
#define BOX_MAX 22     /* with box_size random in [BOX_MIN, BOX_MAX] */
#define ANGLE_MAX 10   /* Random rotation in [-ANGLE_MAX, ANGLE_MAX] degrees */
#define NB_VARIANTS 10 /* Number of images generated per character */
#define SEED 42        /* Fixed seed : same dataset at each run */

char *build_charset(void)
/* Returns (char *) allocated list of 52 caractères : A-Za-z\0 */
{
    char *charset = malloc(53);
    char *cur = charset;

    for (char c = 'A'; (c <= 'Z'); c++)
    {
        *(cur++) = c;
    }

    for (char c = 'a'; (c <= 'z'); c++)
    {
        *(cur++) = c;
    }

    *cur = '\0';

    return charset;
}

char *label_name(const char character, const int variant)
/* Returns (char *) allocated proper label name for a generated image (const int
   variant) of a chararcter (const char character) 'A',3->"upper_A_03.png",
    'a',3->"lower_a_03.png"
*/
{
    size_t size = 16;
    char *label_name = malloc(size);

    if (character >= 'A' && character <= 'Z')
        snprintf(label_name, size, "upper_%c_%02d.png", character, variant);

    else if (character >= 'a' && character <= 'z')
        snprintf(label_name, size, "lower_%c_%02d.png", character, variant);

    else
        snprintf(label_name, size, "Invalid.png");

    return label_name;
}

Uint8 get_gray(SDL_Surface *image, const int x, const int y)
/* Returns (Uint8) gray level of pixel (x,y) of ARGB8888 image (SDL_Surface
 * *image), 0 (black) outside */
{
    if (x < 0 || x >= image->w || y < 0 || y >= image->h)
        return 0;

    return ((Uint32 *)image->pixels)[y * image->pitch / 4 + x] & 0xFF;
}

SDL_Surface *rotate_glyph(SDL_Surface *image, const double angle)
/* Returns (SDL_SURFACE *) allocated copy of ARGB8888 image (SDL_Surface *image)
 * rotated by angle (const double angle, degrees) around its center, bilinear */
{
    SDL_Surface *rotated = SDL_CreateRGBSurfaceWithFormat(
        0, image->w, image->h, 32, SDL_PIXELFORMAT_ARGB8888);
    double c = cos(angle * M_PI / 180);
    double s = sin(angle * M_PI / 180);
    double cx = (image->w - 1) / 2.0;
    double cy = (image->h - 1) / 2.0;

    for (int y = 0; (y < image->h); y++)
    {
        for (int x = 0; (x < image->w); x++)
        {
            /* Inverse rotation : position (fx,fy) in image of pixel (x,y) of
             * rotated */
            double fx = c * (x - cx) + s * (y - cy) + cx;
            double fy = -s * (x - cx) + c * (y - cy) + cy;
            int x0 = floor(fx);
            int y0 = floor(fy);
            double dx = fx - x0;
            double dy = fy - y0;

            Uint8 gray = (1 - dx) * (1 - dy) * get_gray(image, x0, y0) +
                         dx * (1 - dy) * get_gray(image, x0 + 1, y0) +
                         (1 - dx) * dy * get_gray(image, x0, y0 + 1) +
                         dx * dy * get_gray(image, x0 + 1, y0 + 1);

            ((Uint32 *)rotated->pixels)[y * rotated->pitch / 4 + x] =
                SDL_MapRGB(rotated->format, gray, gray, gray);
        }
    }

    return rotated;
}

SDL_Surface *render_glyph(const char character, TTF_Font *font,
                          const int box_size, const double angle)
/* Returns (SDL_SURFACE *) allocated IMG_SIZE x IMG_SIZE image of centered
   character (const char character) in font (TTF_Font *font), fitting in
   box_size x box_size (const int box_size), rotated by angle (const double
   angle, degrees), NULL on error */
{
    SDL_Color white = {255, 255, 255, 255};
    SDL_Color Black = {0, 0, 0, 255};
    char text[2] = {character, '\0'};
    int minx, maxx, miny, maxy;

    SDL_Surface *raw = TTF_RenderUTF8_Shaded(font, text, white, Black);
    if (!raw ||
        TTF_GlyphMetrics(font, character, &minx, &maxx, &miny, &maxy, NULL))
    {
        SDL_FreeSurface(raw);
        return NULL;
    }

    SDL_Surface *glyph =
        SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ARGB8888, 0);
    SDL_Surface *image = SDL_CreateRGBSurfaceWithFormat(
        0, IMG_SIZE, IMG_SIZE, 32, SDL_PIXELFORMAT_ARGB8888);
    SDL_FreeSurface(raw);

    /* Bounding box of the character, clipped to the rendered surface */
    SDL_Rect box = {minx, TTF_FontAscent(font) - maxy, maxx - minx,
                    maxy - miny};
    SDL_Rect all = {0, 0, glyph->w, glyph->h};
    SDL_Rect src;
    SDL_IntersectRect(&box, &all, &src);

    /* Scaled to fit in box_size x box_size (keeping ratio) and centered */
    int w = (src.w >= src.h) ? box_size : SDL_max(1, src.w * box_size / src.h);
    int h = (src.h >= src.w) ? box_size : SDL_max(1, src.h * box_size / src.w);
    SDL_Rect dst = {(IMG_SIZE - w) / 2, (IMG_SIZE - h) / 2, w, h};

    SDL_FillRect(image, NULL, SDL_MapRGB(image->format, 0, 0, 0));
    SDL_SoftStretchLinear(glyph, &src, image, &dst);

    SDL_Surface *rotated = rotate_glyph(image, angle);

    SDL_FreeSurface(glyph);
    SDL_FreeSurface(image);
    return rotated;
}

/* Tests */
int test_build_charset(void)
{
    char *charset = build_charset();

    char *cur = charset;
    int len = 1;
    while (*(cur))
    {
        printf("%c i:%d\n", *(cur++), len);
        len++;
    }
    printf("\nlen : %d\n", len);

    free(charset);
    return 0;
}

int test_label_name(void)
{
    char *label_name1 = label_name('G', 0);
    char *label_name2 = label_name('d', 7);
    printf("%s\n", label_name1);
    printf("%s\n", label_name2);
    free(label_name1);
    free(label_name2);

    return 0;
}

int test_render_glyph(void)
{
    TTF_Init();
    TTF_Font *font = TTF_OpenFont("font.ttf", FONT_SIZE);
    const char character = 'd';
    char *label = label_name(character, 0);
    SDL_Surface *glyph = render_glyph(character, font, BOX_MAX, ANGLE_MAX);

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
/* Generates NB_VARIANTS IMG_SIZE x IMG_SIZE png (random size and rotation) of
 * each character of charset, in current folder, with font font.ttf (current
 * folder) */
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

    srand(SEED);
    char *charset = build_charset();
    for (char *cur = charset; (*cur); cur++)
    {
        for (int i = 0; (i < NB_VARIANTS); i++)
        {
            int box_size = BOX_MIN + rand() % (BOX_MAX - BOX_MIN + 1);
            double angle = (2.0 * rand() / RAND_MAX - 1) * ANGLE_MAX;
            char *label = label_name(*cur, i);
            SDL_Surface *glyph = render_glyph(*cur, font, box_size, angle);

            if (!glyph || IMG_SavePNG(glyph, label))
                printf("Error %s : %s\n", label, SDL_GetError());

            SDL_FreeSurface(glyph);
            free(label);
        }
    }

    free(charset);
    TTF_CloseFont(font);
    TTF_Quit();
    return 0;
}

// gcc -o main main.c -Wall -Wextra -Werror -g
// gcc -o main generate_letters.c -Wall -Wextra -Werror -g \$(pkg-config
// --cflags --libs sdl2 SDL2_ttf SDL2_image)
